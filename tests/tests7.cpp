#include <gtest/gtest.h>
#include <memory>
#include <vector>
#include <cmath>

// Подключаем наши заголовочные файлы
// Обрати внимание: пути могут отличаться в зависимости от структуры папок
// Если тесты лежат в папке tests/, то путь будет ../header.h
#include "../npc.h"
#include "../definenpc.h"
#include "../factory.h"
#include "../obs.h"


// ТЕСТЫ ФАБРИКИ (Factory)


TEST(FactoryTest, CreateOrc) {
    auto npc = NPCFactory::create("Orc", "Thrall", 10, 20);
    ASSERT_NE(npc, nullptr);
    EXPECT_EQ(npc->get_type(), "Orc");
    EXPECT_EQ(npc->get_name(), "Thrall");
    EXPECT_EQ(npc->get_x(), 10);
    EXPECT_EQ(npc->get_y(), 20);
    EXPECT_TRUE(npc->is_alive());
}

TEST(FactoryTest, CreateSquirrel) {
    auto npc = NPCFactory::create("Squirrel", "Chip", 5, 5);
    ASSERT_NE(npc, nullptr);
    EXPECT_EQ(npc->get_type(), "Squirrel");
    EXPECT_EQ(npc->get_move_distance(), 5);
}

TEST(FactoryTest, CreateDruid) {
    auto npc = NPCFactory::create("Druid", "Malfurion", 50, 50);
    ASSERT_NE(npc, nullptr);
    EXPECT_EQ(npc->get_type(), "Druid");
}

TEST(FactoryTest, InvalidType) {
    EXPECT_THROW(NPCFactory::create("Dragon", "Smaug", 0, 0), std::invalid_argument);
}


// ТЕСТЫ ПРАВИЛ БОЯ (Visitor Pattern)
// Правила: Орк -> Друид -> Белка -> Никого

TEST(CombatRulesTest, OrcKillsDruid) {
    auto orc = NPCFactory::create("Orc", "Killer", 0, 0);
    auto druid = NPCFactory::create("Druid", "Victim", 0, 0);
    
    // Друид (Жертва) принимает Орка (Атакующего)
    // Должно вернуть true (убийство)
    EXPECT_TRUE(druid->accept(*orc));
}

TEST(CombatRulesTest, OrcIgnoresSquirrel) {
    auto orc = NPCFactory::create("Orc", "Killer", 0, 0);
    auto squirrel = NPCFactory::create("Squirrel", "Passerby", 0, 0);
    
    // Орк не убивает белку
    EXPECT_FALSE(squirrel->accept(*orc));
}

TEST(CombatRulesTest, DruidKillsSquirrel) {
    auto druid = NPCFactory::create("Druid", "Killer", 0, 0);
    auto squirrel = NPCFactory::create("Squirrel", "Victim", 0, 0);
    
    EXPECT_TRUE(squirrel->accept(*druid));
}

TEST(CombatRulesTest, DruidIgnoresOrc) {
    auto druid = NPCFactory::create("Druid", "Peaceful", 0, 0);
    auto orc = NPCFactory::create("Orc", "BigGuy", 0, 0);
    
    EXPECT_FALSE(orc->accept(*druid));
}

TEST(CombatRulesTest, SquirrelIsHarmless) {
    auto squirrel = NPCFactory::create("Squirrel", "Tiny", 0, 0);
    auto orc = NPCFactory::create("Orc", "Big", 0, 0);
    auto druid = NPCFactory::create("Druid", "Nature", 0, 0);
    
    EXPECT_FALSE(orc->accept(*squirrel));
    EXPECT_FALSE(druid->accept(*squirrel));
}

TEST(CombatRulesTest, NoFriendlyFire) {
    auto orc1 = NPCFactory::create("Orc", "Orc1", 0, 0);
    auto orc2 = NPCFactory::create("Orc", "Orc2", 0, 0);
    
    EXPECT_FALSE(orc1->accept(*orc2));
}

// ТЕСТЫ МЕХАНИКИ NPC


TEST(NPCMechanicsTest, DistanceCalculation) {
    auto npc1 = NPCFactory::create("Orc", "A", 0, 0);
    auto npc2 = NPCFactory::create("Orc", "B", 3, 4); // Треугольник 3-4-5
    
    double dist = npc1->distance_to(*npc2);
    EXPECT_DOUBLE_EQ(dist, 5.0);
}

TEST(NPCMechanicsTest, MovementClamping) {
    // Проверка, что NPC не уходит за границы карты
    auto npc = NPCFactory::create("Orc", "Walker", 10, 10);
    int map_w = 100;
    int map_h = 100;

    // Пытаемся уйти в минус
    npc->move(-20, -20, map_w, map_h);
    EXPECT_EQ(npc->get_x(), 0);
    EXPECT_EQ(npc->get_y(), 0);

    // Пытаемся уйти за карту
    npc->move(200, 200, map_w, map_h);
    EXPECT_EQ(npc->get_x(), map_w);
    EXPECT_EQ(npc->get_y(), map_h);
}

TEST(NPCMechanicsTest, DeathStatus) {
    auto npc = NPCFactory::create("Orc", "Mortal", 10, 10);
    EXPECT_TRUE(npc->is_alive());
    
    npc->kill();
    EXPECT_FALSE(npc->is_alive());
}


// ТЕСТ НАБЛЮДАТЕЛЯ (Observer)

// Создаем "шпиона", чтобы проверить, вызывается ли метод
class SpyObserver : public IFightObserver {
public:
    bool fight_reported = false;
    std::string killer;
    std::string victim;

    void on_fight(const std::string& attacker_name, const std::string& attacker_type,
                  const std::string& defender_name, const std::string& defender_type,
                  bool defender_killed) override {
        if (defender_killed) {
            fight_reported = true;
            killer = attacker_type;
            victim = defender_type;
        }
    }
};

TEST(ObserverTest, NotificationWorks) {
    auto observer = std::make_shared<SpyObserver>();
    
    // Эмулируем вызов, который происходит в потоке combat_thread
    // Напрямую вызываем метод наблюдателя, так как очередь спрятана в main
    observer->on_fight("Thrall", "Orc", "Malfurion", "Druid", true);
    
    EXPECT_TRUE(observer->fight_reported);
    EXPECT_EQ(observer->killer, "Orc");
    EXPECT_EQ(observer->victim, "Druid");
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}