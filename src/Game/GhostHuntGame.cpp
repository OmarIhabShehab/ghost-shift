#include "Game/GhostHuntGame.h"
#include <algorithm>
#include <stdexcept>
#include "Process/ProcessValidator.h"
#include "Scheduling/SchedulingManager.h"

void GhostHuntGame::start(const std::vector<Process>& data, Algorithm algorithm, int stage, bool hard) {
    auto error = ProcessValidator::validate(data);
    if (!error.empty()) throw std::invalid_argument(error);
    *this = GhostHuntGame{};
    processes_ = data;
    schedule_ = SchedulingManager::simulate(processes_, algorithm);
    level_ = std::clamp(stage, 0, 4);
    challenge_ = hard;
    difficulty_ = level_;
    deadline_ = 165 + level_ * 30 - (hard ? 30 : 0);
    randomState_ = 2026 + level_;
    shootCooldown_.resize(processes_.size());
    spawned_.resize(processes_.size());
    clearedFlags_.resize(processes_.size());
    for (std::size_t i = 0; i < processes_.size(); ++i) shootCooldown_[i] = 2.8 + i * .25;
    buildHotel();
    hint_ = "FOLLOW THE GOLD MARKER. HOLD E TO AUTO-AIM YOUR BEAM.";
}

void GhostHuntGame::update(const PlayerInput& input, double dt) {
    events_.clear();
    if (state_ != GameState::Playing) return;
    dt = std::clamp(dt, 0.0, .05);
    elapsed_ += dt;
    dashCooldown_ = std::max(0.0, dashCooldown_ - dt);
    dashTime_ = std::max(0.0, dashTime_ - dt);
    invulnerable_ = std::max(0.0, invulnerable_ - dt);
    shake_ = std::max(0.0, shake_ - dt * 27);
    pulseCooldown_ = std::max(0.0, pulseCooldown_ - dt);
    pulseFlash_ = std::max(0.0, pulseFlash_ - dt);

    if (input.pulse && pulseCooldown_ <= 0 && battery_ >= 25) {
        battery_ -= 25;
        pulseCooldown_ = 8;
        pulseFlash_ = .5;
        burst(player_, 1, 50);
        events_.push_back(GameEvent::Pulse);
        bullets_.erase(std::remove_if(bullets_.begin(), bullets_.end(),
                                      [&](const Bullet& b) { return (b.position - player_).length() < 205; }),
                       bullets_.end());
    }

    Vec2 direction{double(input.right) - input.left, double(input.down) - input.up};
    if (input.dash && dashCooldown_ <= 0 && direction.length() > 0) {
        dashTime_ = .17;
        dashCooldown_ = 1.35;
        burst(player_, 1, 9);
        events_.push_back(GameEvent::Dash);
    }
    if (direction.length() > 0) move(direction.normalized() * (dt * (dashTime_ > 0 ? 760 : 225)));

    // The target is chosen before the CPU clock moves this frame.
    int current = target();
    Vec2 targetPos = current >= 0 ? ghostPosition(current) : player_ + facing_;
    aimBeam(input, current, targetPos);
    if (firing_) battery_ = std::max(0.0, battery_ - dt * 11);
    else battery_ = std::min(100.0, battery_ + dt * 14);
    beamStrength_ += (double(firing_) - beamStrength_) * std::min(1.0, dt * 15);
    advanceCpuClock(dt, current, targetPos);

    updateGhosts(dt);
    updateBullets(dt);
    for (int i = 0; i < int(hazards_.size()); ++i)
        if (hazardPhase(i) == 2 && (hazards_[i].position - player_).length() < hazards_[i].radius + 7)
            hurt(challenge_ ? 16 : 12);
    updatePickupsAndParticles(dt);

    if (health_ <= 0 || elapsed_ >= deadline_) {
        state_ = GameState::Lost;
        events_.push_back(GameEvent::Lose);
    } else if (captured_ == int(processes_.size())) {
        state_ = GameState::Won;
        events_.push_back(GameEvent::Win);
    }
    updateHint(current);
}

