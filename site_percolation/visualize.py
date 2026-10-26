#!/usr/bin/env python3
"""
Skrypt do wizualizacji i analizy wynikow symulacji perkolacji wezlow (The Burning Method).
Automatycznie wykrywa serie pomiarowe (parameter sweep) i generuje:
- Krzywe przejscia fazowego P(p) z bledami statystycznymi i progiem krytycznym pc,
- Zaleznosci czasu trwania pozaru od p (critical slowing down),
- Zaleznosci ulamka spalonych drzew od p (rozmiar klastra),
- Mapy zrzutow siatek.
"""

import sys
import os
import glob
import csv
import argparse
import numpy as np
import matplotlib.pyplot as plt
from matplotlib.colors import Normalize

THEORETICAL_PC_MAP = {
    'honeycomb': 0.696200,
    3: 0.696200,
    'square': 0.592746,
    4: 0.592746,
    'triangular': 0.500000,
    6: 0.500000,
    'moore': 0.407253,
    8: 0.407253,
}

def get_theoretical_pc(grid_type_val):
    if grid_type_val is None:
        return 0.592746
    try:
        if str(grid_type_val).isdigit():
            z = int(grid_type_val)
            if z in THEORETICAL_PC_MAP:
                return THEORETICAL_PC_MAP[z]
    except Exception:
        pass
    return THEORETICAL_PC_MAP.get(str(grid_type_val).lower(), 0.592746)

THEORETICAL_PC = 0.592746

def get_latest_output_dir():
    """
    Znajduje katalog najnowszego uruchomienia (np. output_2026-10-13_21-15-30).
    """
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
    """
    Inteligentnie wyszukuje plik siatki w najnowszych folderach.
    """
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
                print(f"[INFO] Nie znaleziono '{requested_path}'. Automatycznie uzyto: '{p}'")
            return p

    available = []
    for out_d in all_output_dirs:
        available.extend(glob.glob(os.path.join(out_d, "**", "grid_*.txt"), recursive=True))

    print(f"\n[BLAD] Nie znaleziono pliku siatki: '{requested_path}'")
    if available:
        print("Dostepne pliki siatek w projekcie:")
        for av in available[:10]:
            print(f"  - {av}")
        if len(available) > 10:
            print(f"  ... i {len(available) - 10} wiecej.")
        print("\nPodpowiedz: Uzyj jednej z powyzszych sciezek lub uruchom:")
        print("  python3 visualize.py --all")
    else:
        print("W zadnym katalogu wyjsciowym nie znaleziono jeszcze plikow siatek.")
        print("Podpowiedz: Uruchom najpierw symulacje (np. 'make run' lub './percolation_sim').")

    return None

def parse_grid_file(filepath):
    metadata = {}
    grid_lines = []
    
    try:
        with open(filepath, 'r') as f:
            for line in f:
                line_str = line.strip()
                if not line_str:
                    continue
                if line_str.startswith('#'):
                    parts = line_str[1:].split(':', 1)
                    if len(parts) == 2:
                        k, v = parts[0].strip(), parts[1].strip()
                        metadata[k] = v
                else:
                    grid_lines.append([int(x) for x in line_str.split()])
    except Exception as e:
        print(f"[BLAD] Nie mozna odczytac pliku siatki '{filepath}': {e}")
        return None, None
                
    if not grid_lines:
        print(f"[BLAD] Plik siatki '{filepath}' jest pusty!")
        return None, None

    grid = np.array(grid_lines, dtype=int)
    return metadata, grid

