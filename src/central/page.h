// Control page served by the central. Self-contained: there is no internet on
// the central's own WiFi network.
#pragma once

#include <pgmspace.h>

const char kPage[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="es">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Pescadito de Luz</title>
<style>
:root { color-scheme: dark; }
* { box-sizing: border-box; }
body { margin: 0 auto; max-width: 480px; padding: 16px; background: #0d1420; color: #e8edf5;
  font: 16px/1.4 system-ui, sans-serif; }
h1 { font-size: 22px; margin: 0; }
h2 { font-size: 15px; margin: 20px 0 8px; color: #a9b6c9; font-weight: 600; }
#status { margin: 2px 0 8px; color: #a9b6c9; font-size: 14px; }
svg { display: block; width: 100%; background: #060a12; border-radius: 12px; }
.grid { display: grid; grid-template-columns: repeat(4, 1fr); gap: 8px; }
button, label.pick { min-height: 48px; border: 2px solid #2b384d; border-radius: 10px;
  background: #18212f; color: inherit; font: inherit; font-size: 14px; padding: 4px; cursor: pointer; }
button[aria-pressed=true], label.pick.on { border-color: #fff; }
button:focus-visible, input:focus-visible { outline: 3px solid #7db4ff; outline-offset: 2px; }
.dot { display: block; width: 18px; height: 18px; border-radius: 50%; margin: 0 auto 2px; }
label.pick { display: flex; flex-direction: column; align-items: center; justify-content: center; }
label.pick input { width: 30px; height: 20px; padding: 0; border: 0; background: none; }
input[type=range] { width: 100%; height: 32px; }
</style>
</head>
<body>
<h1>Pescadito de Luz</h1>
<p id="status" role="status">Conectando…</p>
<svg id="fish" viewBox="-1.95 -0.75 3.2 1.5" role="img" aria-label="Vista previa de las 47 luces"></svg>
<h2>Patrón</h2>
<div class="grid" id="patterns"></div>
<h2 id="colorTitle">Color</h2>
<div class="grid" id="colors"></div>
<h2><label for="bright">Brillo</label></h2>
<input id="bright" type="range" min="10" max="255" value="255">
<script>
const PATTERNS = [["fijo","Fijo"],["lento","Lento"],["rapido","Rápido"],["doble","Doble"],
  ["respirar","Respirar"],["destello","Destello"],["onda","Onda"],["arcoiris","Arcoíris"]];
const COLORS = [["ff0000","Rojo"],["ffa000","Amarillo"],["00ff00","Verde"],["00ffff","Cian"],
  ["0000ff","Azul"],["ff00ff","Magenta"],["ffffff","Blanco"]];
const $ = id => document.getElementById(id);
let show = { pattern: "arcoiris", color: "0000ff", brightness: 255 };

// 47 dots evenly spaced along a fish outline.
const N = 47, curve = [], dots = [];
for (let i = 0; i <= 2000; i++) {
  const t = i / 2000 * 2 * Math.PI, s = Math.sin(t), c = Math.cos(t);
  curve.push([c - s * s / Math.SQRT2 - 0.1, c * s]);
}
const dist = [0];
for (let i = 1; i < curve.length; i++)
  dist.push(dist[i - 1] + Math.hypot(curve[i][0] - curve[i - 1][0], curve[i][1] - curve[i - 1][1]));
for (let n = 0, i = 0; n < N; n++) {
  while (dist[i] < dist[2000] * n / N) i++;
  const dot = document.createElementNS("http://www.w3.org/2000/svg", "circle");
  dot.setAttribute("cx", curve[i][0]); dot.setAttribute("cy", curve[i][1]); dot.setAttribute("r", 0.042);
  $("fish").append(dot); dots.push(dot);
}

function mark() {
  for (const b of $("patterns").children) b.setAttribute("aria-pressed", b.value === show.pattern);
  let preset = false;
  for (const b of $("colors").querySelectorAll("button")) {
    const on = b.value === show.color; preset = preset || on; b.setAttribute("aria-pressed", on);
  }
  pick.classList.toggle("on", !preset);
  picker.value = "#" + show.color;
  $("colorTitle").textContent = show.pattern === "arcoiris" ? "Color (elige uno para salir de Arcoíris)" : "Color";
}

// Only the latest change is sent while one is in flight.
let sending = false, dirty = false;
async function send() {
  mark();
  if (sending) { dirty = true; return; }
  sending = true;
  do {
    dirty = false;
    try { await fetch("/api/show", { method: "POST", body: new URLSearchParams(show) }); }
    catch { $("status").textContent = "No se envió. ¿Sigues en el WiFi Pescadito?"; }
  } while (dirty);
  sending = false;
}

for (const [value, name] of PATTERNS) {
  const b = document.createElement("button");
  b.value = value; b.textContent = name;
  b.onclick = () => { show.pattern = value; send(); };
  $("patterns").append(b);
}
function chooseColor(value) {
  show.color = value;
  if (show.pattern === "arcoiris") show.pattern = "fijo";
  send();
}
for (const [value, name] of COLORS) {
  const b = document.createElement("button"), dot = document.createElement("span");
  dot.className = "dot"; dot.style.background = "#" + value;
  b.value = value; b.append(dot, name);
  b.onclick = () => chooseColor(value);
  $("colors").append(b);
}
const pick = document.createElement("label"), picker = document.createElement("input");
pick.className = "pick"; picker.type = "color";
pick.append(picker, "Otro");
picker.oninput = () => chooseColor(picker.value.slice(1));
$("colors").append(pick);
$("bright").oninput = e => { show.brightness = e.target.value; send(); };

let first = true;
async function poll() {
  try {
    const s = await (await fetch("/api/state", { signal: AbortSignal.timeout(3000) })).json();
    dots.forEach((d, i) => d.setAttribute("fill", "#" + s.colors.substr(i * 6, 6)));
    $("status").textContent = s.lights === 1 ? "1 luz conectada" : s.lights + " luces conectadas";
    if (first) {
      first = false;
      show = { pattern: s.pattern, color: s.color, brightness: s.brightness };
      $("bright").value = s.brightness; mark();
    }
  } catch { $("status").textContent = "Sin conexión con la central"; }
  setTimeout(poll, 150);
}
mark(); poll();
</script>
</body>
</html>
)HTML";
