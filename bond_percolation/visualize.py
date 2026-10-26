#!/usr/bin/env python3
"""
Skrypt do wizualizacji i analizy wynikow symulacji perkolacji krawedziowej (Bond Percolation).

Funkcjonalnosci:
1. Generowanie krzywych przejscia fazowego P(p) ze slupkami bledow i teoretycznym progiem pc = 0.50.
2. Wykresy czasu propagacji ognia (The Burning Method / BFS) wykazujace spowolnienie krytyczne (critical slowing down).
3. Analiza frakcji spalonych wezlow i otwartych/spalonych wiazan w funkcji prawdopodobienstwa p.
4. Generowanie zbiorczego dashboardu analitycznego (sweep_dashboard.png).
5. Renderowanie geometrii 2D sieci krawedziowej za pomoca matplotlib LineCollection:
   - krawedzie zamkniete (jasnoszare / przerywane)
   - krawedzie otwarte niespalone (niebieskie / stalowe)
   - krawedzie przewodzące pożar (kolorowane czasem fali ognia w colormap 'plasma')
   - wezly sieci z oznaczeniem zrodel ognia (r = 0) oraz tury dotarcia
"""

import sys
import os
import glob
import csv
import argparse
import numpy as np
import matplotlib.pyplot as plt
from matplotlib.collections import LineCollection
from matplotlib.colors import Normalize
from matplotlib.patches import Patch

THEORETICAL_PC_MAP = {
    'honeycomb': 0.652704,
    3: 0.652704,
    'square': 0.500000,
    4: 0.500000,
    'triangular': 0.347296,
    6: 0.347296,
    'moore': 0.252000,
    8: 0.252000,
}

def get_theoretical_pc(grid_type_val):
    if grid_type_val is None:
        return 0.500000
    try:
        if str(grid_type_val).isdigit():
            z = int(grid_type_val)
            if z in THEORETICAL_PC_MAP:
                return THEORETICAL_PC_MAP[z]
    except Exception:
        pass
    return THEORETICAL_PC_MAP.get(str(grid_type_val).lower(), 0.500000)

THEORETICAL_PC = 0.500000

def parse_args():
    parser = argparse.ArgumentParser(description="Wizualizacja wynikow symulacji perkolacji krawedziowej (Bond Percolation)")
    parser.add_argument("--dir", type=str, default=None, help="Katalog z wynikami (domyslnie najnowszy output_*)")
    parser.add_argument("--grid", type=str, default=None, help="Plik zrzutu sieci do narysowania (np. grids/grid_*.txt)")
    parser.add_argument("--all", action="store_true", help="Generuj komplet wykresow zbiorczych oraz mapy wszystkich zrzutow siatek")
    return parser.parse_args()

def get_latest_output_dir():
    """Wyszukuje najnowszy folder wyjsciowy symulacji."""
    if os.path.exists("latest_run.txt"):
        try:
            with open("latest_run.txt", "r") as f:
                d = f.read().strip()
                if d and os.path.isdir(d):
                    return d
        except Exception:
            pass

    if os.path.isdir("output_latest"):
        return "output_latest"

    candidates = [
        d for d in glob.glob("output*") 
        if os.path.isdir(d) and not d.endswith("plots")
    ]
    if candidates:
        candidates.sort(key=lambda d: os.path.getmtime(d), reverse=True)
        return candidates[0]

    return "output"

