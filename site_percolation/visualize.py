#!/usr/bin/env python3
"""
Skrypt do wizualizacji i analizy wynikow symulacji perkolacji wezlow (The Burning Method).
Wymagania: python3, matplotlib, numpy (opcjonalnie pandas)
"""

import sys
import os
import glob
import argparse
import numpy as np
import matplotlib.pyplot as plt
from matplotlib.colors import ListedColormap, Normalize
import matplotlib.cm as cm

def parse_grid_file(filepath):
    """
    Wczytuje metadane oraz zawartosc pliku grid_round_X.txt
    """
    metadata = {}
    grid_lines = []
    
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
                
    grid = np.array(grid_lines, dtype=int)
    return metadata, grid

def plot_grid(grid_path, output_img=None):
    """
    Rysuje siatke z rozprzestrzenianiem sie ognia:
    - 0: puste (czarny/ciemnoszary)
    - -1: zdrowe drzewo niespalone (zielony)
    - >= 1: fala ognia w turach (skala gradientowa: zolty -> pomaranczowy -> czerwony -> fiolet)
    """
    metadata, grid = parse_grid_file(grid_path)
    h, w = grid.shape
    
    round_id = metadata.get('Round_ID', '?')
    success = metadata.get('Success', '0') == '1'
    spread_time = metadata.get('Spread_Time', '?')
    burned = metadata.get('Burned_Trees', '?')
    p = metadata.get('Probability_p', '?')
    
    # Tworzenie obrazu RGB
    rgb = np.zeros((h, w, 3), dtype=float)
    
    # Maska pustych komorek (0) -> ciemny grafit / czern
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
        cmap = plt.get_cmap('plasma') # lub 'hot_r', 'YlOrRd'
        
        for r in range(h):
            for c in range(w):
                val = grid[r, c]
                if val >= 1:
                    rgb[r, c] = cmap(norm(val))[:3]
                    
    fig, ax = plt.subplots(figsize=(8, 8))
    im = ax.imshow(rgb, interpolation='nearest', origin='upper')
    
    status_str = "SUKCES (Perkolacja)" if success else "PORAZKA (Brak polaczenia)"
    status_color = "green" if success else "crimson"
    
    ax.set_title(
        f"Runda {round_id} (p = {p}) | {status_str}\n"
        f"Czas trwania: {spread_time} tur | Spalone drzewa: {burned} / {h*w}",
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
    if output_img:
        os.makedirs(os.path.dirname(os.path.abspath(output_img)), exist_ok=True)
        plt.savefig(output_img, dpi=200)
        print(f"[Wizualizacja] Zapisano obraz: {output_img}")
    else:
        plt.show()
    plt.close()

def plot_summary(csv_path, output_dir=None):
    """
    Rysuje histogramy i wykresy statystyczne z pliku summary.csv
    """
    if not os.path.exists(csv_path):
        print(f"[Blad] Plik {csv_path} nie istnieje!")
        return
        
    data = np.genfromtxt(csv_path, delimiter=',', skip_header=1)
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
        ax1.hist(succ_times, bins=25, alpha=0.7, color='green', label=f'Sukces (N={len(succ_times)})')
    if len(fail_times) > 0:
        ax1.hist(fail_times, bins=25, alpha=0.7, color='red', label=f'Porazka (N={len(fail_times)})')
        
    ax1.set_xlabel("Czas trwania pożaru (liczba tur)")
    ax1.set_ylabel("Liczba rund")
    ax1.set_title("Rozkład czasu trwania pożaru (Spread Time)")
    ax1.legend()
    ax1.grid(True, linestyle='--', alpha=0.5)
    
    # Wykres 2: Rozklad liczby spalonych drzew
    ax2 = axes[1]
    succ_burned = burned_trees[successes == 1]
    fail_burned = burned_trees[successes == 0]
    
    if len(succ_burned) > 0:
        ax2.hist(succ_burned, bins=25, alpha=0.7, color='green', label=f'Sukces (P={p_est:.3f})')
    if len(fail_burned) > 0:
        ax2.hist(fail_burned, bins=25, alpha=0.7, color='red', label='Porazka')
        
    ax2.set_xlabel("Liczba spalonych drzew (rozmiar klastra)")
    ax2.set_ylabel("Liczba rund")
    ax2.set_title(f"Rozkład liczby spalonych drzew | P_perkolacji = {p_est:.4f}")
    ax2.legend()
    ax2.grid(True, linestyle='--', alpha=0.5)
    
    plt.tight_layout()
    if output_dir:
        os.makedirs(output_dir, exist_ok=True)
        out_file = os.path.join(output_dir, "summary_analysis.png")
        plt.savefig(out_file, dpi=200)
        print(f"[Analiza] Zapisano wykres podsumowujacy: {out_file}")
    else:
        plt.show()
    plt.close()

def main():
    parser = argparse.ArgumentParser(description="Wizualizacja wynikow symulacji perkolacji.")
    parser.add_argument("--grid", type=str, help="Sciezka do pojedynczego pliku grid_round_X.txt")
    parser.add_argument("--summary", type=str, help="Sciezka do pliku summary.csv")
    parser.add_argument("--out", type=str, help="Sciezka do pliku wyjsciowego PNG lub katalogu")
    parser.add_argument("--all", action="store_true", help="Automatycznie wizualizuje wszystkie dostepne zrzuty w output/")
    
    args = parser.parse_args()
    
    if args.grid:
        plot_grid(args.grid, args.out)
    elif args.summary:
        plot_summary(args.summary, args.out or "output/plots")
    elif args.all:
        plots_dir = "output/plots"
        os.makedirs(plots_dir, exist_ok=True)
        # Summary
        if os.path.exists("output/summary.csv"):
            plot_summary("output/summary.csv", plots_dir)
        # Grids
        grid_files = glob.glob("output/grids/grid_round_*.txt")
        for gf in grid_files:
            base = os.path.splitext(os.path.basename(gf))[0]
            out_img = os.path.join(plots_dir, f"{base}.png")
            plot_grid(gf, out_img)
    else:
        parser.print_help()

if __name__ == "__main__":
    main()
