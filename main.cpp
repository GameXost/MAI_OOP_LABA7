#include "factory.h"
#include "obs.h"
#include <vector>
#include <memory>
#include <thread>
#include <mutex>
#include <shared_mutex>
#include <queue>
#include <random>
#include <chrono>
#include <atomic>
#include <iostream>
#include <algorithm>

// Константы
const int MAP_WIDTH = 100;
const int MAP_HEIGHT = 100;
const int NPC_COUNT = 100;
const int GAME_DURATION = 300;

// Глобальные переменные
std::shared_mutex npcs_mutex;
std::mutex cout_mutex; // Определение глобального мьютекса
std::mutex queue_mutex;
std::mutex observers_mutex;

std::vector<std::shared_ptr<NPC>> npcs;
// Очередь хранит индексы: {кто_атакует, кого_атакуют}
std::queue<std::pair<size_t, size_t>> fight_queue;
std::vector<std::shared_ptr<IFightObserver>> observers;
std::atomic<bool> game_running{true};

std::random_device rd;
std::mt19937 gen(rd());

// Уведомление наблюдателей
void notify_observers(const std::string& attacker_name, const std::string& attacker_type,
                      const std::string& defender_name, const std::string& defender_type,
                      bool defender_killed) {
    std::lock_guard<std::mutex> lock(observers_mutex);
    for (auto& observer : observers) {
        observer->on_fight(attacker_name, attacker_type, defender_name, defender_type, defender_killed);
    }
}

std::shared_ptr<NPC> create_random_npc(int id) {
    std::uniform_int_distribution<> type_dist(0, 2);
    std::uniform_int_distribution<> coord_x_dist(0, MAP_WIDTH - 1);
    std::uniform_int_distribution<> coord_y_dist(0, MAP_HEIGHT - 1);

    std::string types[] = {"Orc", "Squirrel", "Druid"};
    std::string type = types[type_dist(gen)];
    std::string name = type + "_" + std::to_string(id);
    int x = coord_x_dist(gen);
    int y = coord_y_dist(gen);

    return NPCFactory::create(type, name, x, y);
}

//Движение и обнаружение
void movement_thread() {
    while (game_running) {
        // Двигаем NPC
        {
            std::shared_lock<std::shared_mutex> lock(npcs_mutex); // Используем shared для чтения списка, но внутри move свой мьютекс
            for (auto& npc : npcs) {
                if (!npc->is_alive()) continue;

                int move_dist = npc->get_move_distance();
                std::uniform_int_distribution<> dist_gen(-move_dist, move_dist);

                int dx = dist_gen(gen);
                int dy = dist_gen(gen);

                npc->move(dx, dy, MAP_WIDTH - 1, MAP_HEIGHT - 1);
            }
        }
        {
            std::shared_lock<std::shared_mutex> lock(npcs_mutex);
            for (size_t i = 0; i < npcs.size(); ++i) {
                if (!npcs[i]->is_alive()) continue;

                for (size_t j = 0; j < npcs.size(); ++j) {
                    if (i == j || !npcs[j]->is_alive()) continue;

                    // Если i может дотянуться до j
                    if (npcs[i]->distance_to(*npcs[j]) <= npcs[i]->get_kill_distance()) {

                        // И если i враг для j (Visitor check)
                        if (npcs[j]->accept(*npcs[i])) {
                            std::lock_guard<std::mutex> q_lock(queue_mutex);
                            fight_queue.push({i, j});
                        }
                    }
                }
            }
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(500)); // Двигаем не слишком часто
    }
}

//Бои
void combat_thread() {
    std::uniform_int_distribution<> dice(1, 6);

    while (game_running) {
        std::pair<size_t, size_t> fight_pair;
        bool has_fight = false;

        {
            std::lock_guard<std::mutex> q_lock(queue_mutex);
            if (!fight_queue.empty()) {
                fight_pair = fight_queue.front();
                fight_queue.pop();
                has_fight = true;
            }
        }

        if (!has_fight) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            continue;
        }

        std::shared_lock<std::shared_mutex> read_lock(npcs_mutex);
        size_t attacker_idx = fight_pair.first;
        size_t defender_idx = fight_pair.second;

        auto attacker = npcs[attacker_idx];
        auto defender = npcs[defender_idx];

        if (attacker->is_alive() && defender->is_alive()) {
            if (defender->accept(*attacker)) {
                int attack_pts = dice(gen);
                int defend_pts = dice(gen);

                if (attack_pts > defend_pts) {
                    defender->kill();
                    notify_observers(attacker->get_name(), attacker->get_type(),
                                     defender->get_name(), defender->get_type(), true);
                }
            }
        }
    }
}

void print_map() {
    std::lock_guard<std::mutex> cout_lock(cout_mutex);
    std::shared_lock<std::shared_mutex> lock(npcs_mutex);

    std::vector<std::vector<char>> map(MAP_HEIGHT, std::vector<char>(MAP_WIDTH, '.'));

    int alive_cnt = 0;
    for (const auto& npc : npcs) {
        if (!npc->is_alive()) continue;
        alive_cnt++;

        int x = npc->get_x();
        int y = npc->get_y();

        if (x >= 0 && x < MAP_WIDTH && y >= 0 && y < MAP_HEIGHT) {
            char sym = npc->get_type()[0]; // O, S, D
            if (map[y][x] != '.') map[y][x] = 'X'; // Коллизия
            else map[y][x] = sym;
        }
    }

    std::cout << "\n MAP (" << alive_cnt << " alive) " << std::endl;
    for (int y = 0; y < std::min(30, MAP_HEIGHT); ++y) {
        for (int x = 0; x < std::min(60, MAP_WIDTH); ++x) {
            std::cout << map[y][x];
        }
        std::cout << std::endl;
    }
    std::cout << "" << std::endl;
}

int main() {
    observers.push_back(std::make_shared<ConsoleObserver>());
    observers.push_back(std::make_shared<FileObserver>("log.txt"));

    { std::ofstream("log.txt"); }

    for (int i = 0; i < NPC_COUNT; ++i) {
        npcs.push_back(create_random_npc(i));
    }

    std::thread movement(movement_thread);
    std::thread combat(combat_thread);

    auto start = std::chrono::steady_clock::now();

    while (true) {
        auto now = std::chrono::steady_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - start).count();

        if (elapsed >= GAME_DURATION) {
            game_running = false;
            break;
        }

        print_map();
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    movement.join();
    combat.join();

    std::cout << "\n GAME OVER " << std::endl;
    std::cout << "Survivors:" << std::endl;
    for (const auto& npc : npcs) {
        if (npc->is_alive()) npc->print();
    }

    return 0;
}