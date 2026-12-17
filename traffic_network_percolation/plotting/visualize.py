#!/usr/bin/env python3
"""
Skrypt wizualizacji wynikow perkolacji w dynamicznej sieci ruchu drogowego Wroclawia.
Generuje wykresy analogiczne do publikacji Li et al. (PNAS 2015):
  1. qc_evolution.png                 - Ewolucja progu krytycznego q_c(t) w czasie (Fig. 2E)
  2. phase_transitions.png            - Krzywe przejscia fazowego GCC(q) i SGCC(q) (Fig. 2D)
  3. bottlenecks_zipf_and_top.png     - Rozklad Zipfa i ranking Top 15 waskich gardel (Fig. 3D/4B)
  4. bottlenecks_temporal_evolution.png - Ewolucja aktywnosci waskich gardel w czasie (Fig. 4)
  5. wroclaw_bottlenecks_map.png      - Mapa przestrzenna sieci Wroclawia z waskimi gardlami
  6. qc_comparison_vmax.png           - (Opcjonalnie) Porownanie trybow percentile95 vs speed_limit
"""

import argparse
import glob
import json
import os
import sys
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
        rel = latest_file.read_text(encoding="utf-8").strip().splitlines()[0]
        p = Path(rel)
        if not p.is_absolute():
            p = base_dir / p
        if p.exists():
            return p

    candidates = sorted(
        [Path(d) for d in glob.glob(str(base_dir / "output_*")) if os.path.isdir(d)],
        key=lambda x: x.stat().st_mtime,
        reverse=True,
    )
    if candidates:
        return candidates[0]

    default_out = base_dir / "output"
    if default_out.exists():
        return default_out

    raise FileNotFoundError("Nie znaleziono zadnego katalogu wynikowego. Uruchom najpierw symulator C++.")


def find_latest_by_mode(base_dir: Path, mode_prefix: str) -> Path | None:
    candidates = sorted(
        [Path(d) for d in glob.glob(str(base_dir / f"output_{mode_prefix}_*")) if os.path.isdir(d)],
        key=lambda x: x.stat().st_mtime,
        reverse=True,
    )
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


def plot_qc_evolution(qc_df: pd.DataFrame, plots_dir: Path, label: str):
    t_min = qc_df["bucket_start_sec"] / 60.0

    fig, (ax1, ax2) = plt.subplots(2, 1, figsize=(11, 7.2), sharex=True, gridspec_kw={"height_ratios": [1.4, 1.0]})

    # Gorna os: q_c(t) + srednia kroczaca
    ax1.plot(t_min, qc_df["q_c"], color="#1f77b4", alpha=0.45, linewidth=1.2, label="$q_c(t)$ (okna 1-min)")
    roll = qc_df["q_c"].rolling(window=10, center=True, min_periods=1).mean()
    ax1.plot(t_min, roll, color="#0b3c6d", linewidth=2.2, label="Średnia krocząca (10 min)")
    ax1.set_ylabel("Próg krytyczny $q_c$", fontsize=11)
    ax1.set_ylim(-0.03, 1.05)
    ax1.set_title(f"Ewolucja progu perkolacji $q_c(t)$ w sieci drogowej Wrocławia [{label}]", fontsize=12, fontweight="bold")
    ax1.legend(loc="upper right")

    ax1_r = ax1.twinx()
    ax1_r.spines["top"].set_visible(False)
    ax1_r.plot(t_min, qc_df["mean_r_ij"], color="#2ca02c", linestyle="--", linewidth=1.6, alpha=0.85, label="Średnie $r_{ij}(t)$")
    ax1_r.set_ylabel("Średnia prędkość względna $\\langle r_{ij} \\rangle$", color="#2ca02c", fontsize=10)
    ax1_r.tick_params(axis="y", labelcolor="#2ca02c")
    ax1_r.set_ylim(0.0, 1.05)

    # Dolna os: GCC(q_c), SGCC(q_c) oraz liczba zakorkowanych krawedzi
    ax2.plot(t_min, qc_df["gcc_at_qc"], color="#2b8cbe", linewidth=1.6, label="GCC przy $q_c$")
    ax2.plot(t_min, qc_df["sgcc_at_qc"], color="#e6550d", linewidth=1.6, label="SGCC przy $q_c$")
    ax2.set_xlabel("Czas symulacji $t$ [min]", fontsize=11)
    ax2.set_ylabel("Rozmiar klastra [węzły]", fontsize=11)
    ax2.legend(loc="upper left")

    ax2_r = ax2.twinx()
    ax2_r.spines["top"].set_visible(False)
    ax2_r.fill_between(t_min, 0, qc_df["congested_edges_lt_0_5"], color="#d62728", alpha=0.14, label="Drogi z $r_{ij} < 0.5$")
    ax2_r.set_ylabel("Liczba przeciążonych dróg ($r_{ij} < 0.5$)", color="#b22222", fontsize=10)
    ax2_r.tick_params(axis="y", labelcolor="#b22222")

    fig.tight_layout()
    out_path = plots_dir / "qc_evolution.png"
    fig.savefig(out_path)
    plt.close(fig)
    print(f"[OK] Zapisano {out_path}")


