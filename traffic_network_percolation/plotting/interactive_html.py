"""
Generator samodzielnych, interaktywnych plikow HTML5 Canvas (offline, bez zewnetrznych bibliotek)
do prezentacji perkolacji sieci drogowej Wroclawia:
  - tryb "time"    : ewolucja klastrów i waskich gardel w czasie t w punkcie q_c(t)
  - tryb "sweep2d" : wybor dowolnego timestampu t (drugi suwak) oraz interaktywne przejscie po progu q
                     z wyznaczaniem SCC na zywo w JavaScript (algorytm Tarjana)
"""

import json
from pathlib import Path
import numpy as np


HTML_TEMPLATE = r"""<!DOCTYPE html>
<html lang="pl">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>__TITLE__</title>
<style>
  :root {
    --bg: #0f172a;
    --panel: #1e293b;
    --panel-2: #273449;
    --border: #334155;
    --text: #f1f5f9;
    --muted: #94a3b8;
    --accent: #38bdf8;
    --green: #10b981;
    --blue: #3b82f6;
    --amber: #f59e0b;
    --red: #ef4444;
  }
  * { box-sizing: border-box; }
  body {
    margin: 0;
    font-family: system-ui, -apple-system, "Segoe UI", Roboto, sans-serif;
    background: var(--bg);
    color: var(--text);
    height: 100vh;
    display: flex;
    flex-direction: column;
    overflow: hidden;
  }
  header {
    padding: 9px 18px;
    background: var(--panel);
    border-bottom: 1px solid var(--border);
    display: flex;
    align-items: center;
    justify-content: space-between;
    gap: 12px;
  }
  header h1 {
    margin: 0;
    font-size: 16px;
    font-weight: 700;
    letter-spacing: 0.2px;
  }
  header .subtitle {
    font-size: 12px;
    color: var(--muted);
  }
  .badge-crit {
    display: none;
    padding: 4px 10px;
    border-radius: 999px;
    background: rgba(239, 68, 68, 0.2);
    border: 1px solid var(--red);
    color: #fca5a5;
    font-size: 12px;
    font-weight: 700;
    white-space: nowrap;
  }
  .badge-crit.visible { display: inline-block; }

  .main {
    flex: 1;
    display: flex;
    min-height: 0;
  }
  .map-wrap {
    flex: 1;
    position: relative;
    background: #ffffff;
    overflow: hidden;
  }
  canvas#mapCanvas {
    width: 100%;
    height: 100%;
    display: block;
    cursor: grab;
  }
  canvas#mapCanvas:active { cursor: grabbing; }

  .map-overlay-btns {
    position: absolute;
    top: 12px;
    right: 12px;
    display: flex;
    gap: 6px;
  }
  .map-btn {
    background: rgba(15, 23, 42, 0.86);
    color: #f8fafc;
    border: 1px solid #475569;
    border-radius: 6px;
    padding: 6px 10px;
    font-size: 12px;
    cursor: pointer;
  }
  .map-btn:hover { background: rgba(30, 41, 59, 0.95); }

  #tooltip {
    position: absolute;
    pointer-events: none;
    display: none;
    background: rgba(15, 23, 42, 0.94);
    color: #f8fafc;
    padding: 8px 11px;
    border-radius: 8px;
    border: 1px solid #475569;
    font-size: 12px;
    line-height: 1.45;
    max-width: 280px;
    box-shadow: 0 8px 24px rgba(0, 0, 0, 0.28);
    z-index: 20;
  }

  aside.sidebar {
    width: 365px;
    background: var(--panel);
    border-left: 1px solid var(--border);
    padding: 12px 14px;
    display: flex;
    flex-direction: column;
    gap: 10px;
    overflow-y: auto;
  }
  .card {
    background: var(--panel-2);
    border: 1px solid var(--border);
    border-radius: 10px;
    padding: 10px 12px;
  }
  .card h2 {
    margin: 0 0 8px 0;
    font-size: 11.5px;
    text-transform: uppercase;
    letter-spacing: 0.6px;
    color: var(--muted);
  }
  .stats-grid {
    display: grid;
    grid-template-columns: repeat(2, 1fr);
    gap: 8px;
  }
  .stat-box {
    background: rgba(15, 23, 42, 0.55);
    border-radius: 8px;
    padding: 7px 10px;
  }
  .stat-label { font-size: 11px; color: var(--muted); }
  .stat-val { font-size: 16.5px; font-weight: 700; margin-top: 2px; }
  .stat-val.green { color: #34d399; }
  .stat-val.blue { color: #60a5fa; }
  .stat-val.red { color: #f87171; }
  .stat-val.accent { color: var(--accent); }

  canvas#chartCanvas {
    width: 100%;
    height: 155px;
    display: block;
    background: rgba(15, 23, 42, 0.55);
    border-radius: 8px;
    cursor: pointer;
  }

  .legend-list {
    display: flex;
    flex-direction: column;
    gap: 5px;
    font-size: 12px;
  }
  .legend-item {
    display: flex;
    align-items: center;
    gap: 8px;
  }
  .swatch {
    width: 18px;
    height: 4px;
    border-radius: 2px;
    flex-shrink: 0;
  }

  .bn-list {
    max-height: 135px;
    overflow-y: auto;
    display: flex;
    flex-direction: column;
    gap: 5px;
    font-size: 12px;
  }
  .bn-item {
    padding: 5px 8px;
    background: rgba(239, 68, 68, 0.14);
    border: 1px solid rgba(239, 68, 68, 0.35);
    border-radius: 6px;
    cursor: pointer;
  }
  .bn-item:hover { background: rgba(239, 68, 68, 0.28); }
  .bn-empty { color: var(--muted); font-size: 12px; font-style: italic; }

  footer.controls {
    background: var(--panel);
    border-top: 1px solid var(--border);
    padding: 9px 16px;
    display: flex;
    flex-direction: column;
    gap: 8px;
  }
  .ctrl-row {
    display: flex;
    flex-wrap: wrap;
    align-items: center;
    gap: 9px;
  }
  .time-row {
    padding-bottom: 7px;
    border-bottom: 1px solid var(--border);
  }
  .row-badge {
    font-size: 11.5px;
    font-weight: 700;
    color: var(--accent);
    background: rgba(56, 189, 248, 0.12);
    border: 1px solid rgba(56, 189, 248, 0.35);
    padding: 4px 8px;
    border-radius: 6px;
    min-width: 78px;
    text-align: center;
  }
  .btn {
    background: var(--panel-2);
    color: var(--text);
    border: 1px solid var(--border);
    border-radius: 7px;
    padding: 5px 11px;
    font-size: 12.5px;
    font-weight: 600;
    cursor: pointer;
  }
  .btn:hover { border-color: var(--accent); }
  .btn.primary {
    background: #0284c7;
    border-color: #0ea5e9;
    min-width: 96px;
  }
  .btn.primary:hover { background: #0369a1; }
  .btn.crit-jump {
    background: rgba(239, 68, 68, 0.18);
    border-color: rgba(239, 68, 68, 0.55);
    color: #fecaca;
  }
  .btn.crit-jump:hover { background: rgba(239, 68, 68, 0.32); }

  .slider-wrap {
    flex: 1;
    min-width: 200px;
    display: flex;
    align-items: center;
    gap: 10px;
  }
  input[type="range"] {
    flex: 1;
    accent-color: var(--accent);
    cursor: pointer;
  }
  .frame-readout {
    font-variant-numeric: tabular-nums;
    font-size: 12.5px;
    font-weight: 600;
    min-width: 122px;
    text-align: right;
  }
  select, label.chk {
    background: var(--panel-2);
    color: var(--text);
    border: 1px solid var(--border);
    border-radius: 7px;
    padding: 5px 9px;
    font-size: 12px;
    cursor: pointer;
    display: flex;
    align-items: center;
    gap: 6px;
  }
</style>
</head>
<body>

<header>
  <div>
    <h1>__TITLE__</h1>
    <div class="subtitle">__SUBTITLE__ • Skróty: <b>Spacja</b> = Play/Pauza, <b>← / →</b> = krok, <b>Scroll</b> = zoom, <b>Przeciąganie</b> = przesuwanie</div>
  </div>
  <div id="critBadge" class="badge-crit">★ PUNKT KRYTYCZNY q_c</div>
</header>

<div class="main">
  <div class="map-wrap">
    <canvas id="mapCanvas"></canvas>
    <div class="map-overlay-btns">
      <button class="map-btn" id="btnZoomIn" title="Przybliż">+</button>
      <button class="map-btn" id="btnZoomOut" title="Oddal">−</button>
      <button class="map-btn" id="btnResetView">Reset widoku</button>
    </div>
    <div id="tooltip"></div>
  </div>

  <aside class="sidebar">
    <div class="card">
      <h2>Stan bieżącej klatki</h2>
      <div class="stats-grid">
        <div class="stat-box">
          <div class="stat-label" id="lblPrimary">Parametr</div>
          <div class="stat-val accent" id="valPrimary">-</div>
        </div>
        <div class="stat-box">
          <div class="stat-label" id="lblSecondary">Próg q_c</div>
          <div class="stat-val" id="valSecondary">-</div>
        </div>
        <div class="stat-box">
          <div class="stat-label">GCC (1. klaster)</div>
          <div class="stat-val green" id="valGcc">-</div>
        </div>
        <div class="stat-box">
          <div class="stat-label">SGCC (2. klaster)</div>
          <div class="stat-val blue" id="valSgcc">-</div>
        </div>
      </div>
    </div>

    <div class="card">
      <h2 id="chartTitle">Przebieg</h2>
      <canvas id="chartCanvas" width="320" height="155"></canvas>
    </div>

    <div class="card">
      <h2>Wąskie gardła przy q_c (<span id="bnCount">0</span>)</h2>
      <div id="bnList" class="bn-list"></div>
    </div>

    <div class="card">
      <h2>Legenda</h2>
      <div class="legend-list">
        <div class="legend-item"><span class="swatch" style="background:#059669;height:5px;"></span>GCC — największy spójny klaster</div>
        <div class="legend-item"><span class="swatch" style="background:#2563eb;height:5px;"></span>SGCC — 2. największy klaster</div>
        <div class="legend-item"><span class="swatch" style="background:#f59e0b;height:4px;"></span>3. największy klaster</div>
        <div class="legend-item"><span class="swatch" style="background:#94a3b8;"></span>Pozostałe drogi przejezdne (r_ij ≥ q)</div>
        <div class="legend-item"><span class="swatch" style="background:#cbd5e1;"></span>Drogi wyłączone / zakorkowane (r_ij &lt; q)</div>
        <div class="legend-item"><span class="swatch" style="background:#dc2626;height:6px;"></span>Krytyczne wąskie gardła (kliknij z listy, aby zbliżyć)</div>
      </div>
    </div>
  </aside>
</div>

<footer class="controls">
  <div id="timeBar" class="ctrl-row time-row" style="display:none;">
    <span class="row-badge">Czas t</span>
    <button id="btnTimePrev" class="btn" title="Poprzednia minuta">⏮ -1 min</button>
    <button id="btnTimeNext" class="btn" title="Następna minuta">+1 min ⏭</button>
    <div class="slider-wrap">
      <input id="timeSlider" type="range" min="0" max="0" value="0">
      <div id="timeReadout" class="frame-readout">-</div>
    </div>
    <button class="btn time-preset" data-min="45">45'</button>
    <button class="btn time-preset" data-min="95">95'</button>
    <button class="btn time-preset" data-min="220">220'</button>
  </div>

  <div class="ctrl-row">
    <span id="qBadge" class="row-badge" style="display:none;">Próg q</span>
    <button id="btnPlay" class="btn primary">▶ Odtwórz</button>
    <button id="btnPrev" class="btn" title="Poprzednia klatka (←)">⏮ Krok</button>
    <button id="btnNext" class="btn" title="Następna klatka (→)">Krok ⏭</button>
    <button id="btnJumpQc" class="btn crit-jump" style="display:none;" title="Ustaw suwak q dokładnie w punkcie krytycznym q_c(t)">Skocz do q_c</button>

    <div class="slider-wrap">
      <input id="frameSlider" type="range" min="0" max="0" value="0">
      <div id="frameReadout" class="frame-readout">-</div>
    </div>

    <select id="speedSelect" title="Szybkość odtwarzania">
      <option value="0.25">0.25x (wolno)</option>
      <option value="0.5">0.5x</option>
      <option value="1" selected>1x (domyślna)</option>
      <option value="2">2x</option>
      <option value="4">4x (szybko)</option>
    </select>

    <label class="chk" title="Automatycznie zwalnia w pobliżu punktu krytycznego lub gdy występują wąskie gardła">
      <input type="checkbox" id="chkAutoSlow" checked>
      Zwolnij na punktach kluczowych
    </label>
  </div>
</footer>

<script>
const DATA = __DATA_JSON__;

function decodeBase64Bytes(b64) {
  const bin = atob(b64);
  const arr = new Uint8Array(bin.length);
  for (let i = 0; i < bin.length; i++) arr[i] = bin.charCodeAt(i);
  return arr;
}

function decodeBase64Uint16(b64) {
  const bytes = decodeBase64Bytes(b64);
  return new Uint16Array(bytes.buffer, bytes.byteOffset, bytes.byteLength >> 1);
}

const edges = DATA.edges;
const mapCanvas = document.getElementById("mapCanvas");
const ctx = mapCanvas.getContext("2d");
const chartCanvas = document.getElementById("chartCanvas");
const cctx = chartCanvas.getContext("2d");
const tooltip = document.getElementById("tooltip");

let currentIdx = 0;
let currentTimeIdx = 0;
let playing = false;
let timerId = null;
let hoverEdgeIdx = -1;

// Struktury dla trybu "time" (prekomputowane klatki)
let timeModeFrames = null;
// Struktury dla trybu "sweep2d" (live Tarjan SCC w przegladarce)
let liveRInt = null;
let liveStates = null;
let liveGcc = 0;
let liveSgcc = 0;
let liveCurve = null; // Uint16Array [gcc0, sgcc0, gcc1, sgcc1, ...]

const N = DATA.n_nodes || 0;
const M = edges.length;
let head, nextEdge, toNode, dfn, low, compId, onStack, tStack, callU, callE, compSizes;

if (DATA.mode === "sweep2d") {
  head = new Int32Array(N);
  nextEdge = new Int32Array(M);
  toNode = new Int32Array(M);
  dfn = new Int32Array(N);
  low = new Int32Array(N);
  compId = new Int32Array(N);
  onStack = new Uint8Array(N);
  tStack = new Int32Array(N);
  callU = new Int32Array(N);
  callE = new Int32Array(N);
  compSizes = new Int32Array(N);
  liveRInt = new Uint16Array(M);
  liveStates = new Uint8Array(M);
} else {
  timeModeFrames = DATA.frames.map(f => ({
    ...f,
    states: decodeBase64Bytes(f.states_b64),
    r_q: f.r_b64 ? decodeBase64Bytes(f.r_b64) : null
  }));
}

function loadTimestampForSweep(tIdx) {
  currentTimeIdx = Math.max(0, Math.min(DATA.times.length - 1, tIdx));
  const tObj = DATA.times[currentTimeIdx];
  liveRInt.fill(10000);
  const sparse = decodeBase64Uint16(tObj.sparse_b64);
  for (let i = 0; i < sparse.length; i += 2) {
    liveRInt[sparse[i]] = sparse[i + 1];
  }
  liveCurve = decodeBase64Uint16(tObj.curve_b64);
  document.getElementById("timeSlider").value = currentTimeIdx;
  document.getElementById("timeReadout").textContent =
    `t = ${tObj.t_min} min (q_c = ${tObj.q_c.toFixed(2)})`;
}

function computeStatesLive(qVal) {
  const qInt = Math.round(qVal * 10000);
  const tObj = DATA.times[currentTimeIdx];
  const showBn = Math.abs(qVal - tObj.q_c) <= (DATA.dq * 0.55);

  head.fill(-1);
  liveStates.fill(0);
  for (let i = 0; i < M; i++) {
    if (liveRInt[i] >= qInt) {
      liveStates[i] = 1;
      const u = edges[i].u;
      toNode[i] = edges[i].v;
      nextEdge[i] = head[u];
      head[u] = i;
    }
  }

  dfn.fill(-1);
  onStack.fill(0);
  let timer = 0;
  let numComps = 0;
  let tTop = 0;
  let cTop = 0;

  for (let s = 0; s < N; s++) {
    if (dfn[s] !== -1) continue;
    dfn[s] = low[s] = timer++;
    onStack[s] = 1;
    tStack[tTop++] = s;
    callU[cTop] = s;
    callE[cTop] = head[s];
    cTop++;

    while (cTop > 0) {
      const topIdx = cTop - 1;
      const u = callU[topIdx];
      const e = callE[topIdx];
      if (e !== -1) {
        callE[topIdx] = nextEdge[e];
        const v = toNode[e];
        if (dfn[v] === -1) {
          dfn[v] = low[v] = timer++;
          onStack[v] = 1;
          tStack[tTop++] = v;
          callU[cTop] = v;
          callE[cTop] = head[v];
          cTop++;
        } else if (onStack[v]) {
          if (dfn[v] < low[u]) low[u] = dfn[v];
        }
      } else {
        cTop--;
        if (cTop > 0) {
          const parent = callU[cTop - 1];
          if (low[u] < low[parent]) low[parent] = low[u];
        }
        if (low[u] === dfn[u]) {
          const cid = numComps++;
          let csz = 0;
          while (true) {
            const w = tStack[--tTop];
            onStack[w] = 0;
            compId[w] = cid;
            csz++;
            if (w === u) break;
          }
          compSizes[cid] = csz;
        }
      }
    }
  }

  let c1 = -1, s1 = 0, c2 = -1, s2 = 0, c3 = -1, s3 = 0;
  for (let cid = 0; cid < numComps; cid++) {
    const sz = compSizes[cid];
    if (sz > s1) {
      s3 = s2; c3 = c2;
      s2 = s1; c2 = c1;
      s1 = sz; c1 = cid;
    } else if (sz > s2) {
      s3 = s2; c3 = c2;
      s2 = sz; c2 = cid;
    } else if (sz > s3) {
      s3 = sz; c3 = cid;
    }
  }
  if (s1 <= 1) c1 = -1;
  if (s2 <= 1) c2 = -1;
  if (s3 <= 1) c3 = -1;

  for (let i = 0; i < M; i++) {
    if (liveStates[i] === 0) continue;
    const cu = compId[edges[i].u];
    const cv = compId[edges[i].v];
    if (cu === cv) {
      if (cu === c1) liveStates[i] = 4;
      else if (cu === c2) liveStates[i] = 3;
      else if (cu === c3) liveStates[i] = 2;
    }
  }
  if (showBn && tObj.bn) {
    for (let k = 0; k < tObj.bn.length; k++) {
      liveStates[tObj.bn[k]] = 5;
    }
  }
  liveGcc = s1;
  liveSgcc = s2;
}

function getFrameCount() {
  return DATA.mode === "sweep2d" ? DATA.q_values.length : timeModeFrames.length;
}

function getCurrentStates() {
  return DATA.mode === "sweep2d" ? liveStates : timeModeFrames[currentIdx].states;
}

// Widok mapy (pan/zoom)
let view = { scale: 1, tx: 0, ty: 0 };
let dragging = false;
let dragStart = { x: 0, y: 0, tx: 0, ty: 0 };

function fitView() {
  const rect = mapCanvas.getBoundingClientRect();
  const w = rect.width || 800;
  const h = rect.height || 600;
  const pad = 28;
  const s = Math.min((w - 2 * pad) / DATA.bounds.w, (h - 2 * pad) / DATA.bounds.h);
  view.scale = s;
  view.tx = (w - DATA.bounds.w * s) / 2;
  view.ty = (h - DATA.bounds.h * s) / 2;
}

function resizeCanvas() {
  const dpr = window.devicePixelRatio || 1;
  const rect = mapCanvas.getBoundingClientRect();
  mapCanvas.width = Math.max(1, Math.floor(rect.width * dpr));
  mapCanvas.height = Math.max(1, Math.floor(rect.height * dpr));
  ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
  if (view.scale === 1 && view.tx === 0 && view.ty === 0) {
    fitView();
  }
  draw();
}

const STATE_STYLES = {
  0: { color: "#e2e6ec", width: 0.9, label: "Wyłączona / zakorkowana (r_ij < q)" },
  1: { color: "#94a3b8", width: 1.25, label: "Przejezdna (poza Top 3 SCC)" },
  2: { color: "#f59e0b", width: 2.3, label: "3. największy klaster (SCC #3)" },
  3: { color: "#2563eb", width: 2.7, label: "2. największy klaster (SGCC)" },
  4: { color: "#059669", width: 3.1, label: "Największy klaster (GCC)" },
  5: { color: "#dc2626", width: 5.2, label: "Krytyczne wąskie gardło!" }
};

function drawMap() {
  const rect = mapCanvas.getBoundingClientRect();
  const w = rect.width;
  const h = rect.height;
  ctx.clearRect(0, 0, w, h);
  ctx.fillStyle = "#ffffff";
  ctx.fillRect(0, 0, w, h);

  const st = getCurrentStates();
  const zoomBoost = Math.max(0.65, Math.min(2.2, Math.sqrt(view.scale)));

  ctx.save();
  ctx.translate(view.tx, view.ty);
  ctx.scale(view.scale, view.scale);
  ctx.lineCap = "round";
  ctx.lineJoin = "round";

  for (let layer = 0; layer <= 5; layer++) {
    const style = STATE_STYLES[layer];
    ctx.strokeStyle = style.color;
    ctx.lineWidth = (style.width * zoomBoost) / view.scale;
    ctx.beginPath();
    for (let i = 0; i < edges.length; i++) {
      if (st[i] !== layer) continue;
      const pts = edges[i].pts;
      ctx.moveTo(pts[0], pts[1]);
      for (let j = 2; j < pts.length; j += 2) {
        ctx.lineTo(pts[j], pts[j + 1]);
      }
    }
    ctx.stroke();
  }

  for (let i = 0; i < edges.length; i++) {
    if (st[i] !== 5) continue;
    const pts = edges[i].pts;
    const mid = Math.floor((pts.length / 2) / 2) * 2;
    const mx = pts[mid];
    const my = pts[mid + 1];
    ctx.beginPath();
    ctx.arc(mx, my, (6.0 * zoomBoost) / view.scale, 0, Math.PI * 2);
    ctx.fillStyle = "#dc2626";
    ctx.fill();
    ctx.lineWidth = (1.6 * zoomBoost) / view.scale;
    ctx.strokeStyle = "#ffffff";
    ctx.stroke();
  }

  if (hoverEdgeIdx >= 0) {
    const pts = edges[hoverEdgeIdx].pts;
    ctx.strokeStyle = "#0f172a";
    ctx.lineWidth = (6.5 * zoomBoost) / view.scale;
    ctx.beginPath();
    ctx.moveTo(pts[0], pts[1]);
    for (let j = 2; j < pts.length; j += 2) {
      ctx.lineTo(pts[j], pts[j + 1]);
    }
    ctx.stroke();
  }

  ctx.restore();
}

function drawChart() {
  const w = chartCanvas.width;
  const h = chartCanvas.height;
  cctx.clearRect(0, 0, w, h);

  const padL = 32, padR = 10, padT = 14, padB = 22;
  const pw = w - padL - padR;
  const ph = h - padT - padB;

  cctx.strokeStyle = "#334155";
  cctx.lineWidth = 1;
  cctx.beginPath();
  cctx.moveTo(padL, padT);
  cctx.lineTo(padL, h - padB);
  cctx.lineTo(w - padR, h - padB);
  cctx.stroke();

  if (DATA.mode === "time") {
    cctx.strokeStyle = "#38bdf8";
    cctx.lineWidth = 1.8;
    cctx.beginPath();
    timeModeFrames.forEach((f, idx) => {
      const x = padL + (idx / Math.max(1, timeModeFrames.length - 1)) * pw;
      const y = padT + (1.0 - f.q_c) * ph;
      if (idx === 0) cctx.moveTo(x, y);
      else cctx.lineTo(x, y);
    });
    cctx.stroke();

    cctx.fillStyle = "#94a3b8";
    cctx.font = "10px sans-serif";
    cctx.fillText("1.0", 6, padT + 6);
    cctx.fillText("0.0", 6, h - padB);
    cctx.fillText("0'", padL, h - 6);
    cctx.fillText(timeModeFrames[timeModeFrames.length - 1].t_min + "'", w - 26, h - 6);
  } else {
    const qVals = DATA.q_values;
    const tObj = DATA.times[currentTimeIdx];
    let maxGcc = 1, maxSgcc = 1;
    for (let i = 0; i < qVals.length; i++) {
      if (liveCurve[2 * i] > maxGcc) maxGcc = liveCurve[2 * i];
      if (liveCurve[2 * i + 1] > maxSgcc) maxSgcc = liveCurve[2 * i + 1];
    }

    cctx.strokeStyle = "#10b981";
    cctx.lineWidth = 2;
    cctx.beginPath();
    for (let i = 0; i < qVals.length; i++) {
      const x = padL + qVals[i] * pw;
      const y = padT + (1.0 - liveCurve[2 * i] / maxGcc) * ph;
      if (i === 0) cctx.moveTo(x, y);
      else cctx.lineTo(x, y);
    }
    cctx.stroke();

    cctx.strokeStyle = "#3b82f6";
    cctx.lineWidth = 1.9;
    cctx.beginPath();
    for (let i = 0; i < qVals.length; i++) {
      const x = padL + qVals[i] * pw;
      const y = padT + (1.0 - liveCurve[2 * i + 1] / maxSgcc) * ph;
      if (i === 0) cctx.moveTo(x, y);
      else cctx.lineTo(x, y);
    }
    cctx.stroke();

    const xCrit = padL + tObj.q_c * pw;
    cctx.save();
    cctx.setLineDash([4, 3]);
    cctx.strokeStyle = "#ef4444";
    cctx.lineWidth = 1.2;
    cctx.beginPath();
    cctx.moveTo(xCrit, padT);
    cctx.lineTo(xCrit, h - padB);
    cctx.stroke();
    cctx.restore();

    cctx.font = "bold 10px sans-serif";
    cctx.fillStyle = "#34d399";
    cctx.fillText("GCC", padL + 4, padT + 9);
    cctx.fillStyle = "#60a5fa";
    cctx.fillText("SGCC", padL + 34, padT + 9);
    cctx.font = "10px sans-serif";
    cctx.fillStyle = "#94a3b8";
    cctx.fillText("0.0", padL, h - 6);
    cctx.fillStyle = "#fca5a5";
    cctx.fillText("q_c", xCrit - 8, h - 6);
    cctx.fillStyle = "#94a3b8";
    cctx.fillText("1.0", w - 22, h - 6);
  }

  const cx = DATA.mode === "time"
    ? padL + (currentIdx / Math.max(1, timeModeFrames.length - 1)) * pw
    : padL + DATA.q_values[currentIdx] * pw;
  cctx.strokeStyle = "#f8fafc";
  cctx.lineWidth = 1.5;
  cctx.beginPath();
  cctx.moveTo(cx, padT);
  cctx.lineTo(cx, h - padB);
  cctx.stroke();
}

function updateUI() {
  const slider = document.getElementById("frameSlider");
  slider.value = currentIdx;

  let bnIndices = [];
  if (DATA.mode === "time") {
    const f = timeModeFrames[currentIdx];
    document.getElementById("lblPrimary").textContent = "Czas t";
    document.getElementById("valPrimary").textContent = f.t_min + " min";
    document.getElementById("lblSecondary").textContent = "Próg q_c(t)";
    document.getElementById("valSecondary").textContent = f.q_c.toFixed(2);
    document.getElementById("frameReadout").textContent = `t = ${f.t_min} min (${currentIdx + 1}/${timeModeFrames.length})`;
    document.getElementById("chartTitle").textContent = "Przebieg q_c(t) (kliknij, aby przeskoczyć)";
    document.getElementById("valGcc").textContent = f.gcc + " węzłów";
    document.getElementById("valSgcc").textContent = f.sgcc + " węzłów";
    document.getElementById("critBadge").classList.toggle("visible", f.bn.length > 0);
    document.getElementById("critBadge").textContent = `★ WĄSKIE GARDŁA: ${f.bn.length}`;
    bnIndices = f.bn;
  } else {
    const tObj = DATA.times[currentTimeIdx];
    const qVal = DATA.q_values[currentIdx];
    document.getElementById("lblPrimary").textContent = "Próg q (czas t=" + tObj.t_min + "')";
    document.getElementById("valPrimary").textContent = qVal.toFixed(2);
    document.getElementById("lblSecondary").textContent = "Próg krytyczny q_c";
    document.getElementById("valSecondary").textContent = tObj.q_c.toFixed(2);
    document.getElementById("frameReadout").textContent = `q = ${qVal.toFixed(2)} (${currentIdx + 1}/${DATA.q_values.length})`;
    document.getElementById("chartTitle").textContent = `Przejście fazowe dla t = ${tObj.t_min} min (kliknij)`;
    document.getElementById("valGcc").textContent = liveGcc + " węzłów";
    document.getElementById("valSgcc").textContent = liveSgcc + " węzłów";
    const isCrit = Math.abs(qVal - tObj.q_c) < (DATA.dq * 0.55);
    document.getElementById("critBadge").classList.toggle("visible", isCrit);
    document.getElementById("critBadge").textContent = "★ PUNKT KRYTYCZNY q_c ★";
    bnIndices = tObj.bn;
  }

  document.getElementById("bnCount").textContent = bnIndices.length;
  const bnList = document.getElementById("bnList");
  bnList.innerHTML = "";
  if (bnIndices.length === 0) {
    bnList.innerHTML = '<div class="bn-empty">Brak wykrytych wąskich gardeł w tej minucie</div>';
  } else {
    bnIndices.forEach(eIdx => {
      const e = edges[eIdx];
      const div = document.createElement("div");
      div.className = "bn-item";
      const label = e.name ? `${e.name} [${e.hw}]` : `${e.id} [${e.hw}]`;
      div.textContent = label;
      div.onclick = () => focusOnEdge(eIdx);
      bnList.appendChild(div);
    });
  }
}

function focusOnEdge(eIdx) {
  const b = edges[eIdx].bbox;
  const cx = 0.5 * (b[0] + b[2]);
  const cy = 0.5 * (b[1] + b[3]);
  const rect = mapCanvas.getBoundingClientRect();
  view.scale = Math.max(view.scale, 3.2);
  view.tx = rect.width / 2 - cx * view.scale;
  view.ty = rect.height / 2 - cy * view.scale;
  hoverEdgeIdx = eIdx;
  draw();
}

function draw() {
  if (DATA.mode === "sweep2d") {
    computeStatesLive(DATA.q_values[currentIdx]);
  }
  drawMap();
  drawChart();
  updateUI();
}

function scheduleNextFrame() {
  if (!playing) return;
  const speed = parseFloat(document.getElementById("speedSelect").value) || 1.0;
  const autoSlow = document.getElementById("chkAutoSlow").checked;
  let baseMs = DATA.mode === "time" ? 260 : 180;

  if (autoSlow) {
    if (DATA.mode === "time") {
      if (timeModeFrames[currentIdx].bn.length > 0) baseMs = 520;
    } else {
      const qVal = DATA.q_values[currentIdx];
      const qcVal = DATA.times[currentTimeIdx].q_c;
      if (Math.abs(qVal - qcVal) < 0.035) baseMs = 700;
    }
  }

  const delay = Math.max(35, Math.round(baseMs / speed));
  timerId = setTimeout(() => {
    currentIdx = (currentIdx + 1) % getFrameCount();
    draw();
    scheduleNextFrame();
  }, delay);
}

function setPlaying(state) {
  playing = state;
  if (timerId) { clearTimeout(timerId); timerId = null; }
  const btn = document.getElementById("btnPlay");
  btn.textContent = playing ? "⏸ Pauza" : "▶ Odtwórz";
  if (playing) scheduleNextFrame();
}

function stepFrame(delta) {
  setPlaying(false);
  const cnt = getFrameCount();
  currentIdx = (currentIdx + delta + cnt) % cnt;
  draw();
}

// Inicjalizacja kontrolek
document.getElementById("frameSlider").max = getFrameCount() - 1;

if (DATA.mode === "sweep2d") {
  document.getElementById("timeBar").style.display = "flex";
  document.getElementById("qBadge").style.display = "inline-block";
  document.getElementById("btnJumpQc").style.display = "inline-block";

  const timeSlider = document.getElementById("timeSlider");
  timeSlider.max = DATA.times.length - 1;
  const initTIdx = DATA.default_time_idx || 0;
  loadTimestampForSweep(initTIdx);

  timeSlider.oninput = (ev) => {
    setPlaying(false);
    loadTimestampForSweep(parseInt(ev.target.value, 10));
    draw();
  };
  document.getElementById("btnTimePrev").onclick = () => {
    setPlaying(false);
    loadTimestampForSweep(currentTimeIdx - 1);
    draw();
  };
  document.getElementById("btnTimeNext").onclick = () => {
    setPlaying(false);
    loadTimestampForSweep(currentTimeIdx + 1);
    draw();
  };
  document.querySelectorAll(".time-preset").forEach(btn => {
    btn.onclick = () => {
      const targetMin = parseInt(btn.dataset.min, 10);
      let bestIdx = 0;
      let bestDiff = 1e9;
      DATA.times.forEach((t, idx) => {
        const d = Math.abs(t.t_min - targetMin);
        if (d < bestDiff) { bestDiff = d; bestIdx = idx; }
      });
      setPlaying(false);
      loadTimestampForSweep(bestIdx);
      draw();
    };
  });
  document.getElementById("btnJumpQc").onclick = () => {
    setPlaying(false);
    const qcVal = DATA.times[currentTimeIdx].q_c;
    let bestIdx = 0;
    let bestDiff = 1e9;
    DATA.q_values.forEach((q, idx) => {
      const d = Math.abs(q - qcVal);
      if (d < bestDiff) { bestDiff = d; bestIdx = idx; }
    });
    currentIdx = bestIdx;
    draw();
  };
}

document.getElementById("btnPlay").onclick = () => setPlaying(!playing);
document.getElementById("btnPrev").onclick = () => stepFrame(-1);
document.getElementById("btnNext").onclick = () => stepFrame(1);
document.getElementById("frameSlider").oninput = (ev) => {
  setPlaying(false);
  currentIdx = parseInt(ev.target.value, 10);
  draw();
};
document.getElementById("speedSelect").onchange = () => {
  if (playing) { clearTimeout(timerId); scheduleNextFrame(); }
};
document.getElementById("btnResetView").onclick = () => { fitView(); draw(); };
document.getElementById("btnZoomIn").onclick = () => zoomAtCenter(1.35);
document.getElementById("btnZoomOut").onclick = () => zoomAtCenter(1 / 1.35);

function zoomAtPoint(factor, sx, sy) {
  const newScale = Math.max(0.3, Math.min(25, view.scale * factor));
  const wx = (sx - view.tx) / view.scale;
  const wy = (sy - view.ty) / view.scale;
  view.scale = newScale;
  view.tx = sx - wx * newScale;
  view.ty = sy - wy * newScale;
  draw();
}
function zoomAtCenter(factor) {
  const r = mapCanvas.getBoundingClientRect();
  zoomAtPoint(factor, r.width / 2, r.height / 2);
}

chartCanvas.onclick = (ev) => {
  const rect = chartCanvas.getBoundingClientRect();
  const x = (ev.clientX - rect.left) * (chartCanvas.width / rect.width);
  const padL = 32, padR = 10;
  const pw = chartCanvas.width - padL - padR;
  const ratio = Math.max(0, Math.min(1, (x - padL) / pw));
  setPlaying(false);
  currentIdx = Math.round(ratio * (getFrameCount() - 1));
  draw();
};

mapCanvas.addEventListener("wheel", (ev) => {
  ev.preventDefault();
  const rect = mapCanvas.getBoundingClientRect();
  const factor = ev.deltaY < 0 ? 1.18 : 1 / 1.18;
  zoomAtPoint(factor, ev.clientX - rect.left, ev.clientY - rect.top);
}, { passive: false });

mapCanvas.addEventListener("mousedown", (ev) => {
  dragging = true;
  dragStart = { x: ev.clientX, y: ev.clientY, tx: view.tx, ty: view.ty };
});
window.addEventListener("mouseup", () => { dragging = false; });

function distToSegmentSq(px, py, x1, y1, x2, y2) {
  const dx = x2 - x1, dy = y2 - y1;
  const l2 = dx * dx + dy * dy;
  if (l2 === 0) return (px - x1) * (px - x1) + (py - y1) * (py - y1);
  let t = ((px - x1) * dx + (py - y1) * dy) / l2;
  t = Math.max(0, Math.min(1, t));
  const rx = x1 + t * dx - px, ry = y1 + t * dy - py;
  return rx * rx + ry * ry;
}

mapCanvas.addEventListener("mousemove", (ev) => {
  const rect = mapCanvas.getBoundingClientRect();
  const sx = ev.clientX - rect.left;
  const sy = ev.clientY - rect.top;

  if (dragging) {
    view.tx = dragStart.tx + (ev.clientX - dragStart.x);
    view.ty = dragStart.ty + (ev.clientY - dragStart.y);
    drawMap();
    return;
  }

  const wx = (sx - view.tx) / view.scale;
  const wy = (sy - view.ty) / view.scale;
  const threshWorld = 9.0 / view.scale;
  const threshSq = threshWorld * threshWorld;

  let bestIdx = -1;
  let bestD2 = threshSq;
  for (let i = 0; i < edges.length; i++) {
    const b = edges[i].bbox;
    if (wx < b[0] - threshWorld || wx > b[2] + threshWorld || wy < b[1] - threshWorld || wy > b[3] + threshWorld) {
      continue;
    }
    const pts = edges[i].pts;
    for (let j = 0; j < pts.length - 2; j += 2) {
      const d2 = distToSegmentSq(wx, wy, pts[j], pts[j + 1], pts[j + 2], pts[j + 3]);
      if (d2 < bestD2) {
        bestD2 = d2;
        bestIdx = i;
      }
    }
  }

  if (bestIdx !== hoverEdgeIdx) {
    hoverEdgeIdx = bestIdx;
    drawMap();
  }

  if (bestIdx >= 0) {
    const e = edges[bestIdx];
    const sCode = getCurrentStates()[bestIdx];
    let rStr = "-";
    if (DATA.mode === "sweep2d") {
      rStr = (liveRInt[bestIdx] / 10000.0).toFixed(3);
    } else {
      const rArr = timeModeFrames[currentIdx].r_q;
      if (rArr) rStr = (rArr[bestIdx] / 255.0).toFixed(2);
    }
    const stInfo = STATE_STYLES[sCode];
    tooltip.innerHTML =
      `<b>${e.name || e.id}</b><br>` +
      `Typ: ${e.hw} | v_max: ${e.vmax.toFixed(1)} km/h<br>` +
      `Prędkość wzgl. r_ij: <b>${rStr}</b><br>` +
      `Stan: <span style="color:${stInfo.color};font-weight:700">${stInfo.label}</span>`;
    tooltip.style.display = "block";
    tooltip.style.left = Math.min(rect.width - 260, sx + 14) + "px";
    tooltip.style.top = Math.min(rect.height - 95, sy + 14) + "px";
  } else {
    tooltip.style.display = "none";
  }
});

mapCanvas.addEventListener("mouseleave", () => {
  tooltip.style.display = "none";
  if (hoverEdgeIdx !== -1) { hoverEdgeIdx = -1; drawMap(); }
});

window.addEventListener("keydown", (ev) => {
  if (ev.code === "Space") { ev.preventDefault(); setPlaying(!playing); }
  else if (ev.code === "ArrowRight") { ev.preventDefault(); stepFrame(1); }
  else if (ev.code === "ArrowLeft") { ev.preventDefault(); stepFrame(-1); }
});

window.addEventListener("resize", resizeCanvas);
resizeCanvas();
</script>
</body>
</html>
"""


