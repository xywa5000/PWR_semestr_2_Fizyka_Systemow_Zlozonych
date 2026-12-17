#!/usr/bin/env python3
"""
Skrypt generujacy animacje GIF perkolacji sieci drogowej Wroclawia:
  1. network_percolation_evolution.gif - Ewolucja klastrów (GCC, SGCC, 3. klaster)
     i ewoluujacych waskich gardel w czasie t = 0..330 min w punkcie q_c(t).
  2. percolation_sweep_t<N>min.gif    - Przejscie fazowe dla wybranej minuty (domyslnie 95 min)
     podczas zwiekszania progu predkosci wzglednej q od 0.00 do 1.00.
"""

import argparse
import base64
import json
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.animation import FuncAnimation, PillowWriter
from matplotlib.collections import LineCollection
from matplotlib.lines import Line2D
import numpy as np
import pandas as pd
from scipy.sparse import csr_matrix
from scipy.sparse.csgraph import connected_components

from interactive_html import (
    _build_projected_edges,
    compute_edge_states_array,
    write_interactive_html,
)
from visualize import resolve_run_dir


def load_network_and_ratios(module_dir: Path, run_dir: Path, target_buckets_sec: set[float]):
    """Wczytuje topologie JSON, parametry krawedzi z edge_vmax.csv oraz r_ij(t) dla wybranych minut."""
    with open(module_dir / "data" / "wroclaw_simulation_network.json", "r", encoding="utf-8") as f:
        net = json.load(f)

    vmax_df = pd.read_csv(run_dir / "edge_vmax.csv")
    edge_id_to_idx = {eid: idx for idx, eid in enumerate(vmax_df["edge_id"])}

    # Zbuduj mapowanie wezlow i wspolrzedne odcinkow dokladnie w kolejnosci edge_vmax.csv
    raw_edges = {e["id"]: e for e in net["edges"] if e.get("highway") != "connector"}

    all_nodes = {}
    segments = []
    u_idx = np.zeros(len(vmax_df), dtype=np.int32)
    v_idx = np.zeros(len(vmax_df), dtype=np.int32)
    total_len_m = vmax_df["total_length_m"].to_numpy(dtype=np.float64)
    vmax_eff = vmax_df["vmax_effective_kmh"].to_numpy(dtype=np.float64)
    capacities = np.ones(len(vmax_df), dtype=np.float64)

    for i, row in vmax_df.iterrows():
        fn = row["from_node"]
        tn = row["to_node"]
        if fn not in all_nodes:
            all_nodes[fn] = len(all_nodes)
        if tn not in all_nodes:
            all_nodes[tn] = len(all_nodes)
        u_idx[i] = all_nodes[fn]
        v_idx[i] = all_nodes[tn]

        re = raw_edges[row["edge_id"]]
        coords = re.get("coords", [])
        if len(coords) >= 2:
            segments.append(coords)
        else:
            segments.append([[row["start_lon"], row["start_lat"]], [row["end_lon"], row["end_lat"]]])

        lane_m = (
            re["part_a"]["length_m"] * max(1, re["part_a"]["lanes_count"])
            + re["part_b"]["length_m"] * max(1, re["part_b"]["lanes_count"])
        )
        if lane_m <= 0:
            lane_m = re["total_length_m"]
        capacities[i] = max(1.0, lane_m / 7.0)

    n_nodes = len(all_nodes)
    n_edges = len(vmax_df)

    # Wczytaj tylko wybrane okna czasowe z duzego pliku edge_metrics.csv (w porcjach)
    ratios_by_bucket = {t: np.ones(n_edges, dtype=np.float64) for t in target_buckets_sec}
    csv_path = module_dir / "data" / "edge_metrics.csv"
    usecols = [
        "timestamp_bucket_start_sec",
        "edge_id",
        "exited_vehicles",
        "mean_part_a_occupancy",
        "mean_part_b_occupancy",
        "mean_travel_time_sec",
    ]
    for chunk in pd.read_csv(csv_path, usecols=usecols, chunksize=250_00):
        sub = chunk[chunk["timestamp_bucket_start_sec"].isin(target_buckets_sec)]
        if sub.empty:
            continue
        for t_sec, grp in sub.groupby("timestamp_bucket_start_sec"):
            arr = ratios_by_bucket[float(t_sec)]
            for eid, exited, occ_a, occ_b, tt in zip(
                grp["edge_id"],
                grp["exited_vehicles"],
                grp["mean_part_a_occupancy"],
                grp["mean_part_b_occupancy"],
                grp["mean_travel_time_sec"],
            ):
                e_idx = edge_id_to_idx.get(eid)
                if e_idx is None:
                    continue
                if tt > 0.0 and exited > 0:
                    v_kmh = (total_len_m[e_idx] / tt) * 3.6
                    r = v_kmh / vmax_eff[e_idx]
                else:
                    density_ratio = (occ_a + occ_b) / capacities[e_idx]
                    r = 0.0 if density_ratio >= 0.35 else 1.0
                arr[e_idx] = min(1.0, max(0.0, r))

    return {
        "n_nodes": n_nodes,
        "n_edges": n_edges,
        "u_idx": u_idx,
        "v_idx": v_idx,
        "segments": segments,
        "edge_id_to_idx": edge_id_to_idx,
        "vmax_df": vmax_df,
        "ratios_by_bucket": ratios_by_bucket,
    }


