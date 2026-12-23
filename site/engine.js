// The scheduling core and the game rules, ported from the C++ in src/Scheduling, src/Process and src/Game.
// No drawing and no page access here, so the tests can run this file in Node.

// ---------- scheduling ----------

export const POLICIES = [
  { name: "FCFS", full: "First come, first served", preemptive: false,
    rule: "Earliest arrival first. Each ghost runs until it is finished.", value: (p) => p.arrival },
  { name: "SJF", full: "Shortest job first", preemptive: false,
    rule: "Shortest burst first. A running ghost is never interrupted.", value: (p) => p.burst },
  { name: "SRTF", full: "Shortest remaining time first", preemptive: true,
    rule: "Least remaining work first. A shorter arrival takes the CPU.", value: (p, remaining) => remaining },
  { name: "Priority", full: "Most urgent first", preemptive: false,
    rule: "Smallest priority number first, 1 is the most urgent. No interruptions.", value: (p) => p.priority },
];

export const FLOORS = [
  { name: "The Lobby", processes: [[1, 0, 7, 3], [2, 1, 3, 2], [3, 3, 2, 1], [4, 5, 4, 4]] },
  { name: "The Archive", processes: [[1, 0, 8, 3], [2, 1, 4, 2], [3, 2, 2, 4], [4, 3, 1, 1], [5, 8, 3, 2], [6, 12, 2, 1]] },
  { name: "The Boiler Room", processes: [[1, 0, 9, 4], [2, 2, 5, 3], [3, 3, 3, 2], [4, 4, 2, 1], [5, 6, 4, 2], [6, 9, 6, 1]] },
  { name: "The Ballroom", processes: [[1, 0, 7, 3], [2, 0, 7, 2], [3, 2, 3, 2], [4, 3, 3, 1], [5, 5, 5, 4], [6, 8, 2, 1], [7, 11, 4, 2], [8, 15, 2, 3]] },
  { name: "The Landlord", processes: [[1, 0, 8, 4], [2, 1, 4, 3], [3, 2, 2, 2], [4, 4, 5, 2], [5, 7, 3, 3], [6, 10, 12, 1], [7, 12, 2, 2], [8, 16, 3, 1]] },
].map((f) => ({ ...f, processes: f.processes.map(([id, arrival, burst, priority]) => ({ id, arrival, burst, priority })) }));

const whole = (n, low, high) => Number.isInteger(n) && n >= low && n <= high;

// Returns a message, or an empty string when the workload is valid.
export function validate(processes) {
  if (!processes.length) return "Add at least one ghost.";
  if (processes.length > 12) return "The hotel holds up to 12 ghosts.";
  const ids = new Set();
  let total = 0;
  for (const p of processes) {
    if (!whole(p.id, 1, 9999)) return "Ghost IDs must be whole numbers from 1 to 9999.";
    if (ids.has(p.id)) return "Each ghost needs a unique ID.";
    ids.add(p.id);
    if (!whole(p.arrival, 0, 2000)) return "Arrival must be a whole number from 0 to 2000.";
    if (!whole(p.burst, 1, 500)) return "Burst must be a whole number from 1 to 500.";
    if (!whole(p.priority, 1, 9999)) return "Priority must be a whole number from 1 to 9999.";
    total += p.burst;
  }
  return total > 3000 ? "Total burst time must not exceed 3000 units." : "";
}

// Smaller key wins: the policy's value, then the earlier arrival, then the smaller ID.
function compare(policy, a, remainingA, b, remainingB) {
  return POLICIES[policy].value(a, remainingA) - POLICIES[policy].value(b, remainingB) || a.arrival - b.arrival || a.id - b.id;
}

