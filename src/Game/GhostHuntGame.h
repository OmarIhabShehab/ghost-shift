#pragma once
#include <string>
#include <vector>
#include "Game/GameTypes.h"
#include "Process/Process.h"
#include "Scheduling/Algorithm.h"
#include "Scheduling/Schedule.h"

class SelfTest;

// One shift of the ghost-hunting game (rules only, no drawing).
// Two clocks run here: `elapsed` is real shift time, `clock` is simulated CPU time.
// CPU time only advances while the scheduled ghost is being captured (or while the CPU is idle).
class GhostHuntGame {
public:
    void start(const std::vector<Process>& data, Algorithm algorithm, int stage = 0, bool hard = false);
    void update(const PlayerInput& input, double dt);

    // Scheduling view of the shift
    int target() const;
    bool arrived(int index) const;
    bool cleared(int index) const;
    double fear(int index) const;
    double reputation() const;
    int score() const;

    // World queries
    static Vec2 roomCenter(int room);
    Vec2 ghostPosition(int index) const;
    bool lineOfSight(Vec2 from, Vec2 to) const;
    int hazardPhase(int index) const;   // 0 = safe, 1 = warning, 2 = dangerous

    // Read-only state for the renderer
    const std::vector<Process>& processes() const { return processes_; }
    const Schedule& schedule() const { return schedule_; }
    const std::vector<Box>& architecture() const { return architecture_; }
    const std::vector<Furniture>& furniture() const { return furniture_; }
    const std::vector<Hazard>& hazards() const { return hazards_; }
    const std::vector<Bullet>& bullets() const { return bullets_; }
    const std::vector<Particle>& particles() const { return particles_; }
    const std::vector<Pickup>& pickups() const { return pickups_; }
    const std::vector<GameEvent>& events() const { return events_; }
    Vec2 player() const { return player_; }
    Vec2 facing() const { return facing_; }
    GameState state() const { return state_; }
    double clock() const { return clock_; }
    double elapsed() const { return elapsed_; }
    double deadline() const { return deadline_; }
    double health() const { return health_; }
    double battery() const { return battery_; }
    double dashTime() const { return dashTime_; }
    double invulnerable() const { return invulnerable_; }
    double shake() const { return shake_; }
    double beamStrength() const { return beamStrength_; }
    double pulseCooldown() const { return pulseCooldown_; }
    double pulseFlash() const { return pulseFlash_; }
    int level() const { return level_; }
    int captured() const { return captured_; }
    int hitsTaken() const { return hitsTaken_; }
    int preemptions() const { return preemptions_; }
    bool onTarget() const { return onTarget_; }
    const std::string& hint() const { return hint_; }

    // Used by the demonstration mode and the preview renderer
    void setCpuClock(double clock) { clock_ = clock; }
    void setElapsed(double elapsed) { elapsed_ = elapsed; }
    void setPlayerPosition(Vec2 position) { player_ = position; }
    void setHealth(double health) { health_ = health; }
    void setState(GameState state) { state_ = state; }
    void recountCaptured();
    // Demonstration frame: time is frozen, the hunter stands next to the current target.
    void followScheduleForDemo(double sceneryTime);

private:
    friend class SelfTest;

    std::vector<Process> processes_;
    Schedule schedule_;
    std::vector<Box> walls_;          // everything solid (architecture + furniture)
    std::vector<Box> architecture_;   // room walls only, for drawing
    std::vector<Furniture> furniture_;
    std::vector<Hazard> hazards_;
    std::vector<Bullet> bullets_;
    std::vector<Particle> particles_;
    std::vector<Pickup> pickups_;
    std::vector<GameEvent> events_;
    Vec2 player_{640, 415}, facing_{0, -1};
    GameState state_ = GameState::Playing;
    double clock_ = 0, elapsed_ = 0, deadline_ = 150, health_ = 100, battery_ = 100;
    double dashCooldown_ = 0, dashTime_ = 0, invulnerable_ = 0, shake_ = 0;
    double beamStrength_ = 0;
    double pulseCooldown_ = 0, pulseFlash_ = 0;
    int level_ = 0;
    bool challenge_ = false;
    int captured_ = 0, hitsTaken_ = 0, preemptions_ = 0;
    bool firing_ = false, onTarget_ = false;
    std::string hint_;
    std::vector<double> shootCooldown_;
    std::vector<bool> spawned_, clearedFlags_;
    unsigned randomState_ = 2026;
    int difficulty_ = 0;

    double random();
    void buildHotel();
    bool blocked(Vec2 p) const;
    void move(Vec2 displacement);
    void burst(Vec2 position, int kind, int count);
    void hurt(double damage);
    void aimBeam(const PlayerInput& input, int current, Vec2 targetPos);
    double segmentBoundary() const;
    void advanceCpuClock(double dt, int current, Vec2 targetPos);
    void updateGhosts(double dt);
    void updateBullets(double dt);
    void updatePickupsAndParticles(double dt);
    void updateHint(int current);
};