def classify_edges_by_scc(net_info: dict, r_vals: np.ndarray, q: float, bottleneck_idxs: set[int] | None = None):
    """Wyznacza SCC przy progu q i zwraca tablice kolorow, grubosci i rozmiarow top 3 klastrow."""
    n_nodes = net_info["n_nodes"]
    n_edges = net_info["n_edges"]
    u_idx = net_info["u_idx"]
    v_idx = net_info["v_idx"]

    active = r_vals >= q
    act_u = u_idx[active]
    act_v = v_idx[active]

    adj = csr_matrix((np.ones(len(act_u), dtype=np.int8), (act_u, act_v)), shape=(n_nodes, n_nodes))
    _, labels = connected_components(adj, directed=True, connection="strong")
    counts = np.bincount(labels, minlength=n_nodes)
    order = np.argsort(-counts)

    c1 = int(order[0]) if len(order) > 0 and counts[order[0]] > 1 else -1
    c2 = int(order[1]) if len(order) > 1 and counts[order[1]] > 1 else -1
    c3 = int(order[2]) if len(order) > 2 and counts[order[2]] > 1 else -1

    gcc_sz = int(counts[order[0]]) if len(order) > 0 else 0
    sgcc_sz = int(counts[order[1]]) if len(order) > 1 else 0

    colors = np.empty((n_edges, 4), dtype=np.float32)
    widths = np.empty(n_edges, dtype=np.float32)

    # Domyslnie: nieaktywne krawedzie (wyciete przez prog q)
    colors[:] = (0.85, 0.87, 0.90, 0.45)
    widths[:] = 0.55

    # Pozostale aktywne krawedzie (poza top 3 klastrami)
    colors[active] = (0.58, 0.64, 0.72, 0.65)
    widths[active] = 0.75

    same_comp = active & (labels[u_idx] == labels[v_idx])
    if c3 != -1:
        m3 = same_comp & (labels[u_idx] == c3)
        colors[m3] = (0.96, 0.62, 0.04, 0.92)  # pomaranczowy (3. klaster)
        widths[m3] = 1.6
    if c2 != -1:
        m2 = same_comp & (labels[u_idx] == c2)
        colors[m2] = (0.15, 0.39, 0.92, 0.95)  # niebieski (SGCC)
        widths[m2] = 2.0
    if c1 != -1:
        m1 = same_comp & (labels[u_idx] == c1)
        colors[m1] = (0.02, 0.59, 0.41, 0.96)  # szmaragdowy (GCC)
        widths[m1] = 2.3

    if bottleneck_idxs:
        bn_arr = np.array(sorted(bottleneck_idxs), dtype=np.int32)
        colors[bn_arr] = (0.86, 0.15, 0.15, 1.0)  # jaskrawoczerwony (waskie gardla)
        widths[bn_arr] = 4.2

    return colors, widths, gcc_sz, sgcc_sz