// Runs one policy on one workload, one time unit at a time.
export function simulate(processes, policy) {
  const error = validate(processes);
  if (error) throw new Error(error);
  const remaining = processes.map((p) => p.burst);
  const metrics = processes.map(() => ({ firstStart: -1, completion: 0, turnaround: 0, waiting: 0, response: 0 }));
  const timeline = [];
  let time = 0, current = -1, finished = 0;
  while (finished < processes.length) {
    if (current < 0 || POLICIES[policy].preemptive) {
      current = -1;
      processes.forEach((p, i) => {
        if (p.arrival > time || remaining[i] === 0) return;
        if (current < 0 || compare(policy, p, remaining[i], processes[current], remaining[current]) < 0) current = i;
      });
    }
    const last = timeline[timeline.length - 1];
    if (last && last.process === current) last.end = time + 1;
    else timeline.push({ process: current, start: time, end: time + 1 });
    if (current >= 0) {
      const m = metrics[current];
      if (m.firstStart < 0) m.firstStart = time;
      if (--remaining[current] === 0) {
        m.completion = time + 1;
        finished++;
        current = -1;
      }
    }
    time++;
  }
  processes.forEach((p, i) => {
    const m = metrics[i];
    m.turnaround = m.completion - p.arrival;
    m.waiting = m.turnaround - p.burst;
    m.response = m.firstStart - p.arrival;
  });
  const mean = (key) => metrics.reduce((sum, m) => sum + m[key], 0) / processes.length;
  return { policy, timeline, metrics, averageWaiting: mean("waiting"), averageTurnaround: mean("turnaround"), finish: time };
}

// Index of the process on the CPU at `time`, or -1 when it is idle.
export function activeAt(schedule, time) {
  for (const s of schedule.timeline) if (time >= s.start && time < s.end) return s.process;
  return -1;
}

// CPU time a process has received up to `time`.
export function executedAt(schedule, process, time) {
  let sum = 0;
  for (const s of schedule.timeline) if (s.process === process) sum += Math.max(0, Math.min(time, s.end) - s.start);
  return sum;
}

export function waitingAt(schedule, process, data, time) {
  return Math.max(0, Math.min(time, schedule.metrics[process].completion) - data.arrival - executedAt(schedule, process, time));
}

export const short = (n) => n.toFixed(Math.abs(n - Math.round(n)) < 1e-7 ? 0 : 1);

// Why the CPU is where it is: the ready queue in order, the reason, and the last three events.
export function explain(processes, schedule, time) {
  const g = (i) => "G" + processes[i].id;
  const left = (i, at = time) => processes[i].burst - executedAt(schedule, i, at);
  const { policy, metrics, timeline, finish } = schedule;
  const current = activeAt(schedule, time);
  const ready = [];
  let nextArrival = -1;
  processes.forEach((p, i) => {
    if (p.arrival <= time && metrics[i].completion > time) ready.push(i);
    const n = processes[nextArrival];
    if (p.arrival > time && (!n || p.arrival < n.arrival || (p.arrival === n.arrival && p.id < n.id))) nextArrival = i;
  });
  ready.sort((a, b) => compare(policy, processes[a], left(a), processes[b], left(b)));
  if (current >= 0 && !POLICIES[policy].preemptive) ready.unshift(...ready.splice(ready.indexOf(current), 1));

  let reason;
  if (current < 0) {
    reason = time >= finish ? "All processes completed." : "CPU idle: no arrived process is ready.";
  } else if (policy === 0) {
    reason = `${g(current)} was first in arrival order (AT=${processes[current].arrival}). It runs to completion.`;
  } else if (policy === 1) {
    reason = `${g(current)} was selected with BT=${processes[current].burst}. A running job cannot be interrupted.`;
  } else if (policy === 2) {
    const mine = left(current);
    reason = `${g(current)} has the least remaining work: ${short(mine)} units.`;
    if (ready.length > 1) {
      const other = left(ready[1]);
      reason = Math.abs(other - mine) < 1e-7
        ? `Equal remaining time: ${g(current)} wins by arrival, then ID.`
        : `${g(current)}: ${short(mine)} left < ${g(ready[1])}: ${short(other)} left. Choose the shorter remainder.`;
    }
  } else {
    reason = ready.some((i) => processes[i].priority < processes[current].priority)
      ? `${g(current)} keeps the CPU. Higher-priority arrivals must wait: no preemption.`
      : `${g(current)} selected with P=${processes[current].priority}. The smallest priority number wins.`;
  }

  const events = [];
  processes.forEach((p, i) => { if (p.arrival <= time) events.push([p.arrival, `t=${p.arrival}  ARRIVE ${g(i)}`]); });
  let previous = -1;
  for (const s of timeline) {
    if (s.start > time) break;
    if (s.process < 0) {
      events.push([s.start + 0.01, `t=${s.start}  IDLE`]);
    } else if (previous >= 0 && metrics[previous].completion > s.start) {
      events.push([s.start + 0.01, `t=${s.start}  PREEMPT ${g(previous)} (${short(left(previous, s.start))}) -> ${g(s.process)} (${short(left(s.process, s.start))})`]);
    } else {
      events.push([s.start + 0.01, `t=${s.start}  RUN ${g(s.process)}`]);
    }
    previous = s.process;
  }
  processes.forEach((p, i) => {
    if (metrics[i].completion <= time) events.push([metrics[i].completion - 0.01, `t=${metrics[i].completion}  DONE ${g(i)}`]);
  });
  events.sort((a, b) => a[0] - b[0]);
  return { current, ready, nextArrival, reason, history: events.slice(-3).map((e) => e[1]) };
}

