#pragma once
#include "npc.h"

//  ОРК 
// Ходит: 20, Убивает: 10
// Убивает: Друидов
class Orc : public NPC {
public:
    Orc(const std::string &name, int x, int y) : NPC(name, x, y) {}

    std::string get_type() const override { return "Orc"; }
    int get_move_distance() const override { return 20; }
    int get_kill_distance() const override { return 10; }

    bool accept(NPCVisitor &visitor) override {
        return visitor.visit(*this);
    }

    // Логика атаки Орка:
    bool visit(Orc &orc) override { return false; }
    bool visit(Squirrel &squirrel) override { return false; }
    bool visit(Druid &druid) override { return true; } // Убивает Друида
};

//  БЕЛКА 
// Ходит: 5, Убивает: 5
// Убивает: Никого (жертва)
class Squirrel : public NPC {
public:
    Squirrel(const std::string &name, int x, int y) : NPC(name, x, y) {}

    std::string get_type() const override { return "Squirrel"; }
    int get_move_distance() const override { return 5; }
    int get_kill_distance() const override { return 5; }

    bool accept(NPCVisitor &visitor) override {
        return visitor.visit(*this);
    }

    // Логика атаки Белки (никого не убивает, как было у тебя):
    bool visit(Orc &orc) override { return false; }
    bool visit(Squirrel &squirrel) override { return false; }
    bool visit(Druid &druid) override { return false; }
};

//  ДРУИД 
// Ходит: 10, Убивает: 10
// Убивает: Белок
class Druid : public NPC {
public:
    Druid(const std::string &name, int x, int y) : NPC(name, x, y) {}

    std::string get_type() const override { return "Druid"; }
    int get_move_distance() const override { return 10; }
    int get_kill_distance() const override { return 10; }

    bool accept(NPCVisitor &visitor) override {
        return visitor.visit(*this);
    }

    // Логика атаки Друида:
    bool visit(Orc &orc) override { return false; }
    bool visit(Squirrel &squirrel) override { return true; } // Убивает Белку
    bool visit(Druid &druid) override { return false; }
};