def create_map_figure(net_info: dict, with_bottlenecks_legend: bool):
    fig, ax = plt.subplots(figsize=(9.6, 8.2), dpi=120)
    lc = LineCollection(net_info["segments"], zorder=2)
    ax.add_collection(lc)
    ax.autoscale()
    ax.set_aspect(1.0 / np.cos(np.radians(51.1)))
    ax.set_xlabel("Długość geograficzna (°E)", fontsize=10)
    ax.set_ylabel("Szerokość geograficzna (°N)", fontsize=10)
    ax.grid(True, alpha=0.2, linestyle="--")
    ax.spines["top"].set_visible(False)
    ax.spines["right"].set_visible(False)

    legend_items = [
        Line2D([0], [0], color="#059669", lw=2.6, label="GCC (największy klaster)"),
        Line2D([0], [0], color="#2563eb", lw=2.3, label="SGCC (2. największy klaster)"),
        Line2D([0], [0], color="#f59e0b", lw=2.0, label="3. największy klaster"),
        Line2D([0], [0], color="#94a3b8", lw=1.2, label="Pozostałe drogi przejezdne (r_ij ≥ q)"),
        Line2D([0], [0], color="#d9dde4", lw=1.0, label="Drogi wyłączone / zakorkowane (r_ij < q)"),
    ]
    if with_bottlenecks_legend:
        legend_items.append(Line2D([0], [0], color="#dc2626", lw=3.8, label="Krytyczne wąskie gardła w q_c"))

    ax.legend(handles=legend_items, loc="upper left", fontsize=8.3, framealpha=0.92)
    return fig, ax, lc


def generate_time_evolution_gif(module_dir: Path, run_dir: Path, plots_dir: Path, step_min: int, fps: int):
    qc_df = pd.read_csv(run_dir / "qc_timeseries.csv")
    bn_path = run_dir / "bottlenecks.csv"
    bn_df = pd.read_csv(bn_path) if bn_path.exists() else pd.DataFrame(columns=["bucket_start_sec", "edge_id"])

    # Pobierz klatki co `step_min` minut
    all_buckets = sorted(qc_df["bucket_start_sec"].unique())
    selected_buckets = [b for idx, b in enumerate(all_buckets) if idx % step_min == 0]
    if all_buckets[-1] not in selected_buckets:
        selected_buckets.append(all_buckets[-1])

    print(f"[INFO] Ladowanie danych dla {len(selected_buckets)} klatek (co {step_min} min)...")
    net_info = load_network_and_ratios(module_dir, run_dir, set(selected_buckets))

    qc_lookup = qc_df.set_index("bucket_start_sec")
    bn_by_bucket: dict[float, set[int]] = {}
    for t_sec, grp in bn_df.groupby("bucket_start_sec"):
        idxs = {net_info["edge_id_to_idx"][eid] for eid in grp["edge_id"] if eid in net_info["edge_id_to_idx"]}
        bn_by_bucket[float(t_sec)] = idxs

    fig, ax, lc = create_map_figure(net_info, with_bottlenecks_legend=True)
    title_text = ax.set_title("", fontsize=11.5, fontweight="bold", pad=10)
    scatter = ax.scatter([], [], s=48, color="#dc2626", edgecolor="white", linewidth=0.9, zorder=5)
    vmax_df = net_info["vmax_df"]

    def update(frame_idx: int):
        t_sec = selected_buckets[frame_idx]
        t_min = int(round(t_sec / 60.0))
        q_c = float(qc_lookup.loc[t_sec, "q_c"])
        r_vals = net_info["ratios_by_bucket"][t_sec]
        bn_idxs = bn_by_bucket.get(t_sec, set())

        colors, widths, gcc_sz, sgcc_sz = classify_edges_by_scc(net_info, r_vals, q_c, bn_idxs)
        lc.set_color(colors)
        lc.set_linewidth(widths)

        if bn_idxs:
            pts = []
            for e_idx in bn_idxs:
                row = vmax_df.iloc[e_idx]
                pts.append([0.5 * (row["start_lon"] + row["end_lon"]), 0.5 * (row["start_lat"] + row["end_lat"])])
            scatter.set_offsets(np.array(pts))
        else:
            scatter.set_offsets(np.empty((0, 2)))

        title_text.set_text(
            f"Perkolacja sieci Wrocławia  |  "
            f"t = {t_min:3d} min  |  q_c = {q_c:.2f}  |  GCC = {gcc_sz}  |  SGCC = {sgcc_sz}  |  BN = {len(bn_idxs)}"
        )
        return lc, scatter, title_text

    fig.tight_layout()
    anim = FuncAnimation(fig, update, frames=len(selected_buckets), interval=int(1000 / fps), blit=False)
    out_path = plots_dir / "network_percolation_evolution.gif"
    anim.save(out_path, writer=PillowWriter(fps=fps))
    plt.close(fig)
    print(f"[OK] Zapisano {out_path}")