// ---------- game rules ----------

const clamp = (n, low, high) => Math.max(low, Math.min(high, n));
const add = (a, b) => ({ x: a.x + b.x, y: a.y + b.y });
const sub = (a, b) => ({ x: a.x - b.x, y: a.y - b.y });
const scale = (a, n) => ({ x: a.x * n, y: a.y * n });
const size = (a) => Math.sqrt(a.x * a.x + a.y * a.y);
const unit = (a) => { const n = size(a); return n > 0.0001 ? scale(a, 1 / n) : { x: 0, y: -1 }; };
const contains = (b, p) => p.x > b.x && p.x < b.x + b.w && p.y > b.y && p.y < b.y + b.h;

export const roomCenter = (room) => ({ x: 230 + (room % 3) * 410, y: room < 3 ? 260 : 565 });
export const NO_INPUT = { up: false, down: false, left: false, right: false, dash: false, pulse: false, channel: false, autoAim: false, aim: { x: 0, y: 0 } };

// One shift. `elapsed` is real time and `clock` is CPU time: the CPU clock only moves while the
// scheduled ghost is being captured, or while the CPU is idle.
export class GhostHuntGame {
  constructor(processes, policy, level = 0, hard = false) {
    this.processes = processes;
    this.schedule = simulate(processes, policy);
    this.level = clamp(level, 0, 4);
    this.hard = hard;
    this.deadline = 165 + this.level * 30 - (hard ? 30 : 0);
    this.seed = 2026 + this.level;
    this.shootCooldown = processes.map((_, i) => 2.8 + i * 0.25);
    this.spawned = processes.map(() => false);
    this.clearedFlags = processes.map(() => false);
    this.player = { x: 640, y: 415 };
    this.facing = { x: 0, y: -1 };
    this.state = "playing";
    this.clock = this.elapsed = this.captured = this.hitsTaken = this.preemptions = 0;
    this.health = this.battery = 100;
    this.dashCooldown = this.dashTime = this.invulnerable = this.shake = this.beamStrength = 0;
    this.pulseCooldown = this.pulseFlash = 0;
    this.firing = this.onTarget = false;
    this.bullets = [];
    this.particles = [];
    this.pickups = [];
    this.events = [];
    this.buildHotel();
    this.hint = "Follow the gold marker. Hold E to aim and fire the beam.";
  }

