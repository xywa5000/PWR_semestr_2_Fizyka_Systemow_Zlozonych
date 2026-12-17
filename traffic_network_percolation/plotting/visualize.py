#!/usr/bin/env python3
"""
Skrypt wizualizacji wynikow perkolacji w dynamicznej sieci ruchu drogowego Wroclawia.
Kazdy wykres zapisywany jest jako osobny plik PNG w podkatalogu plots/ danego uruchomienia
(np. output/percentile95_YYYY-MM-DD_HH-MM-SS/plots/):
  1. qc_evolution.png                    - Przebieg progu krytycznego q_c(t)
  2. mean_r_ij_evolution.png             - Srednia predkosc wzgledna <r_ij(t)>
  3. clusters_at_qc_evolution.png        - Rozmiary GCC i SGCC w punkcie krytycznym q_c
  4. congested_edges_evolution.png       - Liczba drog przeciazonych (r_ij < 0.5)
  5. phase_transition_t<N>min.png        - Osobne krzywe przejscia fazowego GCC(q)/SGCC(q)
  6. bottlenecks_zipf.png                - Rozklad Zipfa czestosci waskich gardel
  7. bottlenecks_top15.png               - Ranking Top 15 krytycznych waskich gardel
  8. bottlenecks_temporal_evolution.png  - Mapa cieplna aktywnosci waskich gardel w czasie
  9. wroclaw_bottlenecks_map.png         - Mapa przestrzenna sieci Wroclawia z waskimi gardlami
 10. qc_comparison_vmax.png              - (Opcjonalnie) Porownanie percentile95 vs speed_limit
"""

import argparse
import glob
import json
import os
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.collections import LineCollection
import numpy as np
import pandas as pd


def resolve_run_dir(base_dir: Path, explicit_dir: str | None) -> Path:
    if explicit_dir:
        p = Path(explicit_dir)
        if not p.is_absolute():
            p = base_dir / p
        if not p.exists():
            raise FileNotFoundError(f"Nie znaleziono katalogu wynikowego: {p}")
        return p

    latest_file = base_dir / "latest_run.txt"
    if latest_file.exists():
        lines = latest_file.read_text(encoding="utf-8").strip().splitlines()
        if lines:
            p = Path(lines[0])
            if not p.is_absolute():
                p = base_dir / p
            if p.exists() and (p / "qc_timeseries.csv").exists():
                return p

    # Szukaj podkatalogow uruchomien wewnatrz output/
    output_dir = base_dir / "output"
    if output_dir.exists():
        sub_runs = sorted(
            [d for d in output_dir.iterdir() if d.is_dir() and (d / "qc_timeseries.csv").exists()],
            key=lambda x: x.stat().st_mtime,
            reverse=True,
        )
        if sub_runs:
            return sub_runs[0]
        if (output_dir / "qc_timeseries.csv").exists():
            return output_dir

    # Zgodnosc wsteczna ze starszymi katalogami output_*
    legacy_candidates = sorted(
        [Path(d) for d in glob.glob(str(base_dir / "output_*")) if os.path.isdir(d) and (Path(d) / "qc_timeseries.csv").exists()],
        key=lambda x: x.stat().st_mtime,
        reverse=True,
    )
    if legacy_candidates:
        return legacy_candidates[0]

    raise FileNotFoundError("Nie znaleziono zadnego katalogu wynikowego w output/. Uruchom najpierw symulator C++.")


def find_latest_by_mode(base_dir: Path, mode_prefix: str) -> Path | None:
    candidates = []
    output_dir = base_dir / "output"
    if output_dir.exists():
        candidates.extend(
            d for d in output_dir.glob(f"{mode_prefix}_*")
            if d.is_dir() and (d / "qc_timeseries.csv").exists()
        )
    candidates.extend(
        Path(d) for d in glob.glob(str(base_dir / f"output_{mode_prefix}_*"))
        if os.path.isdir(d) and (Path(d) / "qc_timeseries.csv").exists()
    )
    candidates.sort(key=lambda x: x.stat().st_mtime, reverse=True)
    return candidates[0] if candidates else None


