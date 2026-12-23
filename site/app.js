// The page around the game: controls, dispatch desk, Gantt charts and the frame loop.
import { executedAt, explain, FLOORS, GhostHuntGame, POLICIES, short, simulate, validate } from "./engine.js";
import { GHOSTS, Hotel } from "./draw.js";

const $ = (id) => document.getElementById(id);
const el = (tag, props = {}, ...children) => {
  const node = Object.assign(document.createElement(tag), props);
  node.append(...children);
  return node;
};
const text = (id, value) => { if ($(id).textContent !== String(value)) $(id).textContent = value; };

const hotel = new Hotel($("hotel"));
const calm = matchMedia("(prefers-reduced-motion: reduce)").matches;
const state = { level: 1, processes: FLOORS[1].processes, custom: false, policy: 2, playing: false, paused: false, auto: !calm, time: 0, noticeUntil: 0 };
const held = { keys: new Set(), pad: { x: 0, y: 0 }, mouse: false, aim: null, touch: new Set() };
let game;

// ---------- starting and switching ----------

function reset({ playing = false } = {}) {
  game = new GhostHuntGame(state.processes, state.policy, state.level, $("hard").checked);
  state.playing = playing;
  state.paused = false;
  state.noticeUntil = 0;
  held.keys.clear(); held.touch.clear(); held.mouse = false; held.pad = { x: 0, y: 0 };
  document.body.classList.toggle("playing", playing);
  $("overlay").hidden = true;
  if (!playing) hotel.shown = null;
  drawTimeline();
  drawComparison();
  refresh(true);
}

function choose(change) {
  Object.assign(state, change, { auto: !calm });
  reset();
}

function radios(id, name, options, checked, onChange) {
  options.forEach((label, i) => {
    const input = el("input", { type: "radio", name, checked: i === checked });
    input.addEventListener("change", () => onChange(i));
    $(id).append(el("label", {}, input, el("span", { textContent: label })));
  });
}

radios("floors", "floor", FLOORS.map((f) => f.name), state.level, (level) => { choose({ level, processes: FLOORS[level].processes, custom: false }); fillEditor(); });
radios("policies", "policy", POLICIES.map((p) => p.name), state.policy, (policy) => choose({ policy }));

function pickPolicy(policy) {
  $("policies").querySelectorAll("input")[policy].checked = true;
  choose({ policy });
}

const actions = {
  play: () => { reset({ playing: true }); $("stage").scrollIntoView({ block: "nearest" }); },
  retry: () => reset({ playing: true }),
  watch: () => { state.auto = false; reset(); },
  pause: () => pause(!state.paused),
  auto: () => {
    if (game.clock >= game.schedule.finish) { game.clock = 0; state.auto = true; }
    else state.auto = !state.auto;
  },
  step: () => step(1),
  back: () => step(-1),
  next: () => { $("floors").querySelectorAll("input")[state.level + 1].checked = true; Object.assign(state, { level: state.level + 1, processes: FLOORS[state.level + 1].processes }); reset({ playing: true }); fillEditor(); },
  compare: () => { actions.watch(); $("compare").scrollIntoView({ behavior: calm ? "auto" : "smooth", block: "center" }); },
  add: () => addRow(),
};
document.addEventListener("click", (e) => { const name = e.target.closest("[data-do]")?.dataset.do; if (name) { actions[name](); refresh(true); } });
$("hard").addEventListener("change", () => reset({ playing: state.playing }));

function step(amount) {
  state.auto = false;
  game.clock = Math.max(0, Math.min(game.schedule.finish, Math.floor(game.clock + 1e-7) + amount));
}

function pause(on) {
  if (!state.playing || game.state !== "playing" || state.paused === on) return;
  state.paused = on;
  held.keys.clear(); held.touch.clear(); held.mouse = false;
  text("pause", on ? "Resume" : "Pause");
  if (on) overlay("Paused", "The hotel waits for you.", [["pause", "Resume", true], ["retry", "Restart"]]);
  else $("overlay").hidden = true;
}

function overlay(title, message, buttons) {
  text("overlay-title", title);
  text("overlay-text", message);
  $("overlay-buttons").replaceChildren(...buttons.map(([name, label, primary]) => {
    const b = el("button", { textContent: label, className: primary ? "gold" : "" });
    b.dataset.do = name;
    return b;
  }));
  $("overlay").hidden = false;
  $("overlay-buttons").firstChild.focus({ preventScroll: true });
}