def find_grid_file(requested_path):
    """Inteligentnie wyszukuje plik siatki w biezacym lub najnowszych folderach."""
    if requested_path and os.path.isfile(requested_path):
        return requested_path

    filename = os.path.basename(requested_path) if requested_path else ""
    if requested_path and requested_path.isdigit():
        filename = f"grid_round_{requested_path}.txt"
    elif filename and not filename.endswith(".txt"):
        filename += ".txt"

    latest_dir = get_latest_output_dir()
    search_paths = []
    if latest_dir and os.path.isdir(latest_dir):
        search_paths.extend([
            os.path.join(latest_dir, "grids", filename),
            os.path.join(latest_dir, filename)
        ])

    all_output_dirs = sorted(
        [d for d in glob.glob("output*") if os.path.isdir(d)],
        key=lambda d: os.path.getmtime(d),
        reverse=True
    )
    for out_d in all_output_dirs:
        search_paths.extend([
            os.path.join(out_d, "grids", filename),
            os.path.join(out_d, filename)
        ])

    for p in search_paths:
        if os.path.isfile(p):
            if requested_path != p:
                print(f"[INFO] Znaleziono plik: '{p}'")
            return p

    available = []
    for out_d in all_output_dirs:
        available.extend(glob.glob(os.path.join(out_d, "**", "grid_*.txt"), recursive=True))

    print(f"\n[BLAD] Nie znaleziono pliku siatki: '{requested_path}'")
    if available:
        print("Dostepne pliki siatek:")
        for av in available[:10]:
            print(f"  - {av}")
    return None

def parse_bond_grid_file(filepath):
    """
    Odczytuje metadane oraz sekcje NODES, HORIZONTAL_BONDS, VERTICAL_BONDS
    oraz opcjonalnie DIAGONAL1_BONDS i DIAGONAL2_BONDS.
    """
    metadata = {}
    nodes_lines = []
    h_bonds_lines = []
    v_bonds_lines = []
    d1_bonds_lines = []
    d2_bonds_lines = []

    current_section = None

    try:
        with open(filepath, "r", encoding="utf-8") as f:
            for line in f:
                line_str = line.strip()
                if not line_str:
                    continue

                if line_str.startswith("# SECTION:"):
                    sec_name = line_str.split(":", 1)[1].strip()
                    current_section = sec_name
                    continue

                if line_str.startswith("#"):
                    parts = line_str[1:].split(":", 1)
                    if len(parts) == 2:
                        k, v = parts[0].strip(), parts[1].strip()
                        metadata[k] = v
                    continue

                row_vals = [int(x) for x in line_str.split()]
                if current_section == "NODES":
                    nodes_lines.append(row_vals)
                elif current_section == "HORIZONTAL_BONDS":
                    h_bonds_lines.append(row_vals)
                elif current_section == "VERTICAL_BONDS":
                    v_bonds_lines.append(row_vals)
                elif current_section == "DIAGONAL1_BONDS":
                    d1_bonds_lines.append(row_vals)
                elif current_section == "DIAGONAL2_BONDS":
                    d2_bonds_lines.append(row_vals)

    except Exception as e:
        print(f"[BLAD] Nie mozna odczytac pliku '{filepath}': {e}")
        return None, None, None, None, None, None

    nodes = np.array(nodes_lines, dtype=int) if nodes_lines else np.zeros((0, 0), dtype=int)
    h_bonds = np.array(h_bonds_lines, dtype=int) if h_bonds_lines else np.zeros((0, 0), dtype=int)
    v_bonds = np.array(v_bonds_lines, dtype=int) if v_bonds_lines else np.zeros((0, 0), dtype=int)
    d1_bonds = np.array(d1_bonds_lines, dtype=int) if d1_bonds_lines else np.zeros((0, 0), dtype=int)
    d2_bonds = np.array(d2_bonds_lines, dtype=int) if d2_bonds_lines else np.zeros((0, 0), dtype=int)

    return metadata, nodes, h_bonds, v_bonds, d1_bonds, d2_bonds