def plot_grid(grid_path, output_img=None):
    resolved_path = find_grid_file(grid_path)
    if not resolved_path:
        return False

    metadata, grid = parse_grid_file(resolved_path)
    if grid is None:
        return False

    h, w = grid.shape
    round_id = metadata.get('Round_ID', '?')
    success = metadata.get('Success', '0') == '1'
    spread_time = metadata.get('Spread_Time', '?')
    percolation_time = metadata.get('Percolation_Time', '-')
    burned = metadata.get('Burned_Trees', '?')
    p = metadata.get('Probability_p', '?')
    
    rgb = np.zeros((h, w, 3), dtype=float)
    empty_mask = (grid == 0)
    rgb[empty_mask] = [0.15, 0.15, 0.15]
    
    healthy_mask = (grid == -1)
    rgb[healthy_mask] = [0.13, 0.55, 0.13]
    
    fire_mask = (grid >= 1)
    if np.any(fire_mask):
        fire_turns = grid[fire_mask]
        min_turn, max_turn = fire_turns.min(), fire_turns.max()
        norm = Normalize(vmin=1, vmax=max(2, max_turn))
        cmap = plt.get_cmap('plasma')
        
        for r in range(h):
            for c in range(w):
                val = grid[r, c]
                if val >= 1:
                    rgb[r, c] = cmap(norm(val))[:3]
                    
    fig, ax = plt.subplots(figsize=(8, 8))
    ax.imshow(rgb, interpolation='nearest', origin='upper')
    
    grid_type = metadata.get('Grid_Type', 'square')
    neighbors = metadata.get('Neighbors', '4')

    status_str = "SUKCES (Perkolacja)" if success else "PORAZKA (Brak polaczenia)"
    status_color = "darkgreen" if success else "crimson"
    
    perc_info = f" | Tura dotarcia: {percolation_time}" if success and percolation_time != '-' else ""
    ax.set_title(
        f"Siatka {w}x{h} ({grid_type}, z={neighbors}) | Runda {round_id} (p = {p}) | {status_str}\n"
        f"Czas pozaru: {spread_time} tur{perc_info} | Spalone drzewa: {burned} / {h*w}",
        fontsize=12, fontweight='bold', color=status_color
    )
    ax.set_xlabel("Kolumna (x)")
    ax.set_ylabel("Wiersz (y) [Gora -> Dol]")
    
    from matplotlib.patches import Patch
    legend_elements = [
        Patch(facecolor=[0.15, 0.15, 0.15], edgecolor='white', label='Pusta komorka (0)'),
        Patch(facecolor=[0.13, 0.55, 0.13], edgecolor='white', label='Zdrowe drzewo (-1)'),
        Patch(facecolor='darkorange', edgecolor='white', label='Ogien / Spalone (t >= 1)'),
    ]
    ax.legend(handles=legend_elements, loc='upper right', framealpha=0.9)
    
    plt.tight_layout()

    if not output_img:
        base_name = os.path.splitext(os.path.basename(resolved_path))[0]
        parent_dir = os.path.dirname(os.path.dirname(os.path.abspath(resolved_path)))
        plots_dir = os.path.join(parent_dir, "plots")
        output_img = os.path.join(plots_dir, f"{base_name}.png")

    os.makedirs(os.path.dirname(os.path.abspath(output_img)), exist_ok=True)
    plt.savefig(output_img, dpi=200)
    plt.close()
    print(f"[Wizualizacja] Zapisano obraz: {output_img}")
    return True

def load_aggregated_summary(csv_path):
    """
    Wczytuje plik percolation_summary.csv jako liste slownikow.
    """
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
                    'avg_burned_trees': float(r['Avg_Burned_Trees']),
                    'avg_burned_fraction': float(r['Avg_Burned_Fraction']),
                })
    except Exception as e:
        print(f"[BLAD] Blad podczas parsowania {csv_path}: {e}")
    return rows