int GhostHuntGame::target() const { return schedule_.activeAt(clock_); }

bool GhostHuntGame::arrived(int i) const { return clock_ + 1e-8 >= processes_[i].arrival; }

bool GhostHuntGame::cleared(int i) const { return clock_ + 1e-8 >= schedule_.metrics(i).completion; }

double GhostHuntGame::fear(int i) const { return std::min(100.0, schedule_.waitingAt(i, processes_[i], clock_) * 6); }

double GhostHuntGame::reputation() const {
    double sum = 0;
    for (int i = 0; i < int(processes_.size()); ++i) sum += fear(i);
    return 100 - sum / processes_.size();
}

int GhostHuntGame::score() const {
    return std::max(0, int(captured_ * 250 + health_ * 10 + std::max(0.0, deadline_ - elapsed_) * 3 + reputation() * 5));
}

Vec2 GhostHuntGame::roomCenter(int room) { return {230 + (room % 3) * 410.0, room < 3 ? 260.0 : 565.0}; }

Vec2 GhostHuntGame::ghostPosition(int i) const {
    auto center = roomCenter(i % 6);
    double phase = i * 1.73;
    return center + Vec2{std::sin(elapsed_ * .83 + phase) * 51, std::cos(elapsed_ * .69 + phase) * 29 + (i >= 6 ? 23 : -6)};
}

bool GhostHuntGame::lineOfSight(Vec2 from, Vec2 to) const {
    Vec2 d = to - from;
    int steps = std::max(1, int(d.length() / 5));
    for (int n = 1; n < steps; ++n) {
        auto p = from + d * (double(n) / steps);
        for (const auto& b : walls_)
            if (b.contains(p)) return false;
    }
    return true;
}

int GhostHuntGame::hazardPhase(int i) const {
    double phase = std::fmod(elapsed_ + hazards_.at(i).phase, 6.5);
    return phase < 3.8 ? 0 : (phase < 4.8 ? 1 : 2);
}

void GhostHuntGame::recountCaptured() {
    captured_ = 0;
    for (int i = 0; i < int(processes_.size()); ++i)
        if (cleared(i)) ++captured_;
}

void GhostHuntGame::followScheduleForDemo(double sceneryTime) {
    elapsed_ = sceneryTime;
    recountCaptured();
    int t = target();
    if (t >= 0) player_ = ghostPosition(t) + Vec2{0, 65};
}

double GhostHuntGame::random() {
    randomState_ = randomState_ * 1664525u + 1013904223u;
    return double(randomState_ >> 8) / 16777216;
}

// Six rooms with a wide doorway onto the central corridor, furnished per floor.
void GhostHuntGame::buildHotel() {
    for (int room = 0; room < 6; ++room) {
        double x = 70 + (room % 3) * 410.0, y = room < 3 ? 155 : 465;
        walls_.push_back({x, y, 10, 205});
        walls_.push_back({x + 310, y, 10, 205});
        double door = level_ == 1 ? ((room % 2) ? 125 : 195) : 160;
        if (room < 3) {
            walls_.push_back({x, y, 320, 10});
            walls_.push_back({x, y + 195, door - 50, 10});
            walls_.push_back({x + door + 50, y + 195, 270 - door, 10});
        } else {
            walls_.push_back({x, y + 195, 320, 10});
            walls_.push_back({x, y, door - 50, 10});
            walls_.push_back({x + door + 50, y, 270 - door, 10});
        }
        auto add = [&](Box b, Furnishing kind) { furniture_.push_back({b, kind}); };
        if (level_ == 1) {
            add({x + 23, y + 31, 54, 108}, Furnishing::Books);
            add({x + 262, y + 31, 34, 120}, Furnishing::Books);
        } else if (level_ == 2) {
            add({x + 26, y + 34, 58, 81}, Furnishing::Boiler);
            add({x + 260, y + 34, 32, 70}, Furnishing::Boiler);
        } else if (level_ == 3) {
            add({x + 40, y + 55, 37, 48}, Furnishing::Pillar);
            add({x + 250, y + 55, 37, 48}, Furnishing::Pillar);
        } else {
            add({x + 23, y + 33, 58, 83}, room % 3 == 0 ? Furnishing::Sofa : Furnishing::Bed);
            add({x + 260, y + 30, 32, 49}, Furnishing::Desk);
        }
    }
    architecture_ = walls_;
    for (const auto& f : furniture_) walls_.push_back(f.box);
    if (level_ >= 2) {
        hazards_.push_back({{435, 414}, 28, 0});
        hazards_.push_back({{845, 414}, 28, 2.8});
    }
    if (level_ == 4) hazards_.push_back({{640, 610}, 27, 1.4});
}

