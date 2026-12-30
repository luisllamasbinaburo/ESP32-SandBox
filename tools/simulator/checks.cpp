// Copyright 2026 Luis Llamas. SPDX-License-Identifier: Apache-2.0
#include "Scene.h"
#include <iostream>
using namespace demo;
#define CHECK(test)                                                                                          \
    do {                                                                                                     \
        if (!(test)) {                                                                                       \
            std::cerr << "Failed at " << __LINE__ << ": " << #test << "\n";                                  \
            return 1;                                                                                        \
        }                                                                                                    \
    } while (false)
int main() {
    Scene g;
    CHECK(g.begin());

    g.pouring = false;
    g.put(11 * Scene::nx + 70, Scene::Ice);
    g.world[11 * Scene::nx + 70].temp = 80;
    g.simulate();
    CHECK(g.world[11 * Scene::nx + 70].kind == Scene::Water);
    for (int m = 0; m < 10; m++) {
        g.pouring = true;
        for (int k = 0; k < 60; k++) {
            g.tilt(sinf(k * .17f), cosf(k * .22f));
            g.step(25);
            CHECK(g.valid());
        }
        g.mode();
    }
    std::cout << "SandBox checks passed\n";
}