def plot_parameter_sweep(rows, output_dir):
    """
    Generuje komplet wykresow dla serii pomiarowej (parameter sweep):
    1. Krzywa perkolacji P(p)
    2. Czas trwania pozaru vs p
    3. Ulamek spalonych drzew vs p
    4. Zbiorczy dashboard (3 panele)
    """
    os.makedirs(output_dir, exist_ok=True)

    first_row = rows[0] if rows else {}
    grid_type_name = first_row.get('grid_type', 'square')
    neighbors_cnt = first_row.get('neighbors', 4)
    theor_pc = get_theoretical_pc(grid_type_name)

    # Grupowanie wg wymiarow (Width, Height)
    groups = {}
    for r in rows:
        key = (r['width'], r['height'])
        if key not in groups:
            groups[key] = []
        groups[key].append(r)

    # Sortowanie kazdej grupy wg p
    for k in groups:
        groups[k].sort(key=lambda x: x['p'])

    # -------------------------------------------------------------
    # Wykres 1: Krzywa prawdopodobienstwa perkolacji P(p)
    # -------------------------------------------------------------
    plt.figure(figsize=(9, 6))
    for (w, h), pt_list in groups.items():
        p_vals = [pt['p'] for pt in pt_list]
        prob_vals = [pt['prob'] for pt in pt_list]
        err_vals = [pt['std_error'] for pt in pt_list]
        label = f"Siatka {w}x{h}" if len(groups) > 1 else f"Siatka {w}x{h} (N={pt_list[0]['rounds']})"
        plt.errorbar(p_vals, prob_vals, yerr=err_vals, fmt='-o', capsize=4, 
                     linewidth=2, markersize=5, label=label)

    plt.axvline(x=theor_pc, color='red', linestyle='--', linewidth=1.5, 
                label=f'Próg krytyczny $p_c \\approx {theor_pc:.4f}$')
    plt.axhline(y=0.5, color='gray', linestyle=':', alpha=0.6)
    
    plt.title(f"Krzywa Perkolacji Węzłów: $P(p)$ ({grid_type_name}, z={neighbors_cnt} sąsiadów)", 
              fontsize=13, fontweight='bold')
    plt.xlabel("Prawdopodobieństwo zajęcia komórki ($p$)", fontsize=11)
    plt.ylabel("Prawdopodobieństwo perkolacji $P(p)$", fontsize=11)
    plt.ylim(-0.05, 1.05)
    plt.grid(True, linestyle='--', alpha=0.6)
    plt.legend(loc='lower right', framealpha=0.9, fontsize=10)
    plt.tight_layout()

    out1 = os.path.join(output_dir, "percolation_curve_P_vs_p.png")
    plt.savefig(out1, dpi=200)
    plt.close()
    print(f"[Wykres] Zapisano krzywa perkolacji: {out1}")

    # -------------------------------------------------------------
    # Wykres 2: Sredni czas trwania pozaru vs p (Critical Slowing Down)
    # -------------------------------------------------------------
    plt.figure(figsize=(9, 6))
    for (w, h), pt_list in groups.items():
        p_vals = [pt['p'] for pt in pt_list]
        time_vals = [pt['avg_spread_time'] for pt in pt_list]
        plt.plot(p_vals, time_vals, '-s', linewidth=2, markersize=5, label=f"Siatka {w}x{h}")

    plt.axvline(x=theor_pc, color='red', linestyle='--', linewidth=1.5, 
                label=f'Próg krytyczny $p_c \\approx {theor_pc:.4f}$')
    plt.title(f"Średni Czas Trwania Pożaru ({grid_type_name}, z={neighbors_cnt}) w funkcji $p$", 
              fontsize=13, fontweight='bold')
    plt.xlabel("Prawdopodobieństwo zajęcia komórki ($p$)", fontsize=11)
    plt.ylabel("Średni czas pożaru (liczba tur)", fontsize=11)
    plt.grid(True, linestyle='--', alpha=0.6)
    plt.legend(loc='upper right', framealpha=0.9, fontsize=10)
    plt.tight_layout()

    out2 = os.path.join(output_dir, "spread_time_vs_p.png")
    plt.savefig(out2, dpi=200)
    plt.close()
    print(f"[Wykres] Zapisano wykres czasu pozaru: {out2}")

    # -------------------------------------------------------------
    # Wykres 3: Sredni ulamek spalonych drzew vs p (Rozmiar Klastra)
    # -------------------------------------------------------------
    plt.figure(figsize=(9, 6))
    for (w, h), pt_list in groups.items():
        p_vals = [pt['p'] for pt in pt_list]
        frac_vals = [pt['avg_burned_fraction'] * 100.0 for pt in pt_list]
        plt.plot(p_vals, frac_vals, '-^', linewidth=2, markersize=5, label=f"Siatka {w}x{h}")

    plt.axvline(x=theor_pc, color='red', linestyle='--', linewidth=1.5, 
                label=f'Próg krytyczny $p_c \\approx {theor_pc:.4f}$')
    plt.title(f"Średni Ułamek Spalonych Drzew ({grid_type_name}, z={neighbors_cnt}) w funkcji $p$", 
              fontsize=13, fontweight='bold')
    plt.xlabel("Prawdopodobieństwo zajęcia komórki ($p$)", fontsize=11)
    plt.ylabel("Spalone drzewa [% całej siatki]", fontsize=11)
    plt.ylim(-2, 102)
    plt.grid(True, linestyle='--', alpha=0.6)
    plt.legend(loc='upper left', framealpha=0.9, fontsize=10)
    plt.tight_layout()

    out3 = os.path.join(output_dir, "burned_fraction_vs_p.png")
    plt.savefig(out3, dpi=200)
    plt.close()
    print(f"[Wykres] Zapisano wykres ulamka spalonych drzew: {out3}")

    # -------------------------------------------------------------
    # Wykres 4: Zbiorczy Dashboard (3 panele na 1 obrazie)
    # -------------------------------------------------------------
    fig, axes = plt.subplots(1, 3, figsize=(18, 5))

    # Panel A: P(p)
    ax = axes[0]
    for (w, h), pt_list in groups.items():
        p_vals = [pt['p'] for pt in pt_list]
        prob_vals = [pt['prob'] for pt in pt_list]
        err_vals = [pt['std_error'] for pt in pt_list]
        ax.errorbar(p_vals, prob_vals, yerr=err_vals, fmt='-o', capsize=3, label=f"{w}x{h}")
    ax.axvline(x=theor_pc, color='red', linestyle='--', label=f'$p_c \\approx {theor_pc:.4f}$')
    ax.set_title(f"P(p) [{grid_type_name}, z={neighbors_cnt}]", fontweight='bold')
    ax.set_xlabel("p")
    ax.set_ylabel("P(p)")
    ax.set_ylim(-0.05, 1.05)
    ax.grid(True, linestyle='--', alpha=0.5)
    ax.legend()

    # Panel B: Spread time
    ax = axes[1]
    for (w, h), pt_list in groups.items():
        p_vals = [pt['p'] for pt in pt_list]
        time_vals = [pt['avg_spread_time'] for pt in pt_list]
        ax.plot(p_vals, time_vals, '-s', label=f"{w}x{h}")
    ax.axvline(x=theor_pc, color='red', linestyle='--', label=f'$p_c \\approx {theor_pc:.4f}$')
    ax.set_title("Średni czas pożaru (tury)", fontweight='bold')
    ax.set_xlabel("p")
    ax.set_ylabel("Czas (tury)")
    ax.grid(True, linestyle='--', alpha=0.5)
    ax.legend()

    # Panel C: Burned fraction
    ax = axes[2]
    for (w, h), pt_list in groups.items():
        p_vals = [pt['p'] for pt in pt_list]
        frac_vals = [pt['avg_burned_fraction'] * 100.0 for pt in pt_list]
        ax.plot(p_vals, frac_vals, '-^', label=f"{w}x{h}")
    ax.axvline(x=theor_pc, color='red', linestyle='--', label=f'$p_c \\approx {theor_pc:.4f}$')
    ax.set_title("Spalone drzewa [%]", fontweight='bold')
    ax.set_xlabel("p")
    ax.set_ylabel("[%]")
    ax.set_ylim(-2, 102)
    ax.grid(True, linestyle='--', alpha=0.5)
    ax.legend()

    plt.suptitle("Podsumowanie Przemiatania Parametrów (The Burning Method)", 
                 fontsize=14, fontweight='bold', y=1.02)
    plt.tight_layout()

    out_dash = os.path.join(output_dir, "sweep_dashboard.png")
    plt.savefig(out_dash, dpi=200)
    plt.close()
    print(f"[Wykres] Zapisano zbiorczy dashboard: {out_dash}")

