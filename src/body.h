#pragma once
#include <glm/glm.hpp>
#include <deque>

struct Body {
    glm::vec3 position;
    glm::vec3 velocity;
    glm::vec3 acceleration;
    float mass;
    float radius;
    glm::vec3 color;
    std::deque<glm::vec3> trail;

    static const int MAX_TRAIL = 200;

    Body(glm::vec3 pos, glm::vec3 vel, float mass, glm::vec3 color);
    void resetAcceleration();
    void updateTrail();
};