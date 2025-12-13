#include "world.hpp"

#include <algorithm>
#include <chrono>
#include <iostream>
#include <random>

#include "dragon.hpp"
#include "knight.hpp"
#include "elf.hpp"
#include "ConsoleLogger.hpp"
#include "FileLogger.hpp"
#include "fight_visitor.hpp"

std::mutex g_cout_mutex;

World::World() {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> type_dist(0, 2);
    std::uniform_int_distribution<> coord_dist(0, MAP_WIDTH - 1);

    auto consoleObserver = ConsoleLogger::get();
    auto fileObserver = FileLogger::get();

    for (int i = 0; i < 50; ++i) {
        int type = type_dist(gen);
        int x = coord_dist(gen);
        int y = coord_dist(gen);
        
        std::shared_ptr<NPC> npc;
        std::string name = "NPC_" + std::to_string(i);
        
        switch (type) {
            case 0:
                npc = std::make_shared<Dragon>(name, x, y);
                break;
            case 1:
                npc = std::make_shared<Knight>(name, x, y);
                break;
            case 2:
                npc = std::make_shared<Elf>(name, x, y);
                break;
        }
        
        if (npc) {
            npc->subscribe(consoleObserver);
            npc->subscribe(fileObserver);
            add(npc);
        }
    }
}

World::~World() {
    stop();
}

void World::add(const std::shared_ptr<NPC>& npc) {
    std::unique_lock<std::shared_mutex> lock(npcs_mutex);
    npcs.insert(npc);
}

void World::remove(const std::shared_ptr<NPC>& npc) {
    std::unique_lock<std::shared_mutex> lock(npcs_mutex);
    npcs.erase(npc);
}

void World::start() {
    stop_requested = false;

    movement_thread = std::thread(&World::movementWorker, this);
    battle_thread = std::thread(&World::battleWorker, this);
    display_thread = std::thread(&World::displayWorker, this);
}

void World::stop() {
    stop_requested = true;
    queue_cv.notify_all();

    if (movement_thread.joinable())
        movement_thread.join();
    if (battle_thread.joinable())
        battle_thread.join();
    if (display_thread.joinable())
        display_thread.join();
}

int World::rollDice() const {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dice(1, 6);
    return dice(gen);
}

void World::movementWorker() {
    while (!stop_requested) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));

        std::shared_lock<std::shared_mutex> lock(npcs_mutex);
        for (const auto& npc : npcs) {
            if (npc->isAlive()) {
                npc->moveRandom(MAP_WIDTH, MAP_HEIGHT);
            }
        }
        lock.unlock();

        checkAndQueueBattles();
    }
}

void World::checkAndQueueBattles() {
    std::vector<std::pair<std::shared_ptr<NPC>, std::shared_ptr<NPC>>> battles;

    {
        std::shared_lock<std::shared_mutex> lock(npcs_mutex);
        for (auto it1 = npcs.begin(); it1 != npcs.end(); ++it1) {
            if (!(*it1)->isAlive())
                continue;

            for (auto it2 = std::next(it1); it2 != npcs.end(); ++it2) {
                if (!(*it2)->isAlive())
                    continue;

                int killDist = std::max((*it1)->getKillDistance(), (*it2)->getKillDistance());
                if ((*it1)->isClose(*it2, killDist)) {
                    battles.emplace_back(*it1, *it2);
                }
            }
        }
    }

    if (!battles.empty()) {
        std::unique_lock<std::mutex> qlock(queue_mutex);
        for (auto& b : battles) {
            battle_queue.push(b);
        }
        qlock.unlock();
        queue_cv.notify_one();
    }
}

void World::battleWorker() {
    while (!stop_requested) {
        std::unique_lock<std::mutex> lock(queue_mutex);
        queue_cv.wait(lock, [this] { return !battle_queue.empty() || stop_requested; });

        if (stop_requested)
            break;

        auto battle = battle_queue.front();
        battle_queue.pop();
        lock.unlock();

        auto attacker = battle.first;
        auto defender = battle.second;

        if (!attacker || !defender || !attacker->isAlive() || !defender->isAlive())
            continue;

        try {
            int attackPower = rollDice();
            int defensePower = rollDice();

            if (attackPower > defensePower) {
                auto visitor = std::make_shared<FightVisitor>(attacker);
                defender->accept(visitor);
                
                if (!defender->isAlive()) {
                    attacker->fightNotify(defender, true);
                    remove(defender);
                }
            }
        } catch (const std::exception& e) {
            std::lock_guard<std::mutex> cout_lock(cout_mutex);
            std::cerr << "Battle error: " << e.what() << std::endl;
        }
    }
}

void World::displayWorker() {
    auto start = std::chrono::steady_clock::now();

    while (!stop_requested) {
        auto now = std::chrono::steady_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - start).count();

        if (elapsed >= GAME_DURATION_SEC) {
            stop_requested = true;
            queue_cv.notify_all();
            break;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    printSurvivors();
}

void World::printMap() const {
}

void World::printSurvivors() const {
    std::lock_guard<std::mutex> lock(cout_mutex);
    std::shared_lock<std::shared_mutex> npc_lock(npcs_mutex);

    std::cout << "\n=== Survivors ===\n";
    for (const auto& npc : npcs) {
        if (npc->isAlive()) {
            auto pos = npc->getPosition();
            std::cout << npc->getType() << " " << npc->getName() 
                      << " at (" << pos.first << ", " << pos.second << ")\n";
        }
    }
    std::cout << "Total survivors: " << aliveCount() << std::endl;
}

size_t World::aliveCount() const {
    std::shared_lock<std::shared_mutex> lock(npcs_mutex);
    return std::count_if(npcs.begin(), npcs.end(),
                         [](const auto& npc) { return npc->isAlive(); });
}