def plot_single_point_summary(csv_path, output_dir):
    """
    Generuje histogramy dla pojedynczego punktu pomiarowego z pliku summary.csv.
    """
    try:
        data = np.genfromtxt(csv_path, delimiter=',', skip_header=1)
    except Exception as e:
        print(f"[BLAD] Nie mozna odczytac pliku CSV '{csv_path}': {e}")
        return

    if data.size == 0:
        return
    if data.ndim == 1:
        data = np.expand_dims(data, axis=0)

    # Format: Width,Height,Probability_p,Round_ID,Success,Spread_Time,Burned_Trees
    if data.shape[1] >= 7:
        successes = data[:, 4].astype(int)
        spread_times = data[:, 5]
        burned_trees = data[:, 6]
        p_val = data[0, 2]
    else:
        successes = data[:, 1].astype(int)
        spread_times = data[:, 2]
        burned_trees = data[:, 3]
        p_val = 0.5927

    n_total = len(successes)
    n_succ = np.sum(successes == 1)
    p_est = n_succ / n_total

    fig, axes = plt.subplots(1, 2, figsize=(14, 5))
    ax1 = axes[0]
    succ_times = spread_times[successes == 1]
    fail_times = spread_times[successes == 0]

    if len(succ_times) > 0:
        ax1.hist(succ_times, bins=min(30, max(5, len(succ_times)//2)), alpha=0.7, color='green', label=f'Sukces (N={len(succ_times)})')
    if len(fail_times) > 0:
        ax1.hist(fail_times, bins=min(30, max(5, len(fail_times)//2)), alpha=0.7, color='crimson', label=f'Porazka (N={len(fail_times)})')

    ax1.set_xlabel("Czas trwania pozaru (liczba tur)")
    ax1.set_ylabel("Liczba rund")
    ax1.set_title(f"Rozklad czasu pozaru (p={p_val:.4f})")
    ax1.legend()
    ax1.grid(True, linestyle='--', alpha=0.5)

    ax2 = axes[1]
    succ_burned = burned_trees[successes == 1]
    fail_burned = burned_trees[successes == 0]

    if len(succ_burned) > 0:
        ax2.hist(succ_burned, bins=min(30, max(5, len(succ_burned)//2)), alpha=0.7, color='green', label=f'Sukces (P={p_est:.3f})')
    if len(fail_burned) > 0:
        ax2.hist(fail_burned, bins=min(30, max(5, len(fail_burned)//2)), alpha=0.7, color='crimson', label='Porazka')

    ax2.set_xlabel("Liczba spalonych drzew (rozmiar klastra)")
    ax2.set_ylabel("Liczba rund")
    ax2.set_title(f"Rozklad liczby spalonych drzew | P = {p_est:.4f}")
    ax2.legend()
    ax2.grid(True, linestyle='--', alpha=0.5)

    plt.tight_layout()
    out_file = os.path.join(output_dir, "summary_distribution.png")
    plt.savefig(out_file, dpi=200)
    plt.close()
    print(f"[Analiza] Zapisano histogramy rozkladow: {out_file}")

def visualize_all(target_dir=None):
    if not target_dir:
        target_dir = get_latest_output_dir()

    if not os.path.isdir(target_dir):
        print(f"[BLAD] Wskazany katalog nie istnieje: {target_dir}")
        return False

    print(f"[INFO] Wizualizacja wynikow z katalogu: {target_dir}")
    plots_dir = os.path.join(target_dir, "plots")
    os.makedirs(plots_dir, exist_ok=True)

    # 1. Sprawdzenie, czy istnieje percolation_summary.csv (zakres parametrow)
    agg_csv = os.path.join(target_dir, "percolation_summary.csv")
    agg_rows = load_aggregated_summary(agg_csv)

    if len(agg_rows) > 1:
        print(f"[INFO] Wykryto serie pomiarowa (parameter sweep, {len(agg_rows)} punktow). Generowanie krzywych perkolacji...")
        plot_parameter_sweep(agg_rows, plots_dir)
    elif os.path.exists(os.path.join(target_dir, "summary.csv")):
        print("[INFO] Wykryto pojedynczy punkt pomiarowy. Generowanie rozkladow statystycznych...")
        plot_single_point_summary(os.path.join(target_dir, "summary.csv"), plots_dir)

    # 2. Wizualizacja siatek
    grid_files = glob.glob(os.path.join(target_dir, "**", "grid_*.txt"), recursive=True)
    if grid_files:
        print(f"[INFO] Znaleziono {len(grid_files)} zrzutow siatek. Renderowanie map...")
        for gf in grid_files:
            base = os.path.splitext(os.path.basename(gf))[0]
            out_img = os.path.join(plots_dir, f"{base}.png")
            plot_grid(gf, out_img)

    print(f"[DONE] Wszystkie wykresy i mapy zapisano w: {plots_dir}/")
    return True

def main():
    parser = argparse.ArgumentParser(description="Wizualizacja wynikow symulacji perkolacji wezlow.")
    parser.add_argument("--grid", type=str, help="Sciezka do pliku siatki (lub numer rundy)")
    parser.add_argument("--summary", type=str, help="Sciezka do pliku percolation_summary.csv lub summary.csv")
    parser.add_argument("--out", type=str, help="Sciezka wyjsciowa dla pliku PNG lub folderu")
    parser.add_argument("--dir", type=str, help="Katalog uruchomienia (np. output_2026-10-13_21-15-30)")
    parser.add_argument("--all", action="store_true", help="Automatycznie generuje wszystkie krzywe, wykresy i siatki")
    
    args = parser.parse_args()
    
    if args.grid:
        plot_grid(args.grid, args.out)
    elif args.summary:
        if "percolation_summary" in args.summary:
            rows = load_aggregated_summary(args.summary)
            plot_parameter_sweep(rows, args.out or os.path.join(os.path.dirname(args.summary), "plots"))
        else:
            plot_single_point_summary(args.summary, args.out or os.path.join(os.path.dirname(args.summary), "plots"))
    elif args.all or args.dir:
        visualize_all(args.dir)
    else:
        latest = get_latest_output_dir()
        print("Wizualizator symulacji perkolacji (The Burning Method)")
        print(f"Ostatnio wykryty katalog uruchomienia: {latest}")
        print("\nPrzyklady uzycia:")
        print("  python3 visualize.py --all                      # Generuje wszystkie wykresy (w tym krzywe P(p))")
        print("  python3 visualize.py --grid 1                   # Rysuje siatke z rundy 1")
        print("  python3 visualize.py --dir output_... --all     # Wizualizuje wybrany eksperyment")

if __name__ == "__main__":
    main()
