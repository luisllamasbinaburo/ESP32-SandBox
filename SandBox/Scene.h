// Copyright 2026 Luis Llamas. SPDX-License-Identifier: Apache-2.0
#pragma once
#include "Engine.h"
namespace demo {
struct Scene : Controls {
    enum Material {
        Air,
        Sand,
        Water,
        Oil,
        Lava,
        Ice,
        Steam,
        Wood,
        Metal,
        Acid,
        Gas,
        Flame,
        Rock,
        Ash,
        Count
    };
    static constexpr int nx = 120, ny = 60, N = nx * ny;
    struct Cell {
        uint8_t kind, temp, tone, stamp;
    };
    Buffer<Cell, N> world;
    Buffer<uint8_t, N> charge;
    Rng rng;
    uint32_t tick = 0;
    int selected = Sand, source = 54;
    bool pouring = true;
    static constexpr int weight[] = {0, 9, 6, 4, 10, 5, -2, 99, 99, 7, -1, -3, 99, 8};
    static constexpr int heat[] = {40, 40, 40, 40, 250, 15, 160, 40, 40, 40, 40, 234, 40, 70};
    static constexpr const char *labels[] = {"AIR",  "SAND",  "WATER", "OIL", "LAVA", "ICE",   "STEAM",
                                             "WOOD", "METAL", "ACID",  "GAS", "FIRE", "STONE", "ASH"};
    void put(int i, int id) {
        world[i] = {uint8_t(id), uint8_t(heat[id]), uint8_t(rng.next()), uint8_t(tick)};
    }
    void fill(int x, int y, int w, int h, int id) {
        for (int j = y; j < y + h; j++)
            for (int i = x; i < x + w; i++)
                put(j * nx + i, id);
    }
    bool begin() {
        if (!world.alloc() || !charge.alloc())
            return false;
        for (int y = 0; y < ny; y++)
            for (int x = 0; x < nx; x++) {
                int floor = 53 + int(3 * sinf(x * .16f) + 1.2f * sinf(.35f * x) + rng.unit() * 2);
                int m = y > floor ? Rock : x < 52 && y >= 32 ? Water : y >= 44 ? Lava : Air;
                if (x < 13 && y > 20)
                    m = Rock;
                if (x > 106 && y > 22)
                    m = Rock;
                if (x >= 48 && x < 55 && y > 27 + x % 4)
                    m = Rock;
                if (x > 67 && x < 96 && y > 36 && y < 39)
                    m = Wood;
                if (x > 21 && x < 43 && y >= 31 && y < 35)
                    m = Ice;
                if (x > 57 && x < 65 && y > 21 && y < 24)
                    m = Metal;
                if (x == 0 || x == nx - 1 || y == ny - 1 || y == 0)
                    m = Rock;
                put(y * nx + x, m);
            }
        fill(79, 24, 3, 13, Wood);
        fill(72, 28, 8, 2, Wood);
        fill(82, 31, 9, 2, Wood);
        fill(13, 17, 25, 2, Rock);
        fill(14, 15, 20, 2, Sand);
        fill(14, 10, 2, 7, Rock);
        fill(94, 16, 24, 2, Rock);
        fill(96, 14, 18, 2, Oil);
        return true;
    }
    void action() { pouring = !pouring; }
    void mode() { selected = selected % Gas + 1; }
    bool mobile(int i, int j, int dx, int dy) {
        int a = world[i].kind, b = world[j].kind;
        if (b == a || weight[b] >= 90)
            return false;
        if (b == Air)
            return true;
        int fall = (j - i) * (dx + nx * dy);
        return fall > 0 ? weight[a] > weight[b] : weight[a] < weight[b];
    }
    void simulate() {
        ++tick;
        int dx = fabsf(lean) > .78f ? (lean > 0 ? 1 : -1) : 0, dy = dx ? 0 : (pitch < -.7f ? -1 : 1);
        int down = dx + nx * dy, side = dy - nx * dx;
        source = limit(55 + int(lean * 66), 2, nx - 3);
        if (pouring)
            for (int k = -1; k <= 1; k++) {
                int i = nx * 2 + source + k;
                if (world[i].kind == Air)
                    put(i, selected);
            }
        if (tick % 2 == 0 && world[nx * 10 + 104].kind == Air)
            put(nx * 10 + 104, Oil);
        for (int y = ny - 2; y > 0; y--) {
            bool flip = (rng.next() & 1) != 0;
            for (int x = 1; x < nx - 1; x++) {
                int i = y * nx + (flip ? x : nx - 1 - x);
                auto &a = world[i];
                int m = a.kind;
                if (m == Air || a.stamp == uint8_t(tick))
                    continue;
                int sign = (rng.next() & 1) ? side : -side;
                int j = i + ((rng.next() & 1) ? sign : ((rng.next() & 1) ? down : -down));
                auto &b = world[j];
                if (b.kind != Air && b.kind != Rock) {
                    int transfer = (int(a.temp) - b.temp) / (m == Metal || b.kind == Metal ? 3 : 12);
                    a.temp -= transfer;
                    b.temp += transfer;
                }
                // A pulse travels along contiguous metal and can ignite fuel.
                if (m == Metal) {
                    int peak = max(max(charge[i - 1], charge[i + 1]), max(charge[i - nx], charge[i + nx]));
                    charge[i] = uint8_t((i == 22 * nx + 58 && tick % 90 < 6)
                                            ? 80
                                            : max(0, max(peak - 2, int(charge[i]) - 3)));
                    if (charge[i] > 12 && (b.kind == Gas || b.kind == Oil || b.kind == Wood))
                        put(j, Flame);
                } else
                    charge[i] = 0;
                if (m == Water && a.temp >= 112)
                    put(i, Steam);
                else if (m == Steam && (y == 1 || a.temp < 87 || rng.next() % 400 == 0))
                    put(i, y == 1 ? Air : Water);
                else if (m == Ice && a.temp > 34)
                    put(i, Water);
                else if (m == Lava) {
                    if (b.kind == Water) {
                        put(j, Steam);
                        a.temp = uint8_t(a.temp / 2);
                    }
                    if (a.temp < 131)
                        put(i, Rock);
                } else if (m == Acid && b.kind != Air && b.kind != Acid && b.kind != Rock &&
                           rng.next() % 5 == 0) {
                    put(j, Air);
                    if (rng.next() % 3 == 0)
                        put(i, Water);
                } else if ((m == Gas || m == Wood || m == Oil) &&
                           (a.temp > 109 || b.kind == Flame || b.kind == Lava))
                    put(i, Flame);
                else if (m == Flame) {
                    if (b.kind == Wood || b.kind == Oil || b.kind == Gas)
                        put(j, Flame);
                    if (b.kind == Water) {
                        put(j, Steam);
                        put(i, Air);
                    } else if (rng.next() % 27 == 0)
                        put(i, rng.next() % 9 ? Air : Ash);
                }
                if (m != a.kind || weight[m] >= 90)
                    continue;
                a.stamp = uint8_t(tick);
                int g = weight[m] < 0 ? -down : down;
                int dest = i;
                if (mobile(i, i + g, dx, dy))
                    dest = i + g;
                else if (mobile(i, i + g + sign, dx, dy))
                    dest = i + g + sign;
                else if (mobile(i, i + g - sign, dx, dy))
                    dest = i + g - sign;
                else if (m != Sand && m != Ash && m != Ice) {
                    // A deeper fluid column can spread farther along an open ledge.
                    int pressure = world[i - g].kind == m ? 3 : 1;
                    for (int n = 0; n < pressure && world[dest + sign].kind == Air; n++)
                        dest += sign;
                }
                if (i != dest)
                    std::swap(a, world[dest]);
            }
        }
    }
    void step(int ms) {
        simulate();
        if (ms >= 22)
            simulate();
    }
    void draw(Canvas c) const {
        const Color palette[] = {
            rgb(7, 12, 24),     rgb(243, 175, 70),  rgb(17, 107, 202), rgb(152, 66, 156),  rgb(255, 67, 6),
            rgb(143, 247, 255), rgb(149, 185, 211), rgb(166, 84, 38),  rgb(182, 188, 216), rgb(108, 255, 37),
            rgb(118, 192, 109), rgb(255, 155, 28),  rgb(53, 49, 71),   rgb(94, 89, 105)};
        c.box(0, 0, W, 15, rgb(5, 10, 21));
        c.text(5, 5, pouring ? "FLOW" : "HOLD", 65535);
        for (int m = 1; m <= Gas; m++) {
            int x = 36 + m * 12;
            c.box(x, 4, 9, 6, palette[m]);
            if (m == selected)
                c.box(x, 12, 9, 1, 65535);
        }
        c.text(183, 5, labels[selected], palette[selected]);
        for (int y = 0; y < ny; y++)
            for (int x = c.lo / 2; x < c.hi / 2; x++) {
                int i = y * nx + x;
                const auto &a = world[i];
                int m = a.kind;
                Color col = palette[m];
                int s = int(a.tone) % 28;
                if (m == Air) {
                    col = mix(rgb(11, 28, 51), rgb(27, 12, 40), 4 * y);
                    if (x % 10 == 0 && y % 10 == 0)
                        col = rgb(54, 63, 76);
                } else if (m == Water)
                    col = mix(rgb(4, 36, 118), rgb(30, 203, 246), max(0, 340 - 6 * y));
                else if (m == Lava || m == Flame)
                    col = mix(rgb(239, 29, 4), rgb(255, 238, 53), (a.tone + tick / 2) % 189 + 25);
                else if (m == Steam || m == Gas)
                    col = mix(rgb(17, 27, 42), col, 50 + s * 4);
                else
                    col = mix(col, 0, s * 3);
                if (m == Metal || m == Rock)
                    col = mix(col, rgb(255, 65, 21), max(0, int(a.temp) - 60));
                if (m == Metal && charge[i])
                    col = rgb(72, 235, 255);
                c.box(x * 2, 15 + 2 * y, 2, 2, col);
                if (y > 0 && m != Air && world[i - nx].kind == Air && m != Steam)
                    c.box(2 * x, 15 + y * 2, 2, 1, mix(col, 65535, m == Water ? 180 : 69));
            }
        c.box(source * 2 - 3, 15, 8, 4, palette[selected]);
    }
    bool valid() const {
        for (int i = 0; i < N; i++)
            if (world[i].kind >= Count ||
                ((i % nx == 0 || i % nx == nx - 1 || i < nx || i >= N - nx) && world[i].kind != Rock))
                return false;
        return true;
    }
};
} // namespace demo
