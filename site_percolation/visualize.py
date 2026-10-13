#!/usr/bin/env python3
"""
Skrypt do wizualizacji i analizy wynikow symulacji perkolacji wezlow (The Burning Method).
Wymagania: python3, matplotlib, numpy
"""

import sys
import os
import glob
import argparse
import numpy as np
import matplotlib.pyplot as plt
from matplotlib.colors import Normalize

def get_latest_output_dir():
    """
    Znajduje katalog najnowszego uruchomienia (np. output_2026-10-13_21-15-30).
    Sprawdza plik latest_run.txt, symlink output_latest oraz katalogi pasujace do output*.
    """
    # 1. Sprawdz plik latest_run.txt
    if os.path.exists("latest_run.txt"):
        try:
            with open("latest_run.txt", "r") as f:
                d = f.read().strip()
                if d and os.path.isdir(d):
                    return d
        except Exception:
            pass

    # 2. Sprawdz symlink/katalog output_latest
    if os.path.isdir("output_latest"):
        return "output_latest"

    # 3. Szukaj katalogow output* posortowanych wg czasu modyfikacji (najnowsze pierwsze)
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
    Inteligentnie wyszukuje plik siatki, jesli podana sciezka bezposrednio nie istnieje.
    Szuka w najnowszym katalogu output_*, w podkatalogach grids, grids_quick itp.
    """
    if requested_path and os.path.isfile(requested_path):
        return requested_path

    filename = os.path.basename(requested_path) if requested_path else ""
    # Jesli uzytkownik podal np. tylko numer rundy "1"
    if requested_path and requested_path.isdigit():
        filename = f"grid_round_{requested_path}.txt"
    elif filename and not filename.endswith(".txt"):
        filename += ".txt"

    latest_dir = get_latest_output_dir()

    # Mozliwe lokalizacje wzgledem najnowszego katalogu
    search_paths = []
    if latest_dir and os.path.isdir(latest_dir):
        search_paths.extend([
            os.path.join(latest_dir, "grids", filename),
            os.path.join(latest_dir, "grids_quick", filename),
            os.path.join(latest_dir, filename)
        ])

    # Wyszukanie we wszystkich katalogach wyjsciowych output*
    all_output_dirs = sorted(
        [d for d in glob.glob("output*") if os.path.isdir(d)],
        key=lambda d: os.path.getmtime(d),
        reverse=True
    )
    for out_d in all_output_dirs:
        search_paths.extend([
            os.path.join(out_d, "grids", filename),
            os.path.join(out_d, "grids_quick", filename),
            os.path.join(out_d, filename)
        ])

    # Sprawdzenie w search_paths
    for p in search_paths:
        if os.path.isfile(p):
            if requested_path != p:
                print(f"[INFO] Nie znaleziono '{requested_path}'. Automatycznie uzyto: '{p}'")
            return p

    # Jesli pliku nie znaleziono, zbierz dostepne pliki siatek
    available = []
    for out_d in all_output_dirs:
        available.extend(glob.glob(os.path.join(out_d, "**", "grid_round_*.txt"), recursive=True))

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
        print("W zadnym katalogu wyjsciowym nie znaleziono jeszcze plikow grid_round_*.txt.")
        print("Podpowiedz: Uruchom najpierw symulacje (np. 'make run' lub './percolation_sim').")

    return None

def find_summary_file(requested_path=None):
    """
    Wyszukuje plik podsumowania summary.csv.
    """
    if requested_path and os.path.isfile(requested_path):
        return requested_path

    latest_dir = get_latest_output_dir()
    search_paths = []
    if latest_dir and os.path.isdir(latest_dir):
        search_paths.extend([
            os.path.join(latest_dir, "summary.csv"),
            os.path.join(latest_dir, "summary_quick.csv")
        ])

    all_output_dirs = sorted(
        [d for d in glob.glob("output*") if os.path.isdir(d)],
        key=lambda d: os.path.getmtime(d),
        reverse=True
    )
    for out_d in all_output_dirs:
        search_paths.extend([
            os.path.join(out_d, "summary.csv"),
            os.path.join(out_d, "summary_quick.csv")
        ])

    for p in search_paths:
        if os.path.isfile(p):
            if requested_path and requested_path != p:
                print(f"[INFO] Nie znaleziono '{requested_path}'. Automatycznie uzyto: '{p}'")
            return p

    print(f"\n[BLAD] Nie znaleziono pliku podsumowania CSV: '{requested_path or 'summary.csv'}'")
    print("Wskazowka: Uruchom najpierw symulacje (np. 'make run' lub './percolation_sim').")
    return None

def parse_grid_file(filepath):
    """
    Wczytuje metadane oraz zawartosc pliku grid_round_X.txt.
    """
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
    """
    Rysuje siatke z rozprzestrzenianiem sie ognia:
    - 0: puste (ciemnoszary)
    - -1: zdrowe drzewo niespalone (zielony)
    - >= 1: fala ognia w turach (skala gradientowa: plasma)
    """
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
    
    # Tworzenie obrazu RGB
    rgb = np.zeros((h, w, 3), dtype=float)
    
    # Maska pustych komorek (0) -> ciemny grafit
    empty_mask = (grid == 0)
    rgb[empty_mask] = [0.15, 0.15, 0.15]
    
    # Maska zdrowych drzew (-1) -> lesna zielen
    healthy_mask = (grid == -1)
    rgb[healthy_mask] = [0.13, 0.55, 0.13]
    
    # Maska ognia (>= 1)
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
    im = ax.imshow(rgb, interpolation='nearest', origin='upper')
    
    status_str = "SUKCES (Perkolacja)" if success else "PORAZKA (Brak polaczenia)"
    status_color = "darkgreen" if success else "crimson"
    
    perc_info = f" | Tura dotarcia: {percolation_time}" if success and percolation_time != '-' else ""
    ax.set_title(
        f"Runda {round_id} (p = {p}) | {status_str}\n"
        f"Czas pozaru: {spread_time} tur{perc_info} | Spalone drzewa: {burned} / {h*w}",
        fontsize=12, fontweight='bold', color=status_color
    )
    ax.set_xlabel("Kolumna (x)")
    ax.set_ylabel("Wiersz (y) [Gora -> Dol]")
    
    # Legenda kolorow
    from matplotlib.patches import Patch
    legend_elements = [
        Patch(facecolor=[0.15, 0.15, 0.15], edgecolor='white', label='Pusta komorka (0)'),
        Patch(facecolor=[0.13, 0.55, 0.13], edgecolor='white', label='Zdrowe drzewo (-1)'),
        Patch(facecolor='darkorange', edgecolor='white', label='Ogien / Spalone (t >= 1)'),
    ]
    ax.legend(handles=legend_elements, loc='upper right', framealpha=0.9)
    
    plt.tight_layout()

    # Ustalenie domyslnej sciezki zapisu jesli nie podano --out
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

def plot_summary(csv_path=None, output_dir=None):
    """
    Rysuje histogramy i wykresy statystyczne z pliku CSV.
    """
    resolved_csv = find_summary_file(csv_path)
    if not resolved_csv:
        return False

    try:
        data = np.genfromtxt(resolved_csv, delimiter=',', skip_header=1)
    except Exception as e:
        print(f"[BLAD] Nie mozna odczytac pliku CSV '{resolved_csv}': {e}")
        return False

    if data.size == 0:
        print(f"[BLAD] Plik CSV '{resolved_csv}' jest pusty.")
        return False

    if data.ndim == 1:
        data = np.expand_dims(data, axis=0)
        
    round_ids = data[:, 0]
    successes = data[:, 1].astype(int)
    spread_times = data[:, 2]
    burned_trees = data[:, 3]
    
    n_total = len(successes)
    n_succ = np.sum(successes == 1)
    p_est = n_succ / n_total
    
    fig, axes = plt.subplots(1, 2, figsize=(14, 5))
    
    # Wykres 1: Rozklad czasu rozprzestrzeniania
    ax1 = axes[0]
    succ_times = spread_times[successes == 1]
    fail_times = spread_times[successes == 0]
    
    if len(succ_times) > 0:
        ax1.hist(succ_times, bins=min(30, max(5, len(succ_times)//2)), alpha=0.7, color='green', label=f'Sukces (N={len(succ_times)})')
    if len(fail_times) > 0:
        ax1.hist(fail_times, bins=min(30, max(5, len(fail_times)//2)), alpha=0.7, color='crimson', label=f'Porazka (N={len(fail_times)})')
        
    ax1.set_xlabel("Czas trwania pozaru (liczba tur)")
    ax1.set_ylabel("Liczba rund")
    ax1.set_title("Rozklad czasu trwania pozaru (Spread Time)")
    ax1.legend()
    ax1.grid(True, linestyle='--', alpha=0.5)
    
    # Wykres 2: Rozklad liczby spalonych drzew
    ax2 = axes[1]
    succ_burned = burned_trees[successes == 1]
    fail_burned = burned_trees[successes == 0]
    
    if len(succ_burned) > 0:
        ax2.hist(succ_burned, bins=min(30, max(5, len(succ_burned)//2)), alpha=0.7, color='green', label=f'Sukces (P={p_est:.3f})')
    if len(fail_burned) > 0:
        ax2.hist(fail_burned, bins=min(30, max(5, len(fail_burned)//2)), alpha=0.7, color='crimson', label='Porazka')
        
    ax2.set_xlabel("Liczba spalonych drzew (rozmiar klastra)")
    ax2.set_ylabel("Liczba rund")
    ax2.set_title(f"Rozklad liczby spalonych drzew | P_perkolacji = {p_est:.4f}")
    ax2.legend()
    ax2.grid(True, linestyle='--', alpha=0.5)
    
    plt.tight_layout()

    # Ustalenie katalogu zapisu wykresu
    if not output_dir:
        parent_dir = os.path.dirname(os.path.abspath(resolved_csv))
        output_dir = os.path.join(parent_dir, "plots")

    os.makedirs(output_dir, exist_ok=True)
    out_file = os.path.join(output_dir, "summary_analysis.png")
    plt.savefig(out_file, dpi=200)
    plt.close()
    print(f"[Analiza] Zapisano wykres podsumowujacy: {out_file}")
    return True

def visualize_all(target_dir=None):
    """
    Wizualizuje plik summary.csv oraz wszystkie dostepne zrzuty siatek w danym katalogu uruchomienia.
    """
    if not target_dir:
        target_dir = get_latest_output_dir()

    if not os.path.isdir(target_dir):
        print(f"[BLAD] Wskazany katalog nie istnieje: {target_dir}")
        return False

    print(f"[INFO] Wizualizacja danych z katalogu: {target_dir}")
    plots_dir = os.path.join(target_dir, "plots")
    os.makedirs(plots_dir, exist_ok=True)

    # 1. Podsumowanie CSV
    csv_candidates = glob.glob(os.path.join(target_dir, "*.csv"))
    if csv_candidates:
        plot_summary(csv_candidates[0], plots_dir)
    else:
        print(f"[Ostrzezenie] Brak plikow CSV w {target_dir}")

    # 2. Siatki
    grid_files = glob.glob(os.path.join(target_dir, "**", "grid_round_*.txt"), recursive=True)
    if grid_files:
        print(f"[INFO] Znaleziono {len(grid_files)} siatek do wizualizacji.")
        for gf in grid_files:
            base = os.path.splitext(os.path.basename(gf))[0]
            out_img = os.path.join(plots_dir, f"{base}.png")
            plot_grid(gf, out_img)
    else:
        print(f"[INFO] Brak zrzutow siatek w {target_dir}.")

    print(f"[DONE] Wszystkie wykresy zapisano w: {plots_dir}/")
    return True

def main():
    parser = argparse.ArgumentParser(description="Wizualizacja wynikow symulacji perkolacji wezlow.")
    parser.add_argument("--grid", type=str, help="Sciezka do pliku grid_round_X.txt (lub numer rundy X)")
    parser.add_argument("--summary", type=str, help="Sciezka do pliku summary.csv")
    parser.add_argument("--out", type=str, help="Sciezka do pliku wyjsciowego PNG lub katalogu")
    parser.add_argument("--dir", type=str, help="Katalog uruchomienia (np. output_2026-10-13_21-15-30)")
    parser.add_argument("--all", action="store_true", help="Automatycznie wizualizuje wszystkie dane w katalogu najnowszego uruchomienia")
    
    args = parser.parse_args()
    
    if args.grid:
        success = plot_grid(args.grid, args.out)
        if not success:
            sys.exit(1)
    elif args.summary:
        success = plot_summary(args.summary, args.out)
        if not success:
            sys.exit(1)
    elif args.all or args.dir:
        success = visualize_all(args.dir)
        if not success:
            sys.exit(1)
    else:
        latest = get_latest_output_dir()
        print("Wizualizator symulacji perkolacji (The Burning Method)")
        print(f"Ostatnio wykryty katalog uruchomienia: {latest}")
        print("\nPrzyklady uzycia:")
        print("  python3 visualize.py --all                      # Generuje wszystkie wykresy dla ostatniego uruchomienia")
        print("  python3 visualize.py --grid 1                   # Rysuje siatke z rundy 1 (zapisuje w plots/)")
        print("  python3 visualize.py --grid path/to/grid.txt    # Rysuje konkretna siatke")
        print("  python3 visualize.py --summary                  # Generuje wykresy statystyczne z CSV")
        print("  python3 visualize.py --dir output_... --all     # Wizualizuje wybrany folder z danymi")

if __name__ == "__main__":
    main()