def _build_projected_edges(net_info: dict, include_topology: bool = False):
    """Rzutuje wspolrzedne geograficzne sieci na uklad ekranowy [0..1000] z zachowaniem proporcji."""
    segments = net_info["segments"]
    vmax_df = net_info["vmax_df"]
    u_idx = net_info["u_idx"]
    v_idx = net_info["v_idx"]

    all_pts = [pt for seg in segments for pt in seg]
    lons = [p[0] for p in all_pts]
    lats = [p[1] for p in all_pts]
    min_lon, max_lon = min(lons), max(lons)
    min_lat, max_lat = min(lats), max(lats)

    cos_lat = float(np.cos(np.radians(0.5 * (min_lat + max_lat))))
    span_x = max(1e-6, (max_lon - min_lon) * cos_lat)
    span_y = max(1e-6, (max_lat - min_lat))
    scale = 1000.0 / max(span_x, span_y)

    edges_json = []
    for i, seg in enumerate(segments):
        row = vmax_df.iloc[i]
        flat = []
        xs = []
        ys = []
        for lon, lat in seg:
            x = round((lon - min_lon) * cos_lat * scale, 1)
            y = round((max_lat - lat) * scale, 1)
            flat.extend([x, y])
            xs.append(x)
            ys.append(y)
        name_val = "" if (row["name"] != row["name"]) else str(row["name"])
        obj = {
            "id": str(row["edge_id"]),
            "name": name_val,
            "hw": str(row["highway"]),
            "vmax": round(float(row["vmax_effective_kmh"]), 1),
            "pts": flat,
            "bbox": [min(xs), min(ys), max(xs), max(ys)],
        }
        if include_topology:
            obj["u"] = int(u_idx[i])
            obj["v"] = int(v_idx[i])
        edges_json.append(obj)

    bounds = {
        "w": round(span_x * scale, 1),
        "h": round(span_y * scale, 1),
    }
    return edges_json, bounds