def generate_q_sweep_gif(module_dir: Path, run_dir: Path, plots_dir: Path, target_min: int, dq_anim: float, fps: int):
    qc_df = pd.read_csv(run_dir / "qc_timeseries.csv")
    available = sorted(qc_df["bucket_start_sec"].unique())
    t_sec = min(available, key=lambda x: abs(x - target_min * 60.0))
    actual_min = int(round(t_sec / 60.0))
    q_c = float(qc_df.loc[qc_df["bucket_start_sec"] == t_sec, "q_c"].iloc[0])

    bn_path = run_dir / "bottlenecks.csv"
    bn_df = pd.read_csv(bn_path) if bn_path.exists() else pd.DataFrame(columns=["bucket_start_sec", "edge_id"])

    print(f"[INFO] Generowanie animacji przejscia fazowego po q dla t = {actual_min} min (q_c = {q_c:.2f})...")
    net_info = load_network_and_ratios(module_dir, run_dir, {t_sec})
    r_vals = net_info["ratios_by_bucket"][t_sec]

    bn_idxs = {
        net_info["edge_id_to_idx"][eid]
        for eid in bn_df.loc[bn_df["bucket_start_sec"] == t_sec, "edge_id"]
        if eid in net_info["edge_id_to_idx"]
    }

    q_values = list(np.round(np.arange(0.0, 1.0 + 1e-9, dq_anim), 3))
    # Wstaw dokladne q_c, jesli nie ma go na siatce, oraz powtorz klatke q_c 4 razy dla efektu pauzy
    if all(abs(q - q_c) > 1e-6 for q in q_values):
        q_values.append(q_c)
        q_values.sort()
    frames_q = []
    for q in q_values:
        frames_q.append(q)
        if abs(q - q_c) <= 1e-6:
            frames_q.extend([q, q, q])

    fig, ax, lc = create_map_figure(net_info, with_bottlenecks_legend=True)
    title_text = ax.set_title("", fontsize=11.5, fontweight="bold", pad=10)
    scatter = ax.scatter([], [], s=52, color="#dc2626", edgecolor="white", linewidth=0.9, zorder=5)
    vmax_df = net_info["vmax_df"]

    def update(frame_idx: int):
        q = frames_q[frame_idx]
        at_crit = abs(q - q_c) <= (dq_anim * 0.6)
        show_bn = bn_idxs if at_crit else None
        colors, widths, gcc_sz, sgcc_sz = classify_edges_by_scc(net_info, r_vals, q, show_bn)
        lc.set_color(colors)
        lc.set_linewidth(widths)

        if show_bn:
            pts = []
            for e_idx in show_bn:
                row = vmax_df.iloc[e_idx]
                pts.append([0.5 * (row["start_lon"] + row["end_lon"]), 0.5 * (row["start_lat"] + row["end_lat"])])
            scatter.set_offsets(np.array(pts))
        else:
            scatter.set_offsets(np.empty((0, 2)))

        crit_tag = "  ★ PUNKT KRYTYCZNY q_c ★" if abs(q - q_c) <= 1e-6 else ""
        title_text.set_text(
            f"Przejście fazowe (t = {actual_min} min)  |  q = {q:.2f}  |  GCC = {gcc_sz}  |  SGCC = {sgcc_sz}{crit_tag}"
        )
        return lc, scatter, title_text

    fig.tight_layout()
    anim = FuncAnimation(fig, update, frames=len(frames_q), interval=int(1000 / fps), blit=False)
    out_path = plots_dir / f"percolation_sweep_t{actual_min}min.gif"
    anim.save(out_path, writer=PillowWriter(fps=fps))
    plt.close(fig)
    print(f"[OK] Zapisano {out_path}")


