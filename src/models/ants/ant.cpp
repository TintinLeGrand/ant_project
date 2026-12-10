#include "models/ants/ant.hpp"
#include "models/position.hpp"
#include "models/ants/ant_role.hpp"

Ant::Ant(int id,
         AntRole role,
         const Position& startPos,
         const Position& center,
         int maxAge)
    : id(id),
      role(role),
      pos(startPos),
      colonyCenter(center),
      ageHours(0),
      maxAgeHours(maxAge),
      alive(maxAge > 0),
      pathMemory() {
    pathMemory.push_back(startPos);
}

int Ant::getId() const {
    return id;
}

AntRole Ant::getRole() const {
    return role;
}

const Position& Ant::getPosition() const {
    return pos;
}

void Ant::setPosition(const Position& p) {
    pos = p;
}

int Ant::getAgeHours() const {
    return ageHours;
}

bool Ant::isAlive() const {
    return alive;
}

void Ant::advanceAge() {
    if (!alive) {
        return;
    }

    ++ageHours;
    if (ageHours >= maxAgeHours) {
        alive = false;
    }
}

void Ant::recordStep(const Position& p) {
    pathMemory.push_back(p);
}