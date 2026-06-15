#include "body.h"

Body::Body(glm::vec3 pos, glm::vec3 vel, float mass, glm::vec3 color)
    : position(pos), velocity(vel), acceleration(0.0f), mass(mass), color(color) {
    radius = 0.05f * glm::pow(mass, 1.0f/3.0f);
}

void Body::resetAcceleration() {
    acceleration = glm::vec3(0.0f);
}

void Body::updateTrail() {
    trail.push_back(position);
    if((int)trail.size() > MAX_TRAIL) trail.pop_front();
}