def generate_html_animations(module_dir: Path, run_dir: Path, plots_dir: Path, step_min: int, target_min: int, dq_html: float):
    qc_df = pd.read_csv(run_dir / "qc_timeseries.csv")
    bn_path = run_dir / "bottlenecks.csv"
    bn_df = pd.read_csv(bn_path) if bn_path.exists() else pd.DataFrame(columns=["bucket_start_sec", "edge_id"])
    phase_path = run_dir / "phase_transitions.csv"
    phase_df = pd.read_csv(phase_path) if phase_path.exists() else None

    all_buckets = sorted(qc_df["bucket_start_sec"].unique())
    selected_buckets = [b for idx, b in enumerate(all_buckets) if idx % step_min == 0]
    if all_buckets[-1] not in selected_buckets:
        selected_buckets.append(all_buckets[-1])

    print(f"[INFO] Ladowanie danych dla interaktywnego HTML ({len(selected_buckets)} klatek czasowych)...")
    net_info = load_network_and_ratios(module_dir, run_dir, set(selected_buckets))
    edges_json, bounds = _build_projected_edges(net_info, include_topology=False)
    edges_json_topo, _ = _build_projected_edges(net_info, include_topology=True)

    qc_lookup = qc_df.set_index("bucket_start_sec")
    bn_by_bucket: dict[float, list[int]] = {}
    for t_sec, grp in bn_df.groupby("bucket_start_sec"):
        idxs = [net_info["edge_id_to_idx"][eid] for eid in grp["edge_id"] if eid in net_info["edge_id_to_idx"]]
        bn_by_bucket[float(t_sec)] = idxs

    # 1. HTML ewolucji w czasie
    time_frames = []
    for t_sec in selected_buckets:
        t_min = int(round(t_sec / 60.0))
        q_c = float(qc_lookup.loc[t_sec, "q_c"])
        r_vals = net_info["ratios_by_bucket"][t_sec]
        bn_list = bn_by_bucket.get(float(t_sec), [])
        states, gcc_sz, sgcc_sz = compute_edge_states_array(net_info, r_vals, q_c, set(bn_list))
        r_quant = np.clip(np.round(r_vals * 255.0), 0, 255).astype(np.uint8)

        time_frames.append({
            "t_min": t_min,
            "q_c": round(q_c, 4),
            "gcc": gcc_sz,
            "sgcc": sgcc_sz,
            "bn": bn_list,
            "states_b64": base64.b64encode(states.tobytes()).decode("ascii"),
            "r_b64": base64.b64encode(r_quant.tobytes()).decode("ascii"),
        })

    write_interactive_html(
        plots_dir / "network_percolation_evolution.html",
        title="Interaktywna ewolucja perkolacji sieci drogowej Wrocławia",
        subtitle=f"Przebieg w czasie t = 0–{time_frames[-1]['t_min']} min w punkcie q_c(t)",
        payload={
            "mode": "time",
            "bounds": bounds,
            "edges": edges_json,
            "frames": time_frames,
        },
    )

    # 2. HTML 2D (wybor czasu t + przejscie po progu q z live SCC w JS)
    q_grid = np.round(np.arange(0.0, 1.0 + 1e-9, dq_html), 4)
    q_values_list = [float(min(1.0, q)) for q in q_grid]

    phase_by_bucket = {}
    if phase_df is not None and not phase_df.empty:
        for t_sec, grp in phase_df.groupby("bucket_start_sec"):
            grp_sorted = grp.sort_values("q")
            # Dopasuj krzywa do siatki q_values_list
            gcc_interp = np.interp(q_values_list, grp_sorted["q"].to_numpy(), grp_sorted["gcc_size"].to_numpy())
            sgcc_interp = np.interp(q_values_list, grp_sorted["q"].to_numpy(), grp_sorted["sgcc_size"].to_numpy())
            arr = np.empty(2 * len(q_values_list), dtype=np.dtype("<u2"))
            arr[0::2] = np.clip(np.round(gcc_interp), 0, 65535).astype(np.dtype("<u2"))
            arr[1::2] = np.clip(np.round(sgcc_interp), 0, 65535).astype(np.dtype("<u2"))
            phase_by_bucket[float(t_sec)] = arr

    times_payload = []
    default_time_idx = 0
    best_diff = 1e9
    for idx, t_sec in enumerate(selected_buckets):
        t_min = int(round(t_sec / 60.0))
        if abs(t_min - target_min) < best_diff:
            best_diff = abs(t_min - target_min)
            default_time_idx = idx

        q_c = float(qc_lookup.loc[t_sec, "q_c"])
        r_vals = net_info["ratios_by_bucket"][t_sec]
        bn_list = bn_by_bucket.get(float(t_sec), [])

        # Rzadkie kodowanie krawedzi z r_ij < 1.0 jako pary (edge_idx, r_10000) w <u2
        lt_mask = r_vals < 0.99995
        lt_indices = np.nonzero(lt_mask)[0]
        r_10000 = np.clip(np.round(r_vals[lt_indices] * 10000.0), 0, 10000).astype(np.dtype("<u2"))
        sparse_arr = np.empty(2 * len(lt_indices), dtype=np.dtype("<u2"))
        sparse_arr[0::2] = lt_indices.astype(np.dtype("<u2"))
        sparse_arr[1::2] = r_10000

        curve_arr = phase_by_bucket.get(float(t_sec))
        if curve_arr is None:
            curve_arr = np.zeros(2 * len(q_values_list), dtype=np.dtype("<u2"))
            for qi, q_val in enumerate(q_values_list):
                _, g_sz, sg_sz = compute_edge_states_array(net_info, r_vals, q_val, None)
                curve_arr[2 * qi] = g_sz
                curve_arr[2 * qi + 1] = sg_sz

        times_payload.append({
            "t_min": t_min,
            "q_c": round(q_c, 4),
            "bn": bn_list,
            "sparse_b64": base64.b64encode(sparse_arr.tobytes()).decode("ascii"),
            "curve_b64": base64.b64encode(curve_arr.tobytes()).decode("ascii"),
        })

    # Usun ewentualny stary plik jednowymiarowy dla pojedynczej minuty
    old_single = plots_dir / f"percolation_sweep_t{target_min}min.html"
    if old_single.exists():
        old_single.unlink()

    write_interactive_html(
        plots_dir / "percolation_sweep.html",
        title="Interaktywne przejście fazowe po progu q dla dowolnego czasu t",
        subtitle="Wybierz minutę t, a następnie steruj progiem q ∈ [0.00, 1.00]",
        payload={
            "mode": "sweep2d",
            "n_nodes": net_info["n_nodes"],
            "dq": dq_html,
            "q_values": q_values_list,
            "default_time_idx": default_time_idx,
            "bounds": bounds,
            "edges": edges_json_topo,
            "times": times_payload,
        },
    )


