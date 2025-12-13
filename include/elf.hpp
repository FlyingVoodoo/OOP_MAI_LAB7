#pragma once
#include "npc.hpp"
#include <iostream>

class IFightVisitor;

class Elf : public NPC {
public:
    Elf(const std::string& name, int x, int y) : NPC(name, x, y) {}

    bool accept(const std::shared_ptr<IFightVisitor>& visitor) override {
        visitor->visit(this); 
        return true;
    }

    std::string getType() const override { return "Elf"; }
    
    int getMoveDistance() const override { return 10; }
    int getKillDistance() const override { return 50; }

    void print() const override {
        std::cout << "Elf: " << name_ << " at (" << x_ << ", " << y_ << ")"
                  << (alive ? " [Alive]" : " [Dead]") << std::endl;
    }

    void save(std::ostream& os) const override {
        os << getType() << std::endl;
        NPC::save(os);
    }
};