def plot_bond_grid(grid_path, output_img=None):
    """
    Rysuje geometrie sieci 2D za pomoca matplotlib LineCollection.
    """
    resolved_path = find_grid_file(grid_path)
    if not resolved_path:
        return False

    metadata, nodes, h_bonds, v_bonds, d1_bonds, d2_bonds = parse_bond_grid_file(resolved_path)
    if nodes is None or nodes.size == 0:
        print(f"[BLAD] Brak danych wezlow w pliku '{resolved_path}'.")
        return False

    h, w = nodes.shape
    round_id = metadata.get('Round_ID', '?')
    grid_type = metadata.get('Grid_Type', 'square')
    neighbors = metadata.get('Neighbors', 4)
    success = metadata.get('Success', '0') == '1'
    spread_time = metadata.get('Spread_Time', '?')
    percolation_time = metadata.get('Percolation_Time', '-')
    burned_nodes = metadata.get('Burned_Nodes', '?')
    open_bonds = metadata.get('Open_Bonds', '?')
    total_bonds = metadata.get('Total_Bonds', '?')
    p = metadata.get('Probability_p', '?')

    fig, ax = plt.subplots(figsize=(10, 10))
    fig.patch.set_facecolor('#111318')
    ax.set_facecolor('#111318')

    # Odcinki dla LineCollection
    closed_lines = []
    open_unburned_lines = []
    burned_lines = []
    burned_line_times = []

    # 1. Krawedzie poziome: lacza (c, -r) oraz (c + 1, -r)
    for r in range(h):
        for c in range(w - 1):
            p1 = (c, -r)
            p2 = (c + 1, -r)
            bond_val = h_bonds[r, c] if (r < h_bonds.shape[0] and c < h_bonds.shape[1]) else 0
            if bond_val == -1:
                continue
            is_open = (bond_val == 1)

            u_state = nodes[r, c]
            v_state = nodes[r, c + 1]

            if not is_open:
                closed_lines.append((p1, p2))
            else:
                if u_state >= 1 and v_state >= 1:
                    burned_lines.append((p1, p2))
                    burned_line_times.append(max(u_state, v_state))
                else:
                    open_unburned_lines.append((p1, p2))

    # 2. Krawedzie pionowe: lacza (c, -r) oraz (c, -(r + 1))
    for r in range(h - 1):
        for c in range(w):
            p1 = (c, -r)
            p2 = (c, -(r + 1))
            bond_val = v_bonds[r, c] if (r < v_bonds.shape[0] and c < v_bonds.shape[1]) else 0
            if bond_val == -1:
                continue
            is_open = (bond_val == 1)

            u_state = nodes[r, c]
            v_state = nodes[r + 1, c]

            if not is_open:
                closed_lines.append((p1, p2))
            else:
                if u_state >= 1 and v_state >= 1:
                    burned_lines.append((p1, p2))
                    burned_line_times.append(max(u_state, v_state))
                else:
                    open_unburned_lines.append((p1, p2))

    # 3. Krawedzie ukosne d1 (Down-Right)
    if d1_bonds is not None and d1_bonds.size > 0:
        for r in range(min(h - 1, d1_bonds.shape[0])):
            for c in range(min(w - 1, d1_bonds.shape[1])):
                bond_val = d1_bonds[r, c]
                if bond_val == -1:
                    continue
                p1 = (c, -r)
                p2 = (c + 1, -(r + 1))
                u_state = nodes[r, c]
                v_state = nodes[r + 1, c + 1]
                if bond_val == 1:
                    if u_state >= 1 and v_state >= 1:
                        burned_lines.append((p1, p2))
                        burned_line_times.append(max(u_state, v_state))
                    else:
                        open_unburned_lines.append((p1, p2))
                else:
                    closed_lines.append((p1, p2))

    # 4. Krawedzie ukosne d2 (Down-Left)
    if d2_bonds is not None and d2_bonds.size > 0:
        for r in range(min(h - 1, d2_bonds.shape[0])):
            for col in range(min(w - 1, d2_bonds.shape[1])):
                bond_val = d2_bonds[r, col]
                if bond_val == -1:
                    continue
                p1 = (col + 1, -r)
                p2 = (col, -(r + 1))
                u_state = nodes[r, col + 1]
                v_state = nodes[r + 1, col]
                if bond_val == 1:
                    if u_state >= 1 and v_state >= 1:
                        burned_lines.append((p1, p2))
                        burned_line_times.append(max(u_state, v_state))
                    else:
                        open_unburned_lines.append((p1, p2))
                else:
                    closed_lines.append((p1, p2))

    # Rysowanie krawedzi zamknietych
    if closed_lines:
        lc_closed = LineCollection(closed_lines, colors='#24283b', linewidths=0.7, linestyle=':')
        ax.add_collection(lc_closed)

    # Rysowanie krawedzi otwartych (niespalonych)
    if open_unburned_lines:
        lc_open = LineCollection(open_unburned_lines, colors='#41a6b5', linewidths=1.2, alpha=0.7)
        ax.add_collection(lc_open)

    # Rysowanie krawedzi spalonych z gradientem czasowym
    max_turn = max(int(spread_time) if spread_time.isdigit() else 2, 2)
    norm = Normalize(vmin=1, vmax=max_turn)
    cmap = plt.get_cmap('plasma')

    if burned_lines:
        burned_colors = [cmap(norm(t)) for t in burned_line_times]
        lc_burned = LineCollection(burned_lines, colors=burned_colors, linewidths=2.2, zorder=3)
        ax.add_collection(lc_burned)

    # Wezly
    unburned_x = []
    unburned_y = []
    burned_x = []
    burned_y = []
    burned_t = []

    for r in range(h):
        for c in range(w):
            st = nodes[r, c]
            if st == 0:
                unburned_x.append(c)
                unburned_y.append(-r)
            else:
                burned_x.append(c)
                burned_y.append(-r)
                burned_t.append(st)

    if unburned_x:
        ax.scatter(unburned_x, unburned_y, s=12, color='#565f89', alpha=0.5, zorder=2)

    if burned_x:
        scatter_burned = ax.scatter(
            burned_x, burned_y, s=28, c=burned_t, cmap=cmap, norm=norm, 
            edgecolors='white', linewidths=0.5, zorder=4
        )
        cbar = plt.colorbar(scatter_burned, ax=ax, fraction=0.035, pad=0.03)
        cbar.set_label("Tura dotarcia ognia (BFS)", color='white', fontsize=10)
        cbar.ax.yaxis.set_tick_params(color='white')
        plt.setp(plt.getp(cbar.ax.axes, 'yticklabels'), color='white')

    status_str = "SUKCES (Perkolacja)" if success else "PORAZKA (Brak polaczenia)"
    status_color = "#9ece6a" if success else "#f7768e"
    perc_info = f" | Tura dotarcia dna: {percolation_time}" if success and percolation_time != '-' else ""

    ax.set_title(
        f"Perkolacja Krawędziowa {w}x{h} ({grid_type}, z={neighbors}) | Runda #{round_id} (p = {p}) | {status_str}\n"
        f"Czas pożaru: {spread_time} tur{perc_info} | Spalone węzły: {burned_nodes}/{w*h} | Wiązania otwarte: {open_bonds}/{total_bonds}",
        fontsize=12, fontweight='bold', color=status_color, pad=12
    )

    ax.set_xlim(-0.5, w - 0.5)
    ax.set_ylim(-h + 0.5, 0.5)
    ax.set_aspect('equal')
    ax.tick_params(colors='white')
    for spine in ax.spines.values():
        spine.set_color('#565f89')

    ax.set_xlabel("Kolumna (x)", color='white')
    ax.set_ylabel("Wiersz (y) [Góra -> Dół]", color='white')

    legend_elements = [
        Patch(facecolor='#24283b', edgecolor='gray', label='Krawędź zamknięta (0)'),
        Patch(facecolor='#41a6b5', edgecolor='white', label='Krawędź otwarta niespalona (1)'),
        Patch(facecolor='darkorange', edgecolor='white', label='Klaster przewodzący / ogień'),
    ]
    ax.legend(handles=legend_elements, loc='lower left', facecolor='#1f2335', edgecolor='white', 
              labelcolor='white', framealpha=0.9, fontsize=9)

    plt.tight_layout()

    if not output_img:
        base_name = os.path.splitext(os.path.basename(resolved_path))[0]
        parent_dir = os.path.dirname(os.path.dirname(os.path.abspath(resolved_path)))
        plots_dir = os.path.join(parent_dir, "plots")
        output_img = os.path.join(plots_dir, f"{base_name}.png")

    os.makedirs(os.path.dirname(os.path.abspath(output_img)), exist_ok=True)
    plt.savefig(output_img, dpi=200, facecolor=fig.get_facecolor(), edgecolor='none')
    plt.close()
    print(f"[Wizualizacja] Zapisano obraz sieci: {output_img}")
    return True

