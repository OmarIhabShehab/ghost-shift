// The comparisons themselves. They use nothing from Node, so they also run in a browser.
import { explain, FLOORS, GhostHuntGame, simulate } from "../site/engine.js";

const unpack = (rows) => rows.map(([id, arrival, burst, priority]) => ({ id, arrival, burst, priority }));

function same(actual, expected, where) {
  const a = JSON.stringify(actual), b = JSON.stringify(expected);
  if (a !== b) throw new Error(`${where}\n  browser ${a}\n  C++     ${b}`);
}

function close(actual, expected, tolerance, where) {
  if (!(Math.abs(actual - expected) <= tolerance)) throw new Error(`${where}: browser ${actual}, C++ ${expected}`);
}

export function checkSchedules(cases) {
  let count = 0;
  [...cases.named, ...cases.random].forEach((c, n) => {
    const processes = unpack(c.processes);
    c.schedules.forEach((expected, policy) => {
      const s = simulate(processes, policy), where = `workload ${n}, policy ${policy}`;
      same(s.timeline.map((g) => [g.process, g.start, g.end]), expected.timeline, where);
      same(s.metrics.map((m) => m.response), expected.response, where);
      same(s.metrics.map((m) => m.waiting), expected.waiting, where);
      close(s.averageWaiting, expected.average[0], 1e-6, where);
      close(s.averageTurnaround, expected.average[1], 1e-6, where);
      count++;
    });
  });
  cases.named.slice(0, FLOORS.length).forEach((c, i) => same(FLOORS[i].processes, unpack(c.processes), `floor ${i + 1}`));
  return `${count} schedules`;
}

export function checkDecisions(cases) {
  let count = 0;
  cases.named.forEach((c, n) => {
    const processes = unpack(c.processes);
    c.decisions.forEach((lines, policy) => {
      const s = simulate(processes, policy);
      lines.forEach((expected, time) => {
        const d = explain(processes, s, time);
        same([d.ready.map((i) => i + " ").join("") + "| " + d.reason, ...d.history].join(" | "), expected, `workload ${n}, policy ${policy}, t=${time}`);
        count++;
      });
    });
  });
  return `${count} decisions`;
}

// Replays the recorded key presses and compares the state of the game once per second.
export function checkShifts(cases) {
  let count = 0;
  for (const c of cases.shifts) {
    const game = new GhostHuntGame(FLOORS[c.level].processes, c.policy, c.level, c.hard);
    const points = new Map(c.checkpoints.map((p) => [p[0], p.slice(1)]));
    let frame = 0;
    const compare = () => {
      const expected = points.get(frame);
      if (!expected) return;
      const where = `floor ${c.level + 1}, policy ${c.policy}, frame ${frame}`;
      const actual = [game.clock, game.player.x, game.player.y, game.health, game.battery, game.bullets.length, game.particles.length,
        game.captured, game.preemptions, game.hitsTaken, game.score()];
      actual.forEach((value, i) => close(value, expected[i], 1e-5, `${where}, value ${i}`));
      count++;
    };
    for (const [keys, frames] of c.inputs) {
      const bit = (n) => Boolean(keys >> n & 1);
      const input = { up: bit(0), down: bit(1), left: bit(2), right: bit(3), dash: bit(4), pulse: bit(5), channel: bit(6), autoAim: bit(6), aim: { x: 0, y: 0 } };
      for (let i = 0; i < frames; i++) {
        compare();
        game.update(input, 1 / 60);
        frame++;
      }
    }
    compare();
    same(game.state === "won", c.won, `floor ${c.level + 1}, policy ${c.policy}, result`);
  }
  return `${cases.shifts.length} shifts, ${count} checkpoints`;
}
