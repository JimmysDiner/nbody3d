#pragma once
#include <vector>
#include "body.h"

class Simulation {
public:
    std::vector<Body> bodies;
    float G = 1.0f;
    float softening = 0.1f;

    void addBody(Body b);
    void step(float dt);
    void setupSolarSystem();
    void setupChaos();

private:
    void computeAccelerations();
    void integrate(float dt);
};