def main():
    parser = argparse.ArgumentParser(description="Generuje interaktywny HTML5 i/lub animacje GIF perkolacji sieci drogowej Wroclawia.")
    parser.add_argument("--run-dir", type=str, default=None, help="Katalog wynikowy (np. output/percentile95_...)")
    parser.add_argument("--format", choices=["html", "gif", "all"], default="html", help="Format wyjsciowy: html (domyslnie), gif lub all")
    parser.add_argument("--step-min", type=int, default=1, help="Krok czasowy w minutach dla ewolucji (domyslnie 1 dla HTML, 3 dla GIF)")
    parser.add_argument("--sweep-min", type=int, default=95, help="Minuta dla animacji przejscia po q (domyslnie 95)")
    parser.add_argument("--dq", type=float, default=0.01, help="Krok progu q w przejsciu fazowym (domyslnie 0.01)")
    parser.add_argument("--fps", type=int, default=6, help="Liczba klatek na sekunde dla GIF (domyslnie 6)")
    args = parser.parse_args()

    module_dir = Path(__file__).resolve().parent.parent
    run_dir = resolve_run_dir(module_dir, args.run_dir)
    plots_dir = run_dir / "plots" / "D_interactive"
    plots_dir.mkdir(parents=True, exist_ok=True)

    print(f"[INFO] Katalog wynikowy: {run_dir}")
    print(f"[INFO] Katalog wizualizacji: {plots_dir}")

    if args.format in ("html", "all"):
        generate_html_animations(module_dir, run_dir, plots_dir, args.step_min, args.sweep_min, args.dq)

    if args.format in ("gif", "all"):
        gif_step = max(3, args.step_min) if args.step_min == 1 else args.step_min
        gif_dq = max(0.02, args.dq)
        generate_time_evolution_gif(module_dir, run_dir, plots_dir, gif_step, args.fps)
        generate_q_sweep_gif(module_dir, run_dir, plots_dir, args.sweep_min, gif_dq, max(4, args.fps - 1))


if __name__ == "__main__":
    main()