  update(input, dt) {
    this.events = [];
    if (this.state !== "playing") return;
    dt = clamp(dt, 0, 0.05);
    this.elapsed += dt;
    this.dashCooldown = Math.max(0, this.dashCooldown - dt);
    this.dashTime = Math.max(0, this.dashTime - dt);
    this.invulnerable = Math.max(0, this.invulnerable - dt);
    this.shake = Math.max(0, this.shake - dt * 27);
    this.pulseCooldown = Math.max(0, this.pulseCooldown - dt);
    this.pulseFlash = Math.max(0, this.pulseFlash - dt);

    if (input.pulse && this.pulseCooldown <= 0 && this.battery >= 25) {
      this.battery -= 25;
      this.pulseCooldown = 8;
      this.pulseFlash = 0.5;
      this.burst(this.player, 1, 50);
      this.events.push("pulse");
      this.bullets = this.bullets.filter((b) => size(sub(b.position, this.player)) >= 205);
    }

    const direction = { x: input.right - input.left, y: input.down - input.up };
    const walking = size(direction) > 0;
    if (input.dash && this.dashCooldown <= 0 && walking) {
      this.dashTime = 0.17;
      this.dashCooldown = 1.35;
      this.burst(this.player, 1, 9);
      this.events.push("dash");
    }
    if (walking) this.move(scale(unit(direction), dt * (this.dashTime > 0 ? 760 : 225)));

    const current = this.target();   // chosen before the CPU clock moves this frame
    const targetPos = current >= 0 ? this.ghostPosition(current) : add(this.player, this.facing);
    this.aimBeam(input, current, targetPos);
    this.battery = this.firing ? Math.max(0, this.battery - dt * 11) : Math.min(100, this.battery + dt * 14);
    this.beamStrength += (Number(this.firing) - this.beamStrength) * Math.min(1, dt * 15);
    this.advanceCpuClock(dt, current, targetPos);

    this.updateGhosts(dt);
    this.updateBullets(dt);
    this.hazards.forEach((h, i) => {
      if (this.hazardPhase(i) === 2 && size(sub(h.position, this.player)) < h.radius + 7) this.hurt(this.hard ? 16 : 12);
    });
    this.updatePickupsAndParticles(dt);

    if (this.health <= 0 || this.elapsed >= this.deadline) {
      this.state = "lost";
    } else if (this.captured === this.processes.length) {
      this.state = "won";
    }
    this.updateHint(current);
  }

  target() { return activeAt(this.schedule, this.clock); }
  arrived(i) { return this.clock + 1e-8 >= this.processes[i].arrival; }
  cleared(i) { return this.clock + 1e-8 >= this.schedule.metrics[i].completion; }
  fear(i) { return Math.min(100, waitingAt(this.schedule, i, this.processes[i], this.clock) * 6); }
  reputation() { return 100 - this.processes.reduce((sum, _, i) => sum + this.fear(i), 0) / this.processes.length; }

  score() {
    return Math.max(0, Math.trunc(this.captured * 250 + this.health * 10 + Math.max(0, this.deadline - this.elapsed) * 3 + this.reputation() * 5));
  }

  ghostPosition(i) {
    const phase = i * 1.73;
    return add(roomCenter(i % 6), {
      x: Math.sin(this.elapsed * 0.83 + phase) * 51,
      y: Math.cos(this.elapsed * 0.69 + phase) * 29 + (i >= 6 ? 23 : -6),
    });
  }

  lineOfSight(from, to) {
    const d = sub(to, from), steps = Math.max(1, Math.trunc(size(d) / 5));
    for (let n = 1; n < steps; n++) {
      const p = add(from, scale(d, n / steps));
      if (this.walls.some((b) => contains(b, p))) return false;
    }
    return true;
  }

  // 0 = safe, 1 = warning, 2 = dangerous
  hazardPhase(i) {
    const phase = (this.elapsed + this.hazards[i].phase) % 6.5;
    return phase < 3.8 ? 0 : phase < 4.8 ? 1 : 2;
  }

  // Step-through mode: time is frozen and the hunter stands next to the running ghost.
  followSchedule(sceneryTime) {
    this.elapsed = sceneryTime;
    this.captured = this.processes.filter((_, i) => this.cleared(i)).length;
    const t = this.target();
    if (t >= 0) this.player = add(this.ghostPosition(t), { x: 0, y: 65 });
  }

  random() {
    this.seed = (Math.imul(this.seed, 1664525) + 1013904223) >>> 0;
    return (this.seed >>> 8) / 16777216;
  }