bool GhostHuntGame::blocked(Vec2 p) const {
    if (p.x < 53 || p.x > 1227 || p.y < 137 || p.y > 692) return true;
    for (const auto& b : walls_) {
        double dx = p.x - std::clamp(p.x, b.x, b.x + b.w), dy = p.y - std::clamp(p.y, b.y, b.y + b.h);
        if (dx * dx + dy * dy < 12 * 12) return true;
    }
    return false;
}

// Moves in small steps and slides along walls.
void GhostHuntGame::move(Vec2 d) {
    int steps = std::max(1, int(std::ceil(d.length() / 4)));
    d = d * (1.0 / steps);
    for (int i = 0; i < steps; ++i) {
        Vec2 p = player_ + Vec2{d.x, 0};
        if (!blocked(p)) player_ = p;
        p = player_ + Vec2{0, d.y};
        if (!blocked(p)) player_ = p;
    }
}

void GhostHuntGame::burst(Vec2 p, int kind, int count) {
    for (int i = 0; i < count; ++i) {
        double angle = random() * 6.2831853, speed = 20 + random() * 125, life = .3 + random() * .7;
        particles_.push_back({p, {std::cos(angle) * speed, std::sin(angle) * speed}, life, life, kind});
    }
}

void GhostHuntGame::hurt(double damage) {
    if (invulnerable_ > 0 || dashTime_ > 0) return;
    health_ = std::max(0.0, health_ - damage);
    ++hitsTaken_;
    invulnerable_ = .85;
    shake_ = 8;
    burst(player_, 2, 14);
    events_.push_back(GameEvent::Hurt);
}

void GhostHuntGame::aimBeam(const PlayerInput& input, int current, Vec2 targetPos) {
    facing_ = ((input.autoAim && current >= 0 ? targetPos : input.aim) - player_).normalized();
    firing_ = input.channel && battery_ > 1;
    onTarget_ = false;
    if (firing_ && current >= 0) {
        Vec2 to = targetPos - player_;
        double distance = to.length();
        double dot = distance > 0 ? (to.x * facing_.x + to.y * facing_.y) / distance : 1;
        onTarget_ = distance < 225 && dot > .93 && lineOfSight(player_, targetPos);
    }
}

// End of the Gantt segment that contains the CPU clock.
double GhostHuntGame::segmentBoundary() const {
    for (const auto& seg : schedule_.timeline())
        if (clock_ >= seg.start && clock_ < seg.end) return seg.end;
    return schedule_.finish();
}

// Travel takes real time but never counts as CPU work.
// CPU service advances only while the scheduled ghost is actually being captured.
void GhostHuntGame::advanceCpuClock(double dt, int current, Vec2 targetPos) {
    if (current < 0 && clock_ < schedule_.finish()) {
        clock_ = std::min(segmentBoundary(), clock_ + dt * 2);
    } else if (onTarget_) {
        clock_ = std::min(segmentBoundary(), clock_ + dt * 1.8);
        if (random() < .5) burst(targetPos, 0, 1);
    }
    int newTarget = target();
    if (current >= 0 && newTarget >= 0 && current != newTarget && !cleared(current)) {
        ++preemptions_;
        events_.push_back(GameEvent::Preempt);
    }
}