def plot_phase_transitions(phase_df: pd.DataFrame, qc_df: pd.DataFrame, plots_dir: Path):
    if phase_df is None or phase_df.empty:
        return

    # Wybierz 3 reprezentatywne chwile: wczesna faza (ok. 45 min), przejscie (ok. 95 min), szczyt zatorow (ok. 220 min)
    available_t = sorted(qc_df["bucket_start_sec"].unique())
    targets_sec = [2700.0, 5700.0, 13200.0]
    chosen = []
    for tgt in targets_sec:
        nearest = min(available_t, key=lambda x: abs(x - tgt))
        if nearest not in chosen:
            chosen.append(nearest)

    fig, axes = plt.subplots(1, len(chosen), figsize=(5.2 * len(chosen), 4.4), sharey=True)
    if len(chosen) == 1:
        axes = [axes]

    for ax, t_sec in zip(axes, chosen):
        sub = phase_df[phase_df["bucket_start_sec"] == t_sec]
        qc_row = qc_df[qc_df["bucket_start_sec"] == t_sec].iloc[0]
        qc_val = qc_row["q_c"]

        ax.plot(sub["q"], sub["gcc_size"], color="#1b9e77", linewidth=2.2, label="GCC ($G$)")
        ax_r = ax.twinx()
        ax_r.spines["top"].set_visible(False)
        ax_r.plot(sub["q"], sub["sgcc_size"], color="#d95f02", linewidth=2.0, linestyle="-", label="SGCC ($SG$)")
        ax_r.set_ylabel("SGCC [węzły]", color="#d95f02")
        ax_r.tick_params(axis="y", labelcolor="#d95f02")

        ax.axvline(qc_val, color="#333333", linestyle="--", linewidth=1.4, label=f"$q_c = {qc_val:.2f}$")
        ax.set_title(f"$t = {int(t_sec // 60)}$ min ($q_c = {qc_val:.2f}$)", fontsize=11, fontweight="bold")
        ax.set_xlabel("Próg prędkości względnej $q$")
        if ax is axes[0]:
            ax.set_ylabel("GCC [węzły]", color="#1b9e77")
        ax.legend(loc="lower left", fontsize=8.5)

    fig.suptitle("Przejście fazowe perkolacji sieci drogowej dla wybranych chwil czasu", fontsize=12, fontweight="bold")
    fig.tight_layout()
    out_path = plots_dir / "phase_transitions.png"
    fig.savefig(out_path)
    plt.close(fig)
    print(f"[OK] Zapisano {out_path}")