def load_aggregated_summary(csv_path):
    """Wczytuje plik percolation_summary.csv."""
    rows = []
    if not os.path.exists(csv_path):
        return rows

    try:
        with open(csv_path, 'r', encoding='utf-8') as f:
            reader = csv.DictReader(f)
            for r in reader:
                rows.append({
                    'width': int(r['Width']),
                    'height': int(r['Height']),
                    'grid_type': r.get('Grid_Type', 'square'),
                    'neighbors': int(r.get('Neighbors', 4)) if r.get('Neighbors') else 4,
                    'p': float(r['Probability_p']),
                    'rounds': int(r['Rounds']),
                    'prob': float(r['Percolation_Probability']),
                    'std_error': float(r['Std_Error']),
                    'avg_spread_time': float(r['Avg_Spread_Time']),
                    'avg_spread_time_succ': float(r['Avg_Spread_Time_Succ']),
                    'avg_spread_time_fail': float(r['Avg_Spread_Time_Fail']),
                    'avg_burned_nodes': float(r['Avg_Burned_Nodes']),
                    'avg_burned_fraction': float(r['Avg_Burned_Fraction']),
                    'avg_open_bonds': float(r.get('Avg_Open_Bonds', 0.0)),
                    'avg_burned_bonds': float(r.get('Avg_Burned_Bonds', 0.0)),
                })
    except Exception as e:
        print(f"[BLAD] Blad podczas parsowania {csv_path}: {e}")
    return rows

