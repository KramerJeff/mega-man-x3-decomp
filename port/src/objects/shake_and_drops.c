#include "helpers.h"

#define SHAKE_SIZE_X 0x1E89u
#define SHAKE_SIZE_Y 0x1E8Au
#define SHAKE_TIME_X 0x1E92u
#define SHAKE_TIME_Y 0x1E93u
#define SHAKE_PERIOD_X 0x1E8Eu
#define SHAKE_PERIOD_Y 0x1E8Fu
#define SHAKE_TIMER_X 0x1E90u
#define SHAKE_TIMER_Y 0x1E91u
#define SHAKE_PHASE_X 0x1E94u
#define SHAKE_PHASE_Y 0x1E95u

typedef struct {
    uint16_t size;
    uint16_t time;
    uint16_t period;
    uint16_t timer;
    uint16_t phase;
    uint8_t bit;
} Shake;

static const Shake SHAKE_X = {SHAKE_SIZE_X, SHAKE_TIME_X, SHAKE_PERIOD_X, SHAKE_TIMER_X, SHAKE_PHASE_X, 1u};

static const Shake SHAKE_Y = {SHAKE_SIZE_Y, SHAKE_TIME_Y, SHAKE_PERIOD_Y, SHAKE_TIMER_Y, SHAKE_PHASE_Y, 2u};

static void shake(Game *g, Shake axis, uint8_t time, uint8_t period) {
    set_ram8(g, axis.size, (uint8_t)g->a);
    set_ram8(g, axis.time, time);
    set_ram8(g, axis.period, period);
    set_ram8(g, axis.timer, period);
    set_ram8(g, axis.phase, 0u);
    set_a8(g, axis.bit);
    set_ram8(g, WRAM_CAMERA_SHAKE, ram8(g, WRAM_CAMERA_SHAKE) | axis.bit);
    g->x = time;
    g->y = period;
}

ROUTINE(start_shake_x) {
    shake(g, SHAKE_X, 3u, 1u);
}

ROUTINE(start_shake_x_with) {
    shake(g, SHAKE_X, (uint8_t)g->x, (uint8_t)g->y);
}

ROUTINE(start_shake_y) {
    shake(g, SHAKE_Y, 3u, 1u);
}

ROUTINE(start_shake_y_with) {
    shake(g, SHAKE_Y, (uint8_t)g->x, (uint8_t)g->y);
}

static bool claim_item(Game *g, uint8_t type) {
    find_item_slot(g);
    if (!g->z) {
        return false;
    }
    add_ram8(g, g->x + OBJ_ACTIVE, 1);
    set_ram8(g, g->x + OBJ_TYPE, type);
    return true;
}

static void place_item(Game *g) {
    set_ram16(g, g->x + OBJ_X, obj16(g, OBJ_X));
    set_ram16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
}

ROUTINE(drop_item_05) {
    if (claim_item(g, 5u)) {
        set_ram8(g, g->x + OBJ_PARAM, 0u);
        place_item(g);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(drop_nothing) {
    (void)g;
}

ROUTINE(drop_random_item) {
    uint8_t at = (uint8_t)((uint8_t)g->a * 8u - 1u);
    uint8_t roll = random8(g);
    bool more = true;
    while (more) {
        at++;
        uint8_t weight = rom8(g, DROP_RANDOM_ITEM_DATA + at);
        more = roll >= weight;
        roll = (uint8_t)(roll - weight);
    }
    set_a8(g, at & 7u);
    g->x = (uint8_t)((at & 7u) * 2u);
    switch (g->x) {
    case 2u: drop_small_health(g); break;
    case 4u: drop_large_health(g); break;
    case 6u: drop_small_weapon_energy(g); break;
    case 8u: drop_large_weapon_energy(g); break;
    case 10u: drop_extra_life_long(g); break;
    case 12u: drop_item_05(g); break;
    default: drop_nothing(g); break;
    }
}

ROUTINE(drop_large_weapon_energy) {
    uint16_t second = g->y;
    set_ram8(g, 0u, 0u);
    find_item_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 1u);
        set_near8(g, g->x + OBJ_PARAM, ram8(g, 0u));
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    }
    g->x = (uint8_t)g->x;
    g->y = (uint8_t)second;
}

ROUTINE(drop_small_weapon_energy) {
    uint16_t second = g->y;
    set_ram8(g, 0u, 1u);
    find_item_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 1u);
        set_near8(g, g->x + OBJ_PARAM, ram8(g, 0u));
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    }
    g->x = (uint8_t)g->x;
    g->y = (uint8_t)second;
}

ROUTINE(drop_large_health) {
    uint16_t second = g->y;
    set_ram8(g, 0u, 0u);
    find_item_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 2u);
        set_near8(g, g->x + OBJ_PARAM, ram8(g, 0u));
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    }
    g->x = (uint8_t)g->x;
    g->y = (uint8_t)second;
}

ROUTINE(drop_small_health) {
    uint16_t second = g->y;
    set_ram8(g, 0u, 2u);
    find_item_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 2u);
        set_near8(g, g->x + OBJ_PARAM, ram8(g, 0u));
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    }
    g->x = (uint8_t)g->x;
    g->y = (uint8_t)second;
}

ROUTINE(drop_extra_life_long) {
    uint16_t second = g->y;
    find_item_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 4u);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    }
    g->x = (uint8_t)g->x;
    g->y = (uint8_t)second;
}

ROUTINE(spawn_enemy_4a) {
    find_enemy_slot(g);
    if (g->z) {
        add_ram8(g, g->x + OBJ_ACTIVE, 1);
        set_ram8(g, g->x + OBJ_TYPE, 0x4Au);
        set_ram16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_ram16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}
