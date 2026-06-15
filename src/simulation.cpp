#include "simulation.h"
#include <cmath>

void Simulation::addBody(Body b) {
    bodies.push_back(b);
}

void Simulation::computeAccelerations() {
    for(auto& b : bodies) b.resetAcceleration();

    for(int i = 0; i < bodies.size(); i++) {
        for(int j = i+1; j < bodies.size(); j++) {
            glm::vec3 diff = bodies[j].position - bodies[i].position;
            float dist2 = glm::dot(diff, diff) + softening * softening;
            float dist  = glm::sqrt(dist2);
            float force = G / dist2;

            glm::vec3 dir = diff / dist;
            bodies[i].acceleration += force * bodies[j].mass * dir;
            bodies[j].acceleration -= force * bodies[i].mass * dir;
        }
    }
}

void Simulation::integrate(float dt) {
    for(auto& b : bodies) {
        b.velocity += b.acceleration * dt;
        b.position += b.velocity * dt;
        b.updateTrail();
    }
}

void Simulation::step(float dt) {
    computeAccelerations();
    integrate(dt);
}

void Simulation::setupSolarSystem() {
    bodies.clear();
    addBody(Body({0,0,0},    {0,0,0},      100.0f, {1.0f, 0.8f, 0.0f}));
    addBody(Body({3,0,0},    {0,1.8f,0},   2.0f,   {0.3f, 0.6f, 1.0f}));
    addBody(Body({-5,0,0},   {0,-1.4f,0},  4.0f,   {0.8f, 0.3f, 0.2f}));
    addBody(Body({0,0,7},    {1.2f,0,0},   3.0f,   {0.2f, 0.8f, 0.4f}));
    addBody(Body({0,4,0},    {-1.5f,0,0},  1.0f,   {0.9f, 0.9f, 0.6f}));
}

void Simulation::setupChaos() {
    bodies.clear();
    srand(42);
    for(int i = 0; i < 8; i++) {
        glm::vec3 pos = {
            (rand()%200-100)/20.0f,
            (rand()%200-100)/20.0f,
            (rand()%200-100)/20.0f
        };
        glm::vec3 vel = {
            (rand()%100-50)/50.0f,
            (rand()%100-50)/50.0f,
            (rand()%100-50)/50.0f
        };
        float mass = 5.0f + rand()%20;
        glm::vec3 col = {
            (rand()%100)/100.0f,
            (rand()%100)/100.0f,
            (rand()%100)/100.0f
        };
        addBody(Body(pos, vel, mass, col));
    }
}