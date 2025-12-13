#include "npc.hpp"

#include <cmath>
#include <limits>
#include <ostream>
#include <random>

NPC::NPC(const std::string& name, int x, int y) 
    : name_(name), x_(x), y_(y), alive(true) {}

void NPC::subscribe(const IFightObserverPtr& obs) {
    std::lock_guard<std::mutex> lock(observer_mutex);
    observers.push_back(obs);
}

void NPC::fightNotify(const std::shared_ptr<NPC>& defender, bool win) {
    std::lock_guard<std::mutex> lock(observer_mutex);
    for (const auto& observer : observers) {
        observer->onFightOutcome(
            win ? getType() + " (" + getName() + ") killed " + 
                  defender->getType() + " (" + defender->getName() + ")"
                : getType() + " (" + getName() + ") failed to kill " + 
                  defender->getType() + " (" + defender->getName() + ")"
        );
    }
}

bool NPC::isClose(const std::shared_ptr<NPC>& other, int distance) const {
    int dx = x_.load() - other->x_.load();
    int dy = y_.load() - other->y_.load();
    return (dx * dx + dy * dy) <= (distance * distance);
}

double NPC::distanceTo(const std::shared_ptr<NPC>& other) const {
    if (!other) {
        return std::numeric_limits<double>::infinity();
    }
    double dx = static_cast<double>(x_.load() - other->x_.load());
    double dy = static_cast<double>(y_.load() - other->y_.load());

    return std::sqrt(dx * dx + dy * dy);
}

void NPC::moveRandom(int maxX, int maxY) {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dir(-1, 1);
    
    int moveDistance = getMoveDistance();
    int dx = dir(gen) * moveDistance;
    int dy = dir(gen) * moveDistance;
    
    int newX = x_.load() + dx;
    int newY = y_.load() + dy;
    
    if (newX >= 0 && newX < maxX) {
        x_.store(newX);
    }
    if (newY >= 0 && newY < maxY) {
        y_.store(newY);
    }
}

void NPC::save(std::ostream& os) const {
    os << name_ << " " << x_.load() << " " << y_.load() << "\n";
}