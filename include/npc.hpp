#pragma once
#include "IFightVisitor.hpp"
#include "IFightObserver.hpp"
#include <memory>
#include <string>
#include <atomic>
#include <vector>
#include <mutex>

class IFightVisitor;

class NPC : public std::enable_shared_from_this<NPC> {
protected:
    std::string name_;
    std::atomic<int> x_;
    std::atomic<int> y_;
    std::atomic<bool> alive;

    std::vector<IFightObserverPtr> observers;
    mutable std::mutex observer_mutex;

public:
    NPC(const std::string& name, int x, int y);
    virtual ~NPC() = default;

    virtual bool accept(const std::shared_ptr<IFightVisitor>& visitor) = 0;

    virtual void print () const = 0;
    virtual void save (std::ostream& os) const = 0;
    
    std::string getName() const { return name_; }
    std::pair<int, int> getPosition() const { return {x_.load(), y_.load()}; }
    bool isAlive() const { return alive.load(); }
    void kill() { alive.store(false); }

    void subscribe(const IFightObserverPtr& obs);
    void fightNotify(const std::shared_ptr<NPC>& defender, bool win);

    bool isClose(const std::shared_ptr<NPC>& other, int distance) const;
    double distanceTo(const std::shared_ptr<NPC>& other) const;

    virtual int getMoveDistance() const = 0;
    virtual int getKillDistance() const = 0;

    void moveRandom(int maxX, int maxY);

    virtual std::string getType() const = 0;
};

using NPCPtr = std::shared_ptr<NPC>;