#pragma once
#include <cmath>

// Small value types shared by the game engine and the game renderer.

struct Vec2 {
    double x = 0, y = 0;
    Vec2 operator+(Vec2 b) const { return {x + b.x, y + b.y}; }
    Vec2 operator-(Vec2 b) const { return {x - b.x, y - b.y}; }
    Vec2 operator*(double n) const { return {x * n, y * n}; }
    double length() const { return std::sqrt(x * x + y * y); }
    Vec2 normalized() const {
        double n = length();
        return n > 0.0001 ? *this * (1 / n) : Vec2{0, -1};
    }
};

struct Box {
    double x, y, w, h;
    bool contains(Vec2 p) const { return p.x > x && p.x < x + w && p.y > y && p.y < y + h; }
};

struct PlayerInput {
    bool up = false, down = false, left = false, right = false;
    bool dash = false, pulse = false, channel = false, autoAim = false;
    Vec2 aim;
};

struct Bullet { Vec2 position, velocity; double life = 6; };
struct Particle { Vec2 position, velocity; double life, maxLife; int kind; };
struct Pickup { Vec2 position; int kind; double life = 20; };   // kind 0 = energy, 1 = health

enum class GameEvent { Spawn, Capture, Hurt, Dash, Pickup, Win, Lose, Preempt, Pulse };
enum class GameState { Playing, Won, Lost };
enum class Furnishing { Bed, Books, Desk, Boiler, Pillar, Sofa };

struct Furniture { Box box; Furnishing kind; };
struct Hazard { Vec2 position; double radius = 29, phase = 0; };