function finish() {
  const won = game.state === "won";
  const wait = game.schedule.averageWaiting.toFixed(2);
  const message = won
    ? `Score ${game.score()}. The average ghost waited ${wait} units under ${POLICIES[state.policy].name}.`
    : `${game.captured} of ${game.processes.length} ghosts captured. ${game.health <= 0 ? "The curses got you." : "The shift ran out of time."}`;
  const next = won && !state.custom && state.level < 4;
  overlay(won ? "Floor secured" : "Shift lost", message,
    [...(next ? [["next", "Next floor", true]] : []), ["retry", won ? "Play again" : "Try again", !next], ["compare", "Compare"]]);
}

// ---------- input ----------

const KEYS = { KeyW: "up", ArrowUp: "up", KeyS: "down", ArrowDown: "down", KeyA: "left", ArrowLeft: "left", KeyD: "right", ArrowRight: "right", Space: "dash", KeyQ: "pulse", KeyE: "fire" };
addEventListener("keydown", (e) => {
  if (!state.playing || e.ctrlKey || e.metaKey || e.altKey || e.target.matches("input:not([type=checkbox]):not([type=radio])")) return;
  if (e.code === "KeyP" || e.code === "Escape") { if (!e.repeat) pause(!state.paused); return; }
  const key = KEYS[e.code];
  if (!key || !$("overlay").hidden) return;
  e.preventDefault();
  held.keys.add(key);
});
addEventListener("keyup", (e) => held.keys.delete(KEYS[e.code]));
addEventListener("blur", () => pause(true));
document.addEventListener("visibilitychange", () => { if (document.hidden) pause(true); });

const canvas = $("hotel");
canvas.addEventListener("pointermove", (e) => { if (e.pointerType === "mouse") held.aim = hotel.toWorld(e.clientX, e.clientY); });
canvas.addEventListener("pointerleave", () => { if (!held.mouse) held.aim = null; });
canvas.addEventListener("pointerdown", (e) => {
  if (e.pointerType !== "mouse" || e.button) return;
  held.aim = hotel.toWorld(e.clientX, e.clientY);
  held.mouse = true;
  canvas.setPointerCapture(e.pointerId);
});
for (const name of ["pointerup", "pointercancel"]) canvas.addEventListener(name, () => { held.mouse = false; });

for (const button of document.querySelectorAll("[data-hold]")) {
  button.addEventListener("pointerdown", (e) => { button.setPointerCapture(e.pointerId); held.touch.add(button.dataset.hold); });
  for (const name of ["pointerup", "pointercancel"]) button.addEventListener(name, () => held.touch.delete(button.dataset.hold));
  button.addEventListener("contextmenu", (e) => e.preventDefault());
}
const pad = $("pad");
const steer = (e) => {
  const r = pad.getBoundingClientRect(), x = (e.clientX - r.left) / r.width * 2 - 1, y = (e.clientY - r.top) / r.height * 2 - 1;
  held.pad = { x: Math.max(-1, Math.min(1, x)), y: Math.max(-1, Math.min(1, y)) };
  pad.firstChild.style.transform = `translate(${held.pad.x * 36}px, ${held.pad.y * 36}px)`;
};
pad.addEventListener("pointerdown", (e) => { pad.setPointerCapture(e.pointerId); steer(e); });
pad.addEventListener("pointermove", (e) => { if (pad.hasPointerCapture(e.pointerId)) steer(e); });
for (const name of ["pointerup", "pointercancel"]) pad.addEventListener(name, () => { held.pad = { x: 0, y: 0 }; pad.firstChild.style.transform = ""; });

function readInput() {
  const on = (name) => held.keys.has(name) || held.touch.has(name);
  return {
    up: on("up") || held.pad.y < -0.35, down: on("down") || held.pad.y > 0.35, left: on("left") || held.pad.x < -0.35, right: on("right") || held.pad.x > 0.35,
    dash: on("dash"), pulse: on("pulse"), channel: on("fire") || held.mouse, autoAim: on("fire"),
    aim: held.aim ?? { x: game.player.x + game.facing.x * 100, y: game.player.y + game.facing.y * 100 },
  };
}

// ---------- what the page shows ----------

