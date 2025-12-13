#include <gtest/gtest.h>
#include <thread>
#include <chrono>
#include "world.hpp"
#include "dragon.hpp"
#include "knight.hpp"

TEST(WorldTest, Creation) {
    World world;
    EXPECT_GT(world.aliveCount(), 0);
    EXPECT_LE(world.aliveCount(), 50);
}

TEST(WorldTest, StartStop) {
    World world;
    
    world.start();
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    world.stop();
    
    EXPECT_TRUE(true);
}

TEST(WorldTest, ShortGame) {
    World world;
    size_t initialCount = world.aliveCount();
    
    world.start();
    std::this_thread::sleep_for(std::chrono::seconds(2));
    world.stop();
    
    size_t finalCount = world.aliveCount();
    
    EXPECT_LE(finalCount, initialCount);
}

TEST(WorldTest, AddRemoveNPC) {
    World world;
    
    auto dragon = std::make_shared<Dragon>("TestDragon", 50, 50);
    world.add(dragon);
    
    size_t count = world.aliveCount();
    
    dragon->kill();
    world.remove(dragon);
    
    EXPECT_EQ(world.aliveCount(), count - 1);
}

TEST(ThreadSafety, AtomicCoordinates) {
    auto npc = std::make_shared<Knight>("TestKnight", 50, 50);
    
    std::thread t1([&npc]() {
        for (int i = 0; i < 100; ++i) {
            npc->moveRandom(100, 100);
        }
    });
    
    std::thread t2([&npc]() {
        for (int i = 0; i < 100; ++i) {
            auto pos = npc->getPosition();
            EXPECT_GE(pos.first, 0);
            EXPECT_LT(pos.first, 100);
        }
    });
    
    t1.join();
    t2.join();
    
    EXPECT_TRUE(npc->isAlive());
}

TEST(ThreadSafety, AtomicAliveFlag) {
    auto npc = std::make_shared<Dragon>("TestDragon", 10, 10);
    
    bool wasAlive = false;
    bool wasDead = false;
    
    std::thread killer([&npc]() {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        npc->kill();
    });
    
    std::thread checker([&npc, &wasAlive, &wasDead]() {
        for (int i = 0; i < 100; ++i) {
            if (npc->isAlive()) wasAlive = true;
            else wasDead = true;
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    });
    
    killer.join();
    checker.join();
    
    EXPECT_TRUE(wasAlive);
    EXPECT_TRUE(wasDead);
    EXPECT_FALSE(npc->isAlive());
}

TEST(NPCConstants, MapSize) {
    EXPECT_EQ(World::MAP_WIDTH, 100);
    EXPECT_EQ(World::MAP_HEIGHT, 100);
    EXPECT_EQ(World::GAME_DURATION_SEC, 30);
}
