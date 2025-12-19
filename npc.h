#pragma once
#include <iostream>
#include <string>
#include <mutex>
#include <atomic>
#include <cmath>

class Orc;
class Squirrel;
class Druid;

class NPCVisitor {
public:
    virtual bool visit(Orc &orc) = 0;
    virtual bool visit(Squirrel &squirrel) = 0;
    virtual bool visit(Druid &druid) = 0;
    virtual ~NPCVisitor() = default;
};

class NPC : public NPCVisitor {
protected:
    std::string name;
    int x, y;
    std::atomic<bool> alive{true};
    mutable std::mutex pos_mutex;

public:
    NPC(const std::string &name, int x, int y) : name(name), x(x), y(y) {}
    virtual ~NPC() = default;

    virtual std::string get_type() const = 0;
    virtual int get_move_distance() const = 0;
    virtual int get_kill_distance() const = 0;

    virtual bool accept(NPCVisitor& visitor) = 0;

    std::string get_name() const { return name; }

    int get_x() const {
        std::lock_guard<std::mutex> lock(pos_mutex);
        return x;
    }

    int get_y() const {
        std::lock_guard<std::mutex> lock(pos_mutex);
        return y;
    }

    bool is_alive() const { return alive.load(); }
    void kill() { alive.store(false); }

    void move(int dx, int dy, int max_x, int max_y) {
        std::lock_guard<std::mutex> lock(pos_mutex);
        if (!alive) return;

        x += dx;
        y += dy;

        if (x < 0) x = 0;
        if (x > max_x) x = max_x;
        if (y < 0) y = 0;
        if (y > max_y) y = max_y;
    }

    double distance_to(const NPC& other) const {
        int my_x = get_x();
        int my_y = get_y();
        int other_x = other.get_x();
        int other_y = other.get_y();

        int dx = my_x - other_x;
        int dy = my_y - other_y;
        return std::sqrt(dx * dx + dy * dy);
    }

    // Для вывода
    void print() const {
        std::cout << get_type() << " " << name << " (" << get_x() << "," << get_y() << ")" << std::endl;
    }
};