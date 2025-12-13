#include <gtest/gtest.h>
#include "dragon.hpp"
#include "knight.hpp"
#include "elf.hpp"
#include <cmath>
#include <sstream>

TEST(NPCTest, InitialState) {
    auto dragon = std::make_shared<Dragon>("Smaug", 0, 0);
    
    EXPECT_TRUE(dragon->isAlive());
    EXPECT_EQ(dragon->getName(), "Smaug");
    EXPECT_EQ(dragon->getType(), "Dragon");
    
    auto pos = dragon->getPosition();
    EXPECT_EQ(pos.first, 0);
    EXPECT_EQ(pos.second, 0);
}

TEST(NPCTest, KillNPC) {
    auto knight = std::make_shared<Knight>("Arthur", 10, 10);
    
    EXPECT_TRUE(knight->isAlive());
    knight->kill();
    EXPECT_FALSE(knight->isAlive());
}

TEST(NPCTest, DistanceCalculation) {
    auto dragon = std::make_shared<Dragon>("D", 0, 0);
    auto knight = std::make_shared<Knight>("K", 3, 4);
    
    std::shared_ptr<NPC> npc_knight = knight;
    double distance = dragon->distanceTo(npc_knight);
    EXPECT_DOUBLE_EQ(distance, 5.0);
}

TEST(NPCTest, DistanceToNull) {
    auto elf = std::make_shared<Elf>("E", 0, 0);
    double distance = elf->distanceTo(nullptr);
    EXPECT_TRUE(std::isinf(distance));
}

TEST(NPCTest, SaveToStream) {
    auto dragon = std::make_shared<Dragon>("Smaug", 100, 200);
    std::ostringstream oss;
    dragon->save(oss);
    
    std::string output = oss.str();
    EXPECT_FALSE(output.empty());
    EXPECT_NE(output.find("Smaug"), std::string::npos);
}

TEST(NPCTest, MoveDistances) {
    auto dragon = std::make_shared<Dragon>("D", 0, 0);
    auto knight = std::make_shared<Knight>("K", 0, 0);
    auto elf = std::make_shared<Elf>("E", 0, 0);
    
    EXPECT_EQ(dragon->getMoveDistance(), 50);
    EXPECT_EQ(knight->getMoveDistance(), 30);
    EXPECT_EQ(elf->getMoveDistance(), 10);
}

TEST(NPCTest, KillDistances) {
    auto dragon = std::make_shared<Dragon>("D", 0, 0);
    auto knight = std::make_shared<Knight>("K", 0, 0);
    auto elf = std::make_shared<Elf>("E", 0, 0);
    
    EXPECT_EQ(dragon->getKillDistance(), 30);
    EXPECT_EQ(knight->getKillDistance(), 10);
    EXPECT_EQ(elf->getKillDistance(), 50);
}

TEST(NPCTest, IsCloseMethod) {
    auto dragon = std::make_shared<Dragon>("D", 0, 0);
    auto knight = std::make_shared<Knight>("K", 5, 0);
    auto elf = std::make_shared<Elf>("E", 100, 100);
    
    EXPECT_TRUE(dragon->isClose(knight, 10));
    EXPECT_FALSE(dragon->isClose(knight, 3));
    EXPECT_FALSE(dragon->isClose(elf, 50));
}

TEST(NPCTest, MoveRandom) {
    auto dragon = std::make_shared<Dragon>("D", 50, 50);
    
    for (int i = 0; i < 10; ++i) {
        dragon->moveRandom(100, 100);
    }
    
    auto newPos = dragon->getPosition();
    
    EXPECT_GE(newPos.first, 0);
    EXPECT_LT(newPos.first, 100);
    EXPECT_GE(newPos.second, 0);
    EXPECT_LT(newPos.second, 100);
}

TEST(NPCTest, AtomicCoordinates) {
    auto knight = std::make_shared<Knight>("K", 10, 20);
    
    auto pos = knight->getPosition();
    EXPECT_EQ(pos.first, 10);
    EXPECT_EQ(pos.second, 20);
    
    knight->moveRandom(100, 100);
    auto newPos = knight->getPosition();
    
    EXPECT_GE(newPos.first, 0);
    EXPECT_GE(newPos.second, 0);
}