function ganttParts(schedule, marks) {
  const at = (t) => `${t / schedule.finish * 100}%`;
  const parts = schedule.timeline.map((s) => {
    const span = el("span", { textContent: (s.end - s.start) / schedule.finish < 0.035 ? "" : s.process < 0 ? "idle" : "G" + state.processes[s.process].id, className: s.process < 0 ? "idle" : "" });
    span.title = `${s.process < 0 ? "Idle" : "G" + state.processes[s.process].id}, ${s.start} to ${s.end}`;
    span.style.cssText = `left:${at(s.start)};width:${at(s.end - s.start)};--c:${GHOSTS[Math.max(0, s.process) % 6]}`;
    span.dataset.start = s.start;
    return span;
  });
  if (marks) {
    let last = 0;
    const ends = [0];
    for (const { start } of schedule.timeline) if ((start - last) / schedule.finish > 0.05 && (schedule.finish - start) / schedule.finish > 0.05) { ends.push(start); last = start; }
    for (const t of [...ends, schedule.finish]) { const em = el("em", { textContent: t }); em.style.left = at(t); parts.push(em); }
  }
  return parts;
}

function drawTimeline() {
  $("timeline").replaceChildren(...ganttParts(game.schedule, true), el("i"));
  $("scrub").max = game.schedule.finish;
}

function drawComparison() {
  const all = POLICIES.map((_, i) => simulate(state.processes, i));
  const best = Math.min(...all.map((s) => s.averageWaiting));
  $("compare").replaceChildren(...all.map((s, i) => {
    const lowest = s.averageWaiting <= best + 1e-9;
    const chart = el("span", { className: "gantt" }, ...ganttParts(s, false));
    const row = el("button", { className: "policy", onclick: () => pickPolicy(i) },
      el("span", {}, el("strong", { textContent: POLICIES[i].name }), el("small", { textContent: POLICIES[i].full })),
      el("span", {}, el("strong", { textContent: s.averageWaiting.toFixed(2), className: lowest ? "best" : "" }), el("small", { textContent: lowest ? "lowest wait" : "average wait" })),
      el("span", {}, el("strong", { textContent: s.averageTurnaround.toFixed(2) }), el("small", { textContent: "turnaround" })), chart);
    row.setAttribute("aria-pressed", i === state.policy);
    return row;
  }));
  $("metrics-note").textContent = `Every ghost under ${POLICIES[state.policy].name}, in CPU time units. ${POLICIES[state.policy].rule}`;
  $("metrics").tBodies[0].replaceChildren(...state.processes.map((p, i) => {
    const m = game.schedule.metrics[i];
    return el("tr", {}, ...["G" + p.id, p.arrival, p.burst, p.priority, m.firstStart, m.completion, m.turnaround, m.waiting, m.response].map((v) => el("td", { textContent: v })));
  }));
}

let shownKey = "";
function refresh(force = false) {
  const { schedule, processes } = game, clock = game.state === "won" ? schedule.finish : game.clock, t = clock.toFixed(1);
  $("timeline").lastChild.style.left = `${clock / schedule.finish * 100}%`;
  if (state.playing) {
    text("health", Math.ceil(game.health)); $("health-bar").style.width = game.health + "%";
    text("battery", Math.round(game.battery)); $("battery-bar").style.width = game.battery + "%";
    const left = Math.max(0, Math.ceil(game.deadline - game.elapsed));
    text("left", `${Math.floor(left / 60)}:${String(left % 60).padStart(2, "0")}`);
  } else {
    $("scrub").value = clock;
    text("auto", clock >= schedule.finish ? "Replay" : state.auto ? "Pause" : "Auto play");
  }
  text("cleared", `${game.captured} of ${processes.length}`);
  const key = `${t} ${game.hint} ${state.playing}`;
  if (!force && key === shownKey) return;
  shownKey = key;
  const d = explain(processes, schedule, clock);
  text("hint", state.playing ? game.hint : "Watching the scheduler. Drag the bar below to any moment.");
  text("policy", POLICIES[state.policy].name);
  text("clock", state.playing || state.auto ? t : short(clock));
  text("running", d.current >= 0 ? `Running G${processes[d.current].id}` : clock >= schedule.finish ? "All clear" : "CPU idle");
  text("reason", d.reason.replace("AT=", "arrival ").replace("BT=", "burst ").replace("P=", "priority ").replace(/: (\S+) left < (G\d+): (\S+) left\. Choose the shorter remainder\./, " has $1 left, $2 has $3. The shorter remainder wins."));
  $("ready").tBodies[0].replaceChildren(...d.ready.map((i) => {
    const p = processes[i];
    return el("tr", { className: i === d.current ? "on" : "" }, ...["G" + p.id, p.arrival, p.burst, (p.burst - executedAt(schedule, i, clock)).toFixed(1), p.priority, i === d.current ? "on CPU" : "waits"].map((v) => el("td", { textContent: v })));
  }));
  text("next", d.nextArrival >= 0 ? `G${processes[d.nextArrival].id} arrives at ${processes[d.nextArrival].arrival}.` : "No more arrivals.");
  $("log").replaceChildren(...d.history.map((line) => el("li", { textContent: line, className: line.includes("PREEMPT") ? "preempt" : "" })));
  for (const span of $("timeline").querySelectorAll("span")) span.classList.toggle("later", Number(span.dataset.start) >= clock);
}