def setup_style():
    plt.rcParams.update({
        "figure.dpi": 150,
        "savefig.dpi": 180,
        "axes.grid": True,
        "grid.alpha": 0.28,
        "grid.linestyle": "--",
        "axes.spines.top": False,
        "axes.spines.right": False,
        "font.size": 10,
    })


def save_fig(fig: plt.Figure, out_path: Path):
    fig.tight_layout()
    fig.savefig(out_path)
    plt.close(fig)
    print(f"[OK] Zapisano {out_path}")


def plot_qc_evolution(qc_df: pd.DataFrame, out_dir: Path):
    t_min = qc_df["bucket_start_sec"] / 60.0
    roll = qc_df["q_c"].rolling(window=10, center=True, min_periods=1).mean()

    fig, ax = plt.subplots(figsize=(10.5, 4.8))
    ax.plot(t_min, qc_df["q_c"], color="#1f77b4", alpha=0.45, linewidth=1.2, label="$q_c(t)$ (okna 1-min)")
    ax.plot(t_min, roll, color="#0b3c6d", linewidth=2.2, label="Średnia krocząca (10 min)")
    ax.set_xlabel("Czas symulacji $t$ [min]", fontsize=11)
    ax.set_ylabel("Próg krytyczny $q_c$", fontsize=11)
    ax.set_ylim(-0.03, 1.05)
    ax.set_title("Ewolucja progu perkolacji $q_c(t)$", fontsize=12, fontweight="bold")
    ax.legend(loc="upper right")
    save_fig(fig, out_dir / "qc_evolution.png")


def plot_mean_r_ij_evolution(qc_df: pd.DataFrame, out_dir: Path):
    t_min = qc_df["bucket_start_sec"] / 60.0

    fig, ax = plt.subplots(figsize=(10.5, 4.5))
    ax.plot(t_min, qc_df["mean_r_ij"], color="#2ca02c", linewidth=2.1, label="$\\langle r_{ij}(t) \\rangle$")
    ax.set_xlabel("Czas symulacji $t$ [min]", fontsize=11)
    ax.set_ylabel("Średnia prędkość względna $\\langle r_{ij} \\rangle$", fontsize=11)
    ax.set_ylim(0.0, 1.05)
    ax.set_title("Średnia prędkość względna w sieci w czasie", fontsize=12, fontweight="bold")
    ax.legend(loc="lower left")
    save_fig(fig, out_dir / "mean_r_ij_evolution.png")


def plot_clusters_at_qc_evolution(qc_df: pd.DataFrame, out_dir: Path):
    t_min = qc_df["bucket_start_sec"] / 60.0

    fig, ax = plt.subplots(figsize=(10.5, 4.6))
    ax.plot(t_min, qc_df["gcc_at_qc"], color="#2b8cbe", linewidth=1.7, label="GCC przy $q_c$")
    ax.plot(t_min, qc_df["sgcc_at_qc"], color="#e6550d", linewidth=1.7, label="SGCC przy $q_c$")
    ax.set_xlabel("Czas symulacji $t$ [min]", fontsize=11)
    ax.set_ylabel("Rozmiar klastra [węzły]", fontsize=11)
    ax.set_title("Rozmiary GCC i SGCC w punkcie krytycznym $q_c(t)$", fontsize=12, fontweight="bold")
    ax.legend(loc="upper right")
    save_fig(fig, out_dir / "clusters_at_qc_evolution.png")


def plot_congested_edges_evolution(qc_df: pd.DataFrame, out_dir: Path):
    t_min = qc_df["bucket_start_sec"] / 60.0

    fig, ax = plt.subplots(figsize=(10.5, 4.5))
    ax.fill_between(t_min, 0, qc_df["congested_edges_lt_0_5"], color="#d62728", alpha=0.22)
    ax.plot(t_min, qc_df["congested_edges_lt_0_5"], color="#b22222", linewidth=1.9, label="Odcinki z $r_{ij} < 0.5$")
    ax.set_xlabel("Czas symulacji $t$ [min]", fontsize=11)
    ax.set_ylabel("Liczba przeciążonych odcinków", fontsize=11)
    ax.set_title("Liczba przeciążonych dróg ($r_{ij} < 0.5$) w czasie", fontsize=12, fontweight="bold")
    ax.legend(loc="upper left")
    save_fig(fig, out_dir / "congested_edges_evolution.png")