def plot_bottlenecks_ranking(summary_df: pd.DataFrame, plots_dir: Path):
    if summary_df is None or summary_df.empty:
        return

    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(13.5, 5.6), gridspec_kw={"width_ratios": [1.0, 1.35]})

    # Lewy panel: rozklad Zipfa czestosci wystapien
    ranks = summary_df["rank"].values
    occ = summary_df["occurrence_count"].values
    ax1.loglog(ranks, occ, "o-", markersize=4, color="#2b5c8f", linewidth=1.3)
    ax1.set_xlabel("Ranga odcinka drogowego (Zipf)", fontsize=10.5)
    ax1.set_ylabel("Liczba wystąpień jako wąskie gardło", fontsize=10.5)
    ax1.set_title("Rozkład częstości wąskich gardeł (skala log-log)", fontsize=11, fontweight="bold")

    # Prawy panel: Top 15 ulic
    top = summary_df.head(15).iloc[::-1].copy()
    labels = []
    for _, r in top.iterrows():
        name = str(r["name"]) if pd.notna(r["name"]) and str(r["name"]).strip() else str(r["edge_id"])
        if len(name) > 28:
            name = name[:25] + "..."
        hw = str(r["highway"])
        labels.append(f"{name} [{hw}]")

    colors = plt.cm.OrRd(np.linspace(0.38, 0.88, len(top)))
    bars = ax2.barh(range(len(top)), top["occurrence_count"], color=colors, edgecolor="#444444", linewidth=0.5)
    ax2.set_yticks(range(len(top)))
    ax2.set_yticklabels(labels, fontsize=8.8)
    ax2.set_xlabel("Liczba okien czasowych jako wąskie gardło", fontsize=10.5)
    ax2.set_title("Top 15 krytycznych wąskich gardeł we Wrocławiu", fontsize=11, fontweight="bold")

    for bar, (_, r) in zip(bars, top.iterrows()):
        ax2.text(
            bar.get_width() + 0.35,
            bar.get_y() + bar.get_height() / 2.0,
            f"{int(r['occurrence_count'])}x (ΔGCC≈{int(round(r['mean_delta_gcc_remove']))})",
            va="center",
            fontsize=8.2,
            color="#222222",
        )
    ax2.set_xlim(0, top["occurrence_count"].max() * 1.28)

    fig.tight_layout()
    out_path = plots_dir / "bottlenecks_zipf_and_top.png"
    fig.savefig(out_path)
    plt.close(fig)
    print(f"[OK] Zapisano {out_path}")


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

    fig.tight_layout()
    out_path = plots_dir / "bottlenecks_temporal_evolution.png"
    fig.savefig(out_path)
    plt.close(fig)
    print(f"[OK] Zapisano {out_path}")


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
        # Rysuj wszystkie zidentyfikowane waskie gardla (od najslabszych do najsilniejszych)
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

        # Podpisz Top 8 waskich gardel z unikaniem kolizji z ramka i soba nawzajem
        placed_boxes = []
        for _, r in summary_df.head(8).iterrows():
            mx = 0.5 * (r["start_lon"] + r["end_lon"])
            my = 0.5 * (r["start_lat"] + r["end_lat"])
            nm = str(r["name"]) if pd.notna(r["name"]) and str(r["name"]).strip() else str(r["highway"])
            ax.scatter([mx], [my], color="#b30000", s=34, zorder=5, edgecolor="white", linewidth=0.7)

            # Punkty po prawej stronie mapy podpisuj w lewo, zeby nie wchodzic na colorbar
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

    fig.tight_layout()
    out_path = plots_dir / "wroclaw_bottlenecks_map.png"
    fig.savefig(out_path)
    plt.close(fig)
    print(f"[OK] Zapisano {out_path}")


def plot_vmax_comparison(dir_p95: Path, dir_limit: Path, plots_dir: Path):
    df_p95 = pd.read_csv(dir_p95 / "qc_timeseries.csv")
    df_lim = pd.read_csv(dir_limit / "qc_timeseries.csv")

    t_p95 = df_p95["bucket_start_sec"] / 60.0
    t_lim = df_lim["bucket_start_sec"] / 60.0

    fig, ax = plt.subplots(figsize=(11, 4.8))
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

    fig.tight_layout()
    out_path = plots_dir / "qc_comparison_vmax.png"
    fig.savefig(out_path)
    plt.close(fig)
    print(f"[OK] Zapisano {out_path}")


def main():
    parser = argparse.ArgumentParser(description="Wizualizacja wynikow symulacji perkolacji ruchu drogowego.")
    parser.add_argument("--run-dir", type=str, default=None, help="Sciezka do katalogu wynikowego output_*")
    parser.add_argument("--compare", action="store_true", help="Wygeneruj rowniez porownanie percentile95 vs speed_limit")
    args = parser.parse_args()

    setup_style()
    module_dir = Path(__file__).resolve().parent.parent
    run_dir = resolve_run_dir(module_dir, args.run_dir)
    plots_dir = run_dir / "plots"
    plots_dir.mkdir(parents=True, exist_ok=True)

    print(f"[INFO] Katalog wynikowy: {run_dir}")

    qc_df = pd.read_csv(run_dir / "qc_timeseries.csv")
    phase_path = run_dir / "phase_transitions.csv"
    phase_df = pd.read_csv(phase_path) if phase_path.exists() else None
    summary_path = run_dir / "bottleneck_summary.csv"
    summary_df = pd.read_csv(summary_path) if summary_path.exists() else None
    bn_path = run_dir / "bottlenecks.csv"
    bn_df = pd.read_csv(bn_path) if bn_path.exists() else None

    plot_qc_evolution(qc_df, plots_dir, run_dir.name)
    plot_phase_transitions(phase_df, qc_df, plots_dir)
    plot_bottlenecks_ranking(summary_df, plots_dir)
    plot_temporal_evolution(bn_df, summary_df, plots_dir)
    plot_wroclaw_map(module_dir / "data" / "wroclaw_simulation_network.json", summary_df, plots_dir)

    if args.compare:
        dir_p95 = find_latest_by_mode(module_dir, "percentile95")
        dir_lim = find_latest_by_mode(module_dir, "speed_limit")
        if dir_p95 and dir_lim:
            plot_vmax_comparison(dir_p95, dir_lim, plots_dir)
        else:
            print("[OSTRZEZENIE] Brak obu katalogow (percentile95 i speed_limit) do porownania.")


if __name__ == "__main__":
    main()