  // Six rooms with a wide doorway onto the central corridor, furnished per floor.
  buildHotel() {
    const level = this.level;
    this.walls = [];
    this.furniture = [];
    this.hazards = [];
    for (let room = 0; room < 6; room++) {
      const x = 70 + (room % 3) * 410, y = room < 3 ? 155 : 465;
      const wall = (wx, wy, w, h) => this.walls.push({ x: wx, y: wy, w, h });
      const place = (kind, fx, fy, w, h) => this.furniture.push({ kind, box: { x: fx, y: fy, w, h } });
      wall(x, y, 10, 205);
      wall(x + 310, y, 10, 205);
      const door = level === 1 ? (room % 2 ? 125 : 195) : 160;
      if (room < 3) {
        wall(x, y, 320, 10);
        wall(x, y + 195, door - 50, 10);
        wall(x + door + 50, y + 195, 270 - door, 10);
      } else {
        wall(x, y + 195, 320, 10);
        wall(x, y, door - 50, 10);
        wall(x + door + 50, y, 270 - door, 10);
      }
      if (level === 1) {
        place("books", x + 23, y + 31, 54, 108);
        place("books", x + 262, y + 31, 34, 120);
      } else if (level === 2) {
        place("boiler", x + 26, y + 34, 58, 81);
        place("boiler", x + 260, y + 34, 32, 70);
      } else if (level === 3) {
        place("pillar", x + 40, y + 55, 37, 48);
        place("pillar", x + 250, y + 55, 37, 48);
      } else {
        place(room % 3 === 0 ? "sofa" : "bed", x + 23, y + 33, 58, 83);
        place("desk", x + 260, y + 30, 32, 49);
      }
    }
    this.architecture = [...this.walls];
    this.furniture.forEach((f) => this.walls.push(f.box));
    const vent = (x, y, radius, phase) => this.hazards.push({ position: { x, y }, radius, phase });
    if (level >= 2) {
      vent(435, 414, 28, 0);
      vent(845, 414, 28, 2.8);
    }
    if (level === 4) vent(640, 610, 27, 1.4);
  }

  blocked(p) {
    if (p.x < 53 || p.x > 1227 || p.y < 137 || p.y > 692) return true;
    return this.walls.some((b) => {
      const dx = p.x - clamp(p.x, b.x, b.x + b.w), dy = p.y - clamp(p.y, b.y, b.y + b.h);
      return dx * dx + dy * dy < 12 * 12;
    });
  }

  // Moves in small steps and slides along walls.
  move(d) {
    const steps = Math.max(1, Math.ceil(size(d) / 4));
    d = scale(d, 1 / steps);
    for (let i = 0; i < steps; i++) {
      let p = add(this.player, { x: d.x, y: 0 });
      if (!this.blocked(p)) this.player = p;
      p = add(this.player, { x: 0, y: d.y });
      if (!this.blocked(p)) this.player = p;
    }
  }

  burst(position, kind, count) {
    for (let i = 0; i < count; i++) {
      const angle = this.random() * 6.2831853, speed = 20 + this.random() * 125, life = 0.3 + this.random() * 0.7;
      this.particles.push({ position, velocity: { x: Math.cos(angle) * speed, y: Math.sin(angle) * speed }, life, maxLife: life, kind });
    }
  }

  hurt(damage) {
    if (this.invulnerable > 0 || this.dashTime > 0) return;
    this.health = Math.max(0, this.health - damage);
    this.hitsTaken++;
    this.invulnerable = 0.85;
    this.shake = 8;
    this.burst(this.player, 2, 14);
    this.events.push("hurt");
  }

  aimBeam(input, current, targetPos) {
    this.facing = unit(sub(input.autoAim && current >= 0 ? targetPos : input.aim, this.player));
    this.firing = input.channel && this.battery > 1;
    this.onTarget = false;
    if (this.firing && current >= 0) {
      const to = sub(targetPos, this.player), distance = size(to);
      const dot = distance > 0 ? (to.x * this.facing.x + to.y * this.facing.y) / distance : 1;
      this.onTarget = distance < 225 && dot > 0.93 && this.lineOfSight(this.player, targetPos);
    }
  }