$("scrub").addEventListener("input", () => { state.auto = false; game.clock = Number($("scrub").value); refresh(true); });

// ---------- workload editor ----------

const FIELDS = ["id", "arrival", "burst", "priority"];
function addRow(p) {
  const body = $("editor").querySelector("tbody"), n = body.rows.length + 1;
  if (n > 12) { text("problem", "The hotel holds up to 12 ghosts."); return; }
  const ids = [...body.querySelectorAll("[name=id]")].map((i) => Number(i.value));
  p ??= { id: Math.max(0, ...ids) + 1, arrival: 0, burst: 3, priority: 1 };
  const remove = el("button", { type: "button", textContent: "Remove", onclick: () => { row.remove(); text("problem", ""); } });
  const row = el("tr", {}, ...FIELDS.map((f) => {
    const input = el("input", { name: f, value: p[f], inputMode: "numeric", autocomplete: "off" });
    input.setAttribute("aria-label", `${f}, row ${n}`);
    return el("td", {}, input);
  }), el("td", {}, remove));
  body.append(row);
}

function fillEditor() {
  $("editor").querySelector("tbody").replaceChildren();
  state.processes.forEach(addRow);
  text("problem", "");
}

$("editor").addEventListener("submit", (e) => {
  e.preventDefault();
  const processes = [...$("editor").querySelector("tbody").rows].map((row) => Object.fromEntries([...row.querySelectorAll("input")].map((i) => [i.name, /^\s*\d+\s*$/.test(i.value) ? Number(i.value) : NaN])));
  const error = validate(processes);
  text("problem", error);
  if (error) return;
  choose({ processes, custom: true });
  $("floors").scrollIntoView({ behavior: calm ? "auto" : "smooth" });
});

// ---------- frame loop ----------

let previous = performance.now();
function frame(now) {
  const dt = Math.min(0.05, Math.max(0, now - previous) / 1000);
  previous = now;
  if (state.playing) {
    let walking = false;
    if (!state.paused && game.state === "playing") {
      state.time += dt;
      const input = readInput();
      walking = input.up || input.down || input.left || input.right;
      game.update(input, dt);
      if (game.events.includes("preempt")) {
        text("notice", explain(game.processes, game.schedule, game.clock).history.at(-1).replace("PREEMPT ", ""));
        state.noticeUntil = game.elapsed + 3.5;
      }
      if (game.state !== "playing") finish();
    }
    $("notice").hidden = game.elapsed >= state.noticeUntil || game.state !== "playing";
    hotel.draw(game, { time: state.time, walking, still: calm, aim: held.keys.has("fire") || held.touch.has("fire") ? null : held.aim });
  } else {
    if (!calm) state.time += dt;
    $("notice").hidden = true;
    if (state.auto) game.clock = Math.min(game.schedule.finish, game.clock + dt);
    if (game.clock >= game.schedule.finish) state.auto = false;
    game.followSchedule(state.time);
    const target = game.target(), goal = game.player, from = hotel.shown ?? goal, ease = calm ? 1 : 1 - Math.exp(-dt * 11);
    hotel.shown = game.player = { x: from.x + (goal.x - from.x) * ease, y: from.y + (goal.y - from.y) * ease };
    const near = Math.hypot(goal.x - game.player.x, goal.y - game.player.y) < 24;
    game.onTarget = target >= 0 && near;
    game.beamStrength = game.onTarget ? 1 : 0;
    if (target >= 0) { const g = game.ghostPosition(target), d = Math.hypot(g.x - game.player.x, g.y - game.player.y) || 1; game.facing = { x: (g.x - game.player.x) / d, y: (g.y - game.player.y) / d }; }
    hotel.draw(game, { time: state.time, walking: !near, still: true });
  }
  refresh();
  requestAnimationFrame(frame);
}

reset();
fillEditor();
requestAnimationFrame(frame);