def compute_edge_states_array(net_info: dict, r_vals: np.ndarray, q: float, bottleneck_idxs: set[int] | None):
    """Koduje stan kazdej krawedzi jako uint8: 0=nieakt, 1=akt, 2=SCC3, 3=SGCC, 4=GCC, 5=BN."""
    from scipy.sparse import csr_matrix
    from scipy.sparse.csgraph import connected_components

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

    states = np.zeros(n_edges, dtype=np.uint8)
    states[active] = 1
    same_comp = active & (labels[u_idx] == labels[v_idx])
    if c3 != -1:
        states[same_comp & (labels[u_idx] == c3)] = 2
    if c2 != -1:
        states[same_comp & (labels[u_idx] == c2)] = 3
    if c1 != -1:
        states[same_comp & (labels[u_idx] == c1)] = 4

    if bottleneck_idxs:
        for e_idx in bottleneck_idxs:
            states[e_idx] = 5

    return states, gcc_sz, sgcc_sz


def write_interactive_html(out_path: Path, title: str, subtitle: str, payload: dict):
    data_str = json.dumps(payload, separators=(",", ":"), ensure_ascii=False)
    html = (
        HTML_TEMPLATE
        .replace("__TITLE__", title)
        .replace("__SUBTITLE__", subtitle)
        .replace("__DATA_JSON__", data_str)
    )
    out_path.write_text(html, encoding="utf-8")
    print(f"[OK] Zapisano interaktywny HTML: {out_path} ({out_path.stat().st_size / 1024:.0f} KB)")