void GhostHuntGame::updateGhosts(double dt) {
    for (int i = 0; i < int(processes_.size()); ++i) {
        if (arrived(i) && !spawned_[i]) {
            spawned_[i] = true;
            burst(ghostPosition(i), 0, 20);
            events_.push_back(GameEvent::Spawn);
        }
        if (cleared(i) && !clearedFlags_[i]) {
            clearedFlags_[i] = true;
            ++captured_;
            burst(ghostPosition(i), 0, 42);
            pickups_.push_back({ghostPosition(i), captured_ % 3 == 0 ? 1 : 0, 25});
            events_.push_back(GameEvent::Capture);
        }
        if (!arrived(i) || cleared(i)) continue;

        Vec2 pos = ghostPosition(i);
        shootCooldown_[i] -= dt;
        if (shootCooldown_[i] <= 0) {
            shootCooldown_[i] = 3.7 - difficulty_ * .35 - (challenge_ ? .4 : 0) + random() * .6;
            Vec2 aim = (player_ - pos).normalized();
            double velocity = 140 + difficulty_ * 20 + (challenge_ ? 35 : 0);
            int spread = (difficulty_ >= 1 && i % 3 == 1) ? 1 : 0;
            if (difficulty_ == 4 && i == 5) spread = 2;
            for (int fan = -spread; fan <= spread; ++fan) {
                double angle = fan * .22;
                Vec2 direction{aim.x * std::cos(angle) - aim.y * std::sin(angle),
                               aim.x * std::sin(angle) + aim.y * std::cos(angle)};
                bullets_.push_back({pos, direction * velocity, 5});
            }
        }
        if ((pos - player_).length() < 29) hurt(8);
    }
}

void GhostHuntGame::updateBullets(double dt) {
    for (auto& bullet : bullets_) {
        bullet.position = bullet.position + bullet.velocity * dt;
        bullet.life -= dt;
        for (const auto& b : walls_)
            if (b.contains(bullet.position)) bullet.life = 0;
        if ((bullet.position - player_).length() < 18 && bullet.life > 0) {
            hurt(challenge_ ? 15 : 11);
            bullet.life = 0;
        }
    }
    bullets_.erase(std::remove_if(bullets_.begin(), bullets_.end(), [](const Bullet& b) { return b.life <= 0; }),
                   bullets_.end());
}

void GhostHuntGame::updatePickupsAndParticles(double dt) {
    for (auto& pickup : pickups_) {
        pickup.life -= dt;
        if ((pickup.position - player_).length() < 30) {
            if (pickup.kind == 0) battery_ = std::min(100.0, battery_ + 40);
            else health_ = std::min(100.0, health_ + 25);
            pickup.life = 0;
            burst(pickup.position, 1, 12);
            events_.push_back(GameEvent::Pickup);
        }
    }
    pickups_.erase(std::remove_if(pickups_.begin(), pickups_.end(), [](const Pickup& p) { return p.life <= 0; }),
                   pickups_.end());
    for (auto& p : particles_) {
        p.position = p.position + p.velocity * dt;
        p.velocity = p.velocity * (1 - dt * 2);
        p.life -= dt;
    }
    particles_.erase(std::remove_if(particles_.begin(), particles_.end(), [](const Particle& p) { return p.life <= 0; }),
                     particles_.end());
}

void GhostHuntGame::updateHint(int current) {
    if (battery_ < 2) hint_ = "BATTERY EMPTY. RELEASE THE BEAM TO RECHARGE.";
    else if (current < 0) hint_ = "NO GHOST READY. THE DISPATCH CLOCK IS ADVANCING.";
    else if (firing_ && !onTarget_) hint_ = "GET CLOSER. THE BEAM CANNOT PASS THROUGH WALLS.";
    else if (onTarget_) hint_ = "CAPTURING! KEEP YOUR BEAM ON THE MARKED GHOST.";
    else hint_ = "FOLLOW THE GOLD MARKER. HOLD E TO AUTO-AIM YOUR BEAM.";
}
