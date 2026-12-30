#pragma once
#include "Scene.h"
inline void tour(demo::Scene &g, int i) {
    g.tilt(-.28f + .24f * sinf(i * .07f), 0);
    if (i == 31)
        g.mode();
    if (i == 70) {
        g.mode();
        g.mode();
    }
    if (i >= 70)
        g.tilt(.42f + .18f * sinf(i * .1f), 0);
    if (i == 116)
        g.action();
}