  // Travel takes real time but never counts as CPU work.
  advanceCpuClock(dt, current, targetPos) {
    const segment = this.schedule.timeline.find((s) => this.clock >= s.start && this.clock < s.end);
    const boundary = segment ? segment.end : this.schedule.finish;
    if (current < 0 && this.clock < this.schedule.finish) {
      this.clock = Math.min(boundary, this.clock + dt * 2);
    } else if (this.onTarget) {
      this.clock = Math.min(boundary, this.clock + dt * 1.8);
      if (this.random() < 0.5) this.burst(targetPos, 0, 1);
    }
    const next = this.target();
    if (current >= 0 && next >= 0 && current !== next && !this.cleared(current)) {
      this.preemptions++;
      this.events.push("preempt");
    }
  }

  updateGhosts(dt) {
    this.processes.forEach((_, i) => {
      if (this.arrived(i) && !this.spawned[i]) {
        this.spawned[i] = true;
        this.burst(this.ghostPosition(i), 0, 20);
      }
      if (this.cleared(i) && !this.clearedFlags[i]) {
        this.clearedFlags[i] = true;
        this.captured++;
        this.burst(this.ghostPosition(i), 0, 42);
        this.pickups.push({ position: this.ghostPosition(i), kind: this.captured % 3 === 0 ? 1 : 0, life: 25 });
        this.events.push("capture");
      }
      if (!this.arrived(i) || this.cleared(i)) return;

      const pos = this.ghostPosition(i);
      this.shootCooldown[i] -= dt;
      if (this.shootCooldown[i] <= 0) {
        this.shootCooldown[i] = 3.7 - this.level * 0.35 - (this.hard ? 0.4 : 0) + this.random() * 0.6;
        const aim = unit(sub(this.player, pos)), velocity = 140 + this.level * 20 + (this.hard ? 35 : 0);
        const spread = this.level === 4 && i === 5 ? 2 : this.level >= 1 && i % 3 === 1 ? 1 : 0;
        for (let fan = -spread; fan <= spread; fan++) {
          const c = Math.cos(fan * 0.22), s = Math.sin(fan * 0.22);
          this.bullets.push({ position: pos, velocity: scale({ x: aim.x * c - aim.y * s, y: aim.x * s + aim.y * c }, velocity), life: 5 });
        }
      }
      if (size(sub(pos, this.player)) < 29) this.hurt(8);
    });
  }

  updateBullets(dt) {
    for (const bullet of this.bullets) {
      bullet.position = add(bullet.position, scale(bullet.velocity, dt));
      bullet.life -= dt;
      if (this.walls.some((b) => contains(b, bullet.position))) bullet.life = 0;
      if (size(sub(bullet.position, this.player)) < 18 && bullet.life > 0) {
        this.hurt(this.hard ? 15 : 11);
        bullet.life = 0;
      }
    }
    this.bullets = this.bullets.filter((b) => b.life > 0);
  }

  updatePickupsAndParticles(dt) {
    for (const pickup of this.pickups) {
      pickup.life -= dt;
      if (size(sub(pickup.position, this.player)) < 30) {
        if (pickup.kind === 0) this.battery = Math.min(100, this.battery + 40);
        else this.health = Math.min(100, this.health + 25);
        pickup.life = 0;
        this.burst(pickup.position, 1, 12);
        this.events.push("pickup");
      }
    }
    this.pickups = this.pickups.filter((p) => p.life > 0);
    for (const p of this.particles) {
      p.position = add(p.position, scale(p.velocity, dt));
      p.velocity = scale(p.velocity, 1 - dt * 2);
      p.life -= dt;
    }
    this.particles = this.particles.filter((p) => p.life > 0);
  }

  updateHint(current) {
    if (this.battery < 2) this.hint = "Battery empty. Release the beam to recharge.";
    else if (current < 0) this.hint = "No ghost is ready. The CPU clock is moving on.";
    else if (this.firing && !this.onTarget) this.hint = "Get closer. The beam cannot pass through walls.";
    else if (this.onTarget) this.hint = "Capturing. Keep the beam on the marked ghost.";
    else this.hint = "Follow the gold marker. Hold E to aim and fire the beam.";
  }
}