def plot_phase_transitions(phase_df: pd.DataFrame, qc_df: pd.DataFrame, plots_dir: Path):
    if phase_df is None or phase_df.empty:
        return

    available_t = sorted(qc_df["bucket_start_sec"].unique())
    targets_sec = [2700.0, 5700.0, 13200.0]
    chosen = []
    for tgt in targets_sec:
        nearest = min(available_t, key=lambda x: abs(x - tgt))
        if nearest not in chosen:
            chosen.append(nearest)

    for t_sec in chosen:
        sub = phase_df[phase_df["bucket_start_sec"] == t_sec]
        qc_row = qc_df[qc_df["bucket_start_sec"] == t_sec].iloc[0]
        qc_val = qc_row["q_c"]
        t_min_int = int(t_sec // 60)

        fig, ax = plt.subplots(figsize=(7.2, 4.8))
        ax.plot(sub["q"], sub["gcc_size"], color="#1b9e77", linewidth=2.2, label="GCC ($G$)")
        ax.set_xlabel("Próg prędkości względnej $q$", fontsize=11)
        ax.set_ylabel("GCC [węzły]", color="#1b9e77", fontsize=11)
        ax.tick_params(axis="y", labelcolor="#1b9e77")

        ax_r = ax.twinx()
        ax_r.spines["top"].set_visible(False)
        ax_r.plot(sub["q"], sub["sgcc_size"], color="#d95f02", linewidth=2.0, label="SGCC ($SG$)")
        ax_r.set_ylabel("SGCC [węzły]", color="#d95f02", fontsize=11)
        ax_r.tick_params(axis="y", labelcolor="#d95f02")

        ax.axvline(qc_val, color="#333333", linestyle="--", linewidth=1.5, label=f"$q_c = {qc_val:.2f}$")
        ax.set_title(f"Przejście fazowe perkolacji dla $t = {t_min_int}$ min ($q_c = {qc_val:.2f}$)", fontsize=11.5, fontweight="bold")

        lines_1, labels_1 = ax.get_legend_handles_labels()
        lines_2, labels_2 = ax_r.get_legend_handles_labels()
        ax.legend(lines_1 + lines_2, labels_1 + labels_2, loc="lower left", fontsize=9)

        save_fig(fig, plots_dir / f"phase_transition_t{t_min_int}min.png")


def plot_bottlenecks_zipf(summary_df: pd.DataFrame, plots_dir: Path):
    if summary_df is None or summary_df.empty:
        return

    fig, ax = plt.subplots(figsize=(7.2, 5.0))
    ranks = summary_df["rank"].values
    occ = summary_df["occurrence_count"].values
    ax.loglog(ranks, occ, "o-", markersize=4.5, color="#2b5c8f", linewidth=1.4)
    ax.set_xlabel("Ranga odcinka drogowego (Zipf)", fontsize=11)
    ax.set_ylabel("Liczba wystąpień jako wąskie gardło", fontsize=11)
    ax.set_title("Rozkład częstości wąskich gardeł (skala log-log)", fontsize=12, fontweight="bold")
    save_fig(fig, plots_dir / "bottlenecks_zipf.png")


def plot_bottlenecks_top15(summary_df: pd.DataFrame, plots_dir: Path):
    if summary_df is None or summary_df.empty:
        return

    top = summary_df.head(15).iloc[::-1].copy()
    labels = []
    for _, r in top.iterrows():
        name = str(r["name"]) if pd.notna(r["name"]) and str(r["name"]).strip() else str(r["edge_id"])
        if len(name) > 28:
            name = name[:25] + "..."
        hw = str(r["highway"])
        labels.append(f"{name} [{hw}]")

    fig, ax = plt.subplots(figsize=(9.2, 5.8))
    colors = plt.cm.OrRd(np.linspace(0.38, 0.88, len(top)))
    bars = ax.barh(range(len(top)), top["occurrence_count"], color=colors, edgecolor="#444444", linewidth=0.5)
    ax.set_yticks(range(len(top)))
    ax.set_yticklabels(labels, fontsize=9)
    ax.set_xlabel("Liczba okien czasowych jako wąskie gardło", fontsize=11)
    ax.set_title("Top 15 krytycznych wąskich gardeł we Wrocławiu", fontsize=12, fontweight="bold")

    for bar, (_, r) in zip(bars, top.iterrows()):
        ax.text(
            bar.get_width() + 0.35,
            bar.get_y() + bar.get_height() / 2.0,
            f"{int(r['occurrence_count'])}x (ΔGCC≈{int(round(r['mean_delta_gcc_remove']))})",
            va="center",
            fontsize=8.5,
            color="#222222",
        )
    ax.set_xlim(0, top["occurrence_count"].max() * 1.28)
    save_fig(fig, plots_dir / "bottlenecks_top15.png")


def plot_temporal_evolution(bn_df: pd.DataFrame, summary_df: pd.DataFrame, plots_dir: Path):
    if bn_df is None or bn_df.empty or summary_df is None or summary_df.empty:
        return

    top15 = summary_df.head(15)
    top_ids = list(top15["edge_id"])
    id_to_label = {}
    for _, r in top15.iterrows():
        nm = str(r["name"]) if pd.notna(r["name"]) and str(r["name"]).strip() else str(r["edge_id"])
        if len(nm) > 26:
            nm = nm[:23] + "..."
        id_to_label[r["edge_id"]] = f"#{int(r['rank'])} {nm}"

    sub = bn_df[bn_df["edge_id"].isin(top_ids)].copy()
    sub["bin_15min"] = (sub["bucket_start_sec"] // 900).astype(int) * 15
    bins = sorted(range(0, int(bn_df["bucket_start_sec"].max() // 60) + 1, 15))
    mat = np.zeros((len(top_ids), len(bins)), dtype=int)

    for _, r in sub.iterrows():
        row_idx = top_ids.index(r["edge_id"])
        col_idx = bins.index(int(r["bin_15min"])) if int(r["bin_15min"]) in bins else -1
        if col_idx >= 0:
            mat[row_idx, col_idx] += 1

    fig, ax = plt.subplots(figsize=(12.5, 5.8))
    im = ax.imshow(mat, aspect="auto", cmap="YlOrRd", interpolation="nearest")
    ax.set_yticks(range(len(top_ids)))
    ax.set_yticklabels([id_to_label[eid] for eid in top_ids], fontsize=8.8)
    ax.set_xticks(range(len(bins)))
    ax.set_xticklabels([f"{b}'" for b in bins], rotation=45, fontsize=8.5)
    ax.set_xlabel("Przedział czasowy (okna 15-minutowe)", fontsize=10.5)
    ax.set_title("Ewolucja aktywności Top 15 wąskich gardeł w czasie (liczba minut w oknie 15-min)", fontsize=11.5, fontweight="bold")
    cbar = fig.colorbar(im, ax=ax, pad=0.02)
    cbar.set_label("Liczba wystąpień w 15 min")
    save_fig(fig, plots_dir / "bottlenecks_temporal_evolution.png")


def plot_wroclaw_map(network_json: Path, summary_df: pd.DataFrame, plots_dir: Path):
    with open(network_json, "r", encoding="utf-8") as f:
        net = json.load(f)

    bg_segments = []
    edge_coords = {}
    for e in net["edges"]:
        if e.get("highway") == "connector":
            continue
        coords = e.get("coords", [])
        if len(coords) >= 2:
            edge_coords[e["id"]] = coords
            bg_segments.append(coords)

    fig, ax = plt.subplots(figsize=(11, 9.5))
    lc_bg = LineCollection(bg_segments, colors="#c8cdd4", linewidths=0.65, alpha=0.85, zorder=1)
    ax.add_collection(lc_bg)

    if summary_df is not None and not summary_df.empty:
        max_occ = float(summary_df["occurrence_count"].max())
        rev_df = summary_df.iloc[::-1]
        bn_segs = []
        bn_colors = []
        bn_widths = []
        for _, r in rev_df.iterrows():
            eid = r["edge_id"]
            if eid not in edge_coords:
                continue
            occ_norm = float(r["occurrence_count"]) / max_occ
            bn_segs.append(edge_coords[eid])
            bn_colors.append(plt.cm.plasma_r(0.2 + 0.8 * occ_norm))
            bn_widths.append(1.2 + 3.8 * occ_norm)

        lc_bn = LineCollection(bn_segs, colors=bn_colors, linewidths=bn_widths, alpha=0.92, zorder=3)
        ax.add_collection(lc_bn)

        sm = plt.cm.ScalarMappable(
            cmap=plt.cm.plasma_r,
            norm=plt.Normalize(vmin=1, vmax=max_occ),
        )
        sm.set_array([])
        cbar = fig.colorbar(sm, ax=ax, shrink=0.68, pad=0.02)
        cbar.set_label("Liczba wystąpień jako wąskie gardło", fontsize=9.5)

        placed_boxes = []
        for _, r in summary_df.head(8).iterrows():
            mx = 0.5 * (r["start_lon"] + r["end_lon"])
            my = 0.5 * (r["start_lat"] + r["end_lat"])
            nm = str(r["name"]) if pd.notna(r["name"]) and str(r["name"]).strip() else str(r["highway"])
            ax.scatter([mx], [my], color="#b30000", s=34, zorder=5, edgecolor="white", linewidth=0.7)

            on_right = mx > 17.08
            halign = "right" if on_right else "left"
            dx_base = -10 if on_right else 10
            y_candidates = [10, -16, 24, -28, 36, -40]

            chosen_off = (dx_base, y_candidates[0])
            for dy in y_candidates:
                tx = mx + (-0.06 if on_right else 0.06)
                ty = my + dy * 0.00065
                collision = any(abs(tx - px) < 0.11 and abs(ty - py) < 0.011 for px, py in placed_boxes)
                if not collision:
                    chosen_off = (dx_base, dy)
                    placed_boxes.append((tx, ty))
                    break
            else:
                placed_boxes.append((mx + (-0.06 if on_right else 0.06), my + y_candidates[0] * 0.00065))

            ax.annotate(
                f"#{int(r['rank'])} {nm} ({int(r['occurrence_count'])}x)",
                xy=(mx, my),
                xytext=chosen_off,
                textcoords="offset points",
                ha=halign,
                fontsize=8.0,
                fontweight="bold",
                color="#1a1a1a",
                arrowprops=dict(arrowstyle="-", color="#666666", lw=0.7, shrinkA=0, shrinkB=2),
                bbox=dict(boxstyle="round,pad=0.2", facecolor="white", alpha=0.90, edgecolor="#b30000", linewidth=0.6),
                zorder=6,
            )

    ax.autoscale()
    ax.set_aspect(1.0 / np.cos(np.radians(51.1)))
    ax.set_xlabel("Długość geograficzna (°E)", fontsize=10.5)
    ax.set_ylabel("Szerokość geograficzna (°N)", fontsize=10.5)
    ax.set_title("Przestrzenny rozkład krytycznych wąskich gardeł w sieci drogowej Wrocławia", fontsize=12, fontweight="bold")
    save_fig(fig, plots_dir / "wroclaw_bottlenecks_map.png")


def plot_vmax_comparison(dir_p95: Path, dir_limit: Path, plots_dir: Path):
    df_p95 = pd.read_csv(dir_p95 / "qc_timeseries.csv")
    df_lim = pd.read_csv(dir_limit / "qc_timeseries.csv")

    t_p95 = df_p95["bucket_start_sec"] / 60.0
    t_lim = df_lim["bucket_start_sec"] / 60.0

    fig, ax = plt.subplots(figsize=(10.8, 4.8))
    ax.plot(t_p95, df_p95["q_c"], color="#1f77b4", alpha=0.35, linewidth=1.0)
    ax.plot(t_p95, df_p95["q_c"].rolling(10, center=True, min_periods=1).mean(),
            color="#1f77b4", linewidth=2.2, label="Tryb: 95. percentyl (artykuł Li et al.)")

    ax.plot(t_lim, df_lim["q_c"], color="#d62728", alpha=0.35, linewidth=1.0)
    ax.plot(t_lim, df_lim["q_c"].rolling(10, center=True, min_periods=1).mean(),
            color="#d62728", linewidth=2.2, label="Tryb: speed_limit_kmh (JSON)")

    ax.set_xlabel("Czas symulacji $t$ [min]", fontsize=11)
    ax.set_ylabel("Próg krytyczny $q_c(t)$", fontsize=11)
    ax.set_ylim(-0.03, 1.05)
    ax.set_title("Porównanie progu perkolacji $q_c(t)$ dla dwóch definicji $v_{\\max}$", fontsize=12, fontweight="bold")
    ax.legend(loc="upper right")
    save_fig(fig, plots_dir / "qc_comparison_vmax.png")


def main():
    parser = argparse.ArgumentParser(description="Wizualizacja wynikow symulacji perkolacji ruchu drogowego.")
    parser.add_argument("--run-dir", type=str, default=None, help="Sciezka do katalogu wynikowego (np. output/percentile95_...)")
    parser.add_argument("--compare", action="store_true", help="Wygeneruj rowniez porownanie percentile95 vs speed_limit")
    args = parser.parse_args()

    setup_style()
    module_dir = Path(__file__).resolve().parent.parent
    run_dir = resolve_run_dir(module_dir, args.run_dir)
    plots_dir = run_dir / "plots"
    dir_time = plots_dir / "A_time_evolution"
    dir_phase = plots_dir / "B_phase_transitions"
    dir_bn = plots_dir / "C_bottlenecks"
    for d in (dir_time, dir_phase, dir_bn):
        d.mkdir(parents=True, exist_ok=True)

    print(f"[INFO] Katalog wynikowy: {run_dir}")
    print(f"[INFO] Katalog wykresow: {plots_dir}")

    qc_df = pd.read_csv(run_dir / "qc_timeseries.csv")
    phase_path = run_dir / "phase_transitions.csv"
    phase_df = pd.read_csv(phase_path) if phase_path.exists() else None
    summary_path = run_dir / "bottleneck_summary.csv"
    summary_df = pd.read_csv(summary_path) if summary_path.exists() else None
    bn_path = run_dir / "bottlenecks.csv"
    bn_df = pd.read_csv(bn_path) if bn_path.exists() else None

    plot_qc_evolution(qc_df, dir_time)
    plot_mean_r_ij_evolution(qc_df, dir_time)
    plot_clusters_at_qc_evolution(qc_df, dir_time)
    plot_congested_edges_evolution(qc_df, dir_time)
    plot_phase_transitions(phase_df, qc_df, dir_phase)
    plot_bottlenecks_zipf(summary_df, dir_bn)
    plot_bottlenecks_top15(summary_df, dir_bn)
    plot_temporal_evolution(bn_df, summary_df, dir_bn)
    plot_wroclaw_map(module_dir / "data" / "wroclaw_simulation_network.json", summary_df, dir_bn)

    if args.compare:
        dir_p95 = find_latest_by_mode(module_dir, "percentile95")
        dir_lim = find_latest_by_mode(module_dir, "speed_limit")
        if dir_p95 and dir_lim:
            plot_vmax_comparison(dir_p95, dir_lim, dir_time)
        else:
            print("[OSTRZEZENIE] Brak obu katalogow (percentile95 i speed_limit) do porownania.")


if __name__ == "__main__":
    main()