def plot_parameter_sweep(rows, output_dir):
    """Generuje komplet wykresow przejscia fazowego i dashboard."""
    os.makedirs(output_dir, exist_ok=True)

    first_row = rows[0] if rows else {}
    grid_type_name = first_row.get('grid_type', 'square')
    neighbors_cnt = first_row.get('neighbors', 4)
    theor_pc = get_theoretical_pc(grid_type_name)

    groups = {}
    for r in rows:
        key = (r['width'], r['height'])
        if key not in groups:
            groups[key] = []
        groups[key].append(r)

    for k in groups:
        groups[k].sort(key=lambda x: x['p'])

    # Wykres 1: P(p) vs p
    plt.figure(figsize=(9, 6))
    for (w, h), pt_list in groups.items():
        p_vals = [pt['p'] for pt in pt_list]
        prob_vals = [pt['prob'] for pt in pt_list]
        err_vals = [pt['std_error'] for pt in pt_list]
        label = f"Siatka {w}x{h} (N={pt_list[0]['rounds']})"
        plt.errorbar(p_vals, prob_vals, yerr=err_vals, fmt='-o', capsize=4, 
                     linewidth=2, markersize=5, label=label)

    plt.axvline(x=theor_pc, color='red', linestyle='--', linewidth=1.5, 
                label=f'Ścisły próg krytyczny $p_c = {theor_pc:.6f}$')
    plt.axhline(y=0.5, color='gray', linestyle=':', alpha=0.6)
    
    plt.title(f"Krzywa Perkolacji Krawędziowej: $P(p)$ ({grid_type_name}, z={neighbors_cnt} sąsiadów)", 
              fontsize=13, fontweight='bold')
    plt.xlabel("Prawdopodobieństwo otwarcia krawędzi ($p$)", fontsize=11)
    plt.ylabel("Prawdopodobieństwo perkolacji $P(p)$", fontsize=11)
    plt.ylim(-0.05, 1.05)
    plt.grid(True, linestyle='--', alpha=0.6)
    plt.legend(loc='lower right', framealpha=0.9, fontsize=10)
    plt.tight_layout()

    out1 = os.path.join(output_dir, "percolation_curve_P_vs_p.png")
    plt.savefig(out1, dpi=200)
    plt.close()
    print(f"[Wykres] Zapisano: {out1}")

    # Wykres 2: Czas rozprzestrzeniania vs p (Critical Slowing Down)
    plt.figure(figsize=(9, 6))
    for (w, h), pt_list in groups.items():
        p_vals = [pt['p'] for pt in pt_list]
        time_vals = [pt['avg_spread_time'] for pt in pt_list]
        plt.plot(p_vals, time_vals, '-s', linewidth=2, markersize=5, label=f"Średni czas (Siatka {w}x{h})")

        # Rozbicie na udane i nieudane
        succ_times = [pt['avg_spread_time_succ'] for pt in pt_list]
        fail_times = [pt['avg_spread_time_fail'] for pt in pt_list]
        if any(t > 0 for t in succ_times):
            plt.plot(p_vals, succ_times, '--^', color='green', alpha=0.6, label='Tylko udane (perkolujące)')
        if any(t > 0 for t in fail_times):
            plt.plot(p_vals, fail_times, ':v', color='crimson', alpha=0.6, label='Tylko nieudane (uwięzione)')

    plt.axvline(x=theor_pc, color='red', linestyle='--', linewidth=1.5, 
                label=f'Ścisły próg $p_c = {theor_pc:.4f}$')
    plt.title(f"Średni Czas Propagacji Ognia ({grid_type_name}, z={neighbors_cnt}) w funkcji $p$", 
              fontsize=13, fontweight='bold')
    plt.xlabel("Prawdopodobieństwo otwarcia krawędzi ($p$)", fontsize=11)
    plt.ylabel("Średni czas pożaru (liczba tur)", fontsize=11)
    plt.grid(True, linestyle='--', alpha=0.6)
    plt.legend(loc='upper right', framealpha=0.9, fontsize=10)
    plt.tight_layout()

    out2 = os.path.join(output_dir, "spread_time_vs_p.png")
    plt.savefig(out2, dpi=200)
    plt.close()
    print(f"[Wykres] Zapisano: {out2}")

    # Wykres 3: Frakcja spalonych wezlow vs p
    plt.figure(figsize=(9, 6))
    for (w, h), pt_list in groups.items():
        p_vals = [pt['p'] for pt in pt_list]
        frac_vals = [pt['avg_burned_fraction'] * 100.0 for pt in pt_list]
        plt.plot(p_vals, frac_vals, '-^', linewidth=2, markersize=5, label=f"Siatka {w}x{h}")

    plt.axvline(x=theor_pc, color='red', linestyle='--', linewidth=1.5, 
                label=f'Ścisły próg $p_c = {theor_pc:.4f}$')
    plt.title(f"Frakcja Spalonych Węzłów ({grid_type_name}, z={neighbors_cnt}) w funkcji $p$", 
              fontsize=13, fontweight='bold')
    plt.xlabel("Prawdopodobieństwo otwarcia krawędzi ($p$)", fontsize=11)
    plt.ylabel("Spalone węzły (%)", fontsize=11)
    plt.ylim(-2, 102)
    plt.grid(True, linestyle='--', alpha=0.6)
    plt.legend(loc='upper left', framealpha=0.9, fontsize=10)
    plt.tight_layout()

    out3 = os.path.join(output_dir, "burned_fraction_vs_p.png")
    plt.savefig(out3, dpi=200)
    plt.close()
    print(f"[Wykres] Zapisano: {out3}")

    # Wykres 4: Dashboard 3-panelowy
    fig, axes = plt.subplots(1, 3, figsize=(18, 5.5))
    
    # Panel 1: P(p)
    ax = axes[0]
    for (w, h), pt_list in groups.items():
        ax.errorbar([pt['p'] for pt in pt_list], [pt['prob'] for pt in pt_list], 
                    yerr=[pt['std_error'] for pt in pt_list], fmt='-o', capsize=3, label=f'{w}x{h}')
    ax.axvline(x=theor_pc, color='red', linestyle='--', label=f'$p_c={theor_pc:.4f}$')
    ax.set_title(f"P(p) [{grid_type_name}, z={neighbors_cnt}]", fontweight='bold')
    ax.set_xlabel("Prawdopodobieństwo krawędzi ($p$)")
    ax.set_ylabel("$P(p)$")
    ax.grid(True, linestyle='--', alpha=0.5)
    ax.legend()

    # Panel 2: Sredni czas
    ax = axes[1]
    for (w, h), pt_list in groups.items():
        ax.plot([pt['p'] for pt in pt_list], [pt['avg_spread_time'] for pt in pt_list], '-s', label=f'{w}x{h}')
    ax.axvline(x=theor_pc, color='red', linestyle='--', label=f'$p_c={theor_pc:.4f}$')
    ax.set_title("Średni czas propagacji pożaru", fontweight='bold')
    ax.set_xlabel("Prawdopodobieństwo krawędzi ($p$)")
    ax.set_ylabel("Liczba tur (kroków BFS)")
    ax.grid(True, linestyle='--', alpha=0.5)
    ax.legend()

    # Panel 3: Frakcja spalonych wezlow
    ax = axes[2]
    for (w, h), pt_list in groups.items():
        ax.plot([pt['p'] for pt in pt_list], [pt['avg_burned_fraction'] * 100 for pt in pt_list], '-^', label=f'{w}x{h}')
    ax.axvline(x=theor_pc, color='red', linestyle='--', label=f'$p_c={theor_pc:.4f}$')
    ax.set_title("Frakcja spalonych węzłów", fontweight='bold')
    ax.set_xlabel("Prawdopodobieństwo krawędzi ($p$)")
    ax.set_ylabel("Spalone węzły (%)")
    ax.grid(True, linestyle='--', alpha=0.5)
    ax.legend()

    plt.suptitle(f"Podsumowanie Przejścia Fazowego w Perkolacji Krawędziowej 2D ({grid_type_name}, z={neighbors_cnt})", fontsize=14, fontweight='bold')
    plt.tight_layout()

    out_dash = os.path.join(output_dir, "sweep_dashboard.png")
    plt.savefig(out_dash, dpi=200)
    plt.close()
    print(f"[Dashboard] Zapisano zbiorczy dashboard: {out_dash}")

def main():
    args = parse_args()

    # 1. Jesli uzytkownik wskazal konkretny plik siatki
    if args.grid:
        plot_bond_grid(args.grid)
        return

    # 2. Katalog analizy
    target_dir = args.dir or get_latest_output_dir()
    if not os.path.isdir(target_dir):
        print(f"[BLAD] Katalog wynikow nie istnieje: {target_dir}")
        print("Uruchom najpierw symulacje (np. 'make run' lub 'make run_quick').")
        sys.exit(1)

    print(f"[INFO] Analiza wynikow w katalogu: {target_dir}")
    plots_dir = os.path.join(target_dir, "plots")
    os.makedirs(plots_dir, exist_ok=True)

    # 3. Wczytanie i wykresy serii pomiarowej
    summary_csv = os.path.join(target_dir, "percolation_summary.csv")
    if os.path.isfile(summary_csv):
        rows = load_aggregated_summary(summary_csv)
        if rows:
            print(f"[INFO] Wczytano {len(rows)} punktow pomiarowych z {summary_csv}.")
            plot_parameter_sweep(rows, plots_dir)
        else:
            print(f"[OSTRZEZENIE] Plik {summary_csv} jest pusty.")
    else:
        print(f"[INFO] Brak pliku {summary_csv}. Pomijanie wykresow serii.")

    # 4. Generowanie map sieci krawedziowej dla znalezionych plikow grid_*.txt
    grid_files = glob.glob(os.path.join(target_dir, "grids", "grid_*.txt"))
    if not grid_files:
        grid_files = glob.glob(os.path.join(target_dir, "grid_*.txt"))

    if grid_files:
        print(f"[INFO] Znaleziono {len(grid_files)} zrzutow sieci krawedziowej.")
        to_plot = grid_files if args.all else grid_files[:6]
        for gf in to_plot:
            plot_bond_grid(gf)
        if len(grid_files) > len(to_plot):
            print(f"[INFO] Wygenerowano pierwsze {len(to_plot)} map sieci. Uzyj '--all' aby wygenerowac wszystkie.")

    print(f"\n[SUKCES] Wykresy i wizualizacje zapisano w: {plots_dir}/")

if __name__ == "__main__":
    main()
