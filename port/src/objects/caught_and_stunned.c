#include "helpers.h"

#define STUN_DAMAGE 0x33u
#define STUN_BOMB 0x33u
#define BOMB_CARRIES_WORD 0x40u
#define SLASHED 0x40u
#define PALETTE_BITS 0x0Eu
#define PARASITIC_BOMB 0x04u
#define TORNADO_FANG 0x10u

ROUTINE(run_gravity_well_catch) {
    set_ram8(g, 0u, (obj8(g, 0x33u) & 0x18u) >> 2);
    switch ((uint8_t)(((obj8(g, 0x33u) & 7u) - 1u) << 1)) {
    case 0u: gravity_well_pull(g); break;
    case 2u: gravity_well_shake(g); break;
    case 4u: gravity_well_tremble(g); break;
    case 6u: gravity_well_lift(g); break;
    case 8u: gravity_well_ignore(g); return;
    default: break;
    }
    if (g->c) {
        draw_on_screen(g);
    }
    check_far_off_screen(g);
    if (g->c) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, 0x33u, obj8(g, 0x33u) & 0xBFu);
    }
}

ROUTINE(gravity_well_pull) {
    switch (ram8(g, 0u)) {
    case 0u: gravity_well_catch_begin(g); break;
    case 2u: gravity_well_pull_slow(g); break;
    case 4u: gravity_well_pull_in(g); break;
    default: break;
    }
}

ROUTINE(gravity_well_catch_begin) {
    set_obj8(g, OBJ_INVULNERABLE, 0x1Eu);
    set_obj8(g, 0x33u, obj8(g, 0x33u) & 0xE7u);
    set_obj8(g, 0x33u, obj8(g, 0x33u) | 0x88u);
    g->c = true;
}

ROUTINE(gravity_well_pull_slow) {
    check_gravity_well_active(g);
    if (!g->c) {
        set_obj8(g, OBJ_STATE, 8u);
        set_obj8(g, OBJ_INVULNERABLE, 0u);
        g->c = true;
        return;
    }
    add_obj8(g, OBJ_INVULNERABLE, -1);
    if (obj8(g, OBJ_INVULNERABLE) == 0u) {
        set_obj8(g, 0x33u, obj8(g, 0x33u) & 0xE7u);
        set_obj8(g, 0x33u, obj8(g, 0x33u) | 0x10u);
        set_obj8(g, OBJ_INVULNERABLE, 0x1Eu);
    }
    gravity_well_find_direction(g);
    set_ram16(g, 4u, rom16(g, SLOW_DIRECTION_X_SPEEDS + g->x) >> 2);
    set_ram16(g, 6u, rom16(g, SLOW_DIRECTION_Y_SPEEDS + g->x) >> 2);
    gravity_well_move(g);
    g->c = true;
}

ROUTINE(gravity_well_pull_in) {
    add_obj8(g, OBJ_INVULNERABLE, -1);
    if (obj8(g, OBJ_INVULNERABLE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        g->c = false;
        return;
    }
    gravity_well_find_direction(g);
    uint16_t slot = g->x;
    set_ram16(g, 8u, 0u);
    if ((int16_t)(obj8(g, OBJ_INVULNERABLE) - 0x0016u) >= 0) {
        if (obj8(g, OBJ_INVULNERABLE) == 0x16u) {
            set_ram16(g, 8u, 2u);
        }
        set_ram16(g, 4u, rom16(g, SLOW_DIRECTION_X_SPEEDS + slot));
        set_ram16(g, 6u, rom16(g, SLOW_DIRECTION_Y_SPEEDS + slot));
    } else if ((int16_t)(obj8(g, OBJ_INVULNERABLE) - 0x000Eu) >= 0) {
        if (obj8(g, OBJ_INVULNERABLE) == 0x0Eu) {
            add_ram16(g, 8u, 1);
        }
        set_ram16(g, 4u, rom16(g, DIRECTION_X_SPEEDS + slot));
        set_ram16(g, 6u, rom16(g, DIRECTION_Y_SPEEDS + slot));
    } else {
        set_ram16(g, 4u, rom16(g, DIRECTION_X_SPEEDS + slot) << 1);
        set_ram16(g, 6u, rom16(g, DIRECTION_Y_SPEEDS + slot) << 1);
    }
    gravity_well_move(g);
    if (ram16(g, 8u) == 0u) {
        g->y = slot;
        gravity_well_flicker(g);
        return;
    }
    g->y = slot;
    gravity_well_drop_debris(g);
    gravity_well_flicker(g);
}

ROUTINE(gravity_well_flicker) {
    if ((obj8(g, OBJ_INVULNERABLE) & 1u) == 0u) {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
        g->c = true;
        return;
    }
    restore_own_palette(g);
    g->c = true;
}

ROUTINE(gravity_well_drop_debris) {
    uint16_t second = g->y;
    uint8_t index = 0u;
    if ((int16_t)(g->dp - 0x1318u) >= 0) {
        index = (uint8_t)g->y;
    } else {
        g->a = (high_byte(g->dp) << 8) | (ram8(g, 8u) | 0x80u);
        spawn_own_debris(g);
        if (g->c) {
            index = second;
        } else {
            uint16_t value = ram16(g, 2u);
            gravity_well_find_direction(g);
            set_near16(g, value + OBJ_X_SPEED, rom16(g, SLOW_DIRECTION_X_SPEEDS + g->x) << 1);
            set_near16(g, value + OBJ_Y_SPEED, rom16(g, SLOW_DIRECTION_Y_SPEEDS + g->x) << 1);
            set_near16(g, value + OBJ_Y_ACCEL, 0u);
            index = value;
        }
    }
    g->y = index;
}

ROUTINE(gravity_well_shake) {
    switch (ram8(g, 0u)) {
    case 0u: gravity_well_catch_begin(g); break;
    case 2u: gravity_well_shake_run(g); break;
    case 4u: gravity_well_shake_blink(g); break;
    default: break;
    }
}

ROUTINE(gravity_well_shake_run) {
    check_gravity_well_active(g);
    if (!g->c) {
        set_obj8(g, OBJ_STATE, 8u);
        set_obj8(g, OBJ_INVULNERABLE, 0u);
        g->c = true;
        return;
    }
    add_obj8(g, OBJ_INVULNERABLE, -1);
    if (obj8(g, OBJ_INVULNERABLE) == 0u) {
        set_obj8(g, 0x33u, obj8(g, 0x33u) & 0xE7u);
        set_obj8(g, 0x33u, obj8(g, 0x33u) | 0x10u);
        set_obj8(g, OBJ_INVULNERABLE, 0x1Eu);
        gravity_well_shake_step(g);
        return;
    }
    set_ram8(g, 8u, 0u);
    set_ram8(g, 9u, 0u);
    if (obj8(g, OBJ_INVULNERABLE) == 0x16u) {
        add_ram8(g, 8u, 1);
    } else {
        if (obj8(g, OBJ_INVULNERABLE) != 0x0Eu) {
            gravity_well_shake_step(g);
            return;
        }
        set_ram8(g, 8u, 2u);
    }
    gravity_well_drop_debris(g);
    gravity_well_shake_step(g);
}

ROUTINE(gravity_well_shake_step) {
    if ((obj8(g, 0x33u) & 0x20u) != 0u) {
        set_obj16(g, OBJ_Y, rom16(g, GRAVITY_WELL_SHAKE_STEP_DATA + (uint16_t)((ram8(g, WRAM_FRAME_COUNTER) & 3u) << 1)) + obj16(g, OBJ_Y));
        g->c = true;
        return;
    }
    set_obj16(g, OBJ_X, rom16(g, GRAVITY_WELL_SHAKE_STEP_DATA + (uint16_t)((ram8(g, WRAM_FRAME_COUNTER) & 3u) << 1)) + obj16(g, OBJ_X));
    g->c = true;
}

ROUTINE(gravity_well_shake_blink) {
    add_obj8(g, OBJ_INVULNERABLE, -1);
    if (obj8(g, OBJ_INVULNERABLE) != 0u) {
        gravity_well_shake_step(g);
        gravity_well_flicker(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    g->c = false;
}

ROUTINE(gravity_well_tremble) {
    switch (ram8(g, 0u)) {
    case 0u: gravity_well_catch_begin(g); break;
    case 2u: gravity_well_tremble_run(g); break;
    default: break;
    }
}

ROUTINE(gravity_well_tremble_run) {
    check_gravity_well_active(g);
    if (g->c) {
        gravity_well_shake_step(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 8u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    g->c = true;
}

ROUTINE(gravity_well_lift) {
    switch (ram8(g, 0u)) {
    case 0u: gravity_well_lift_begin(g); break;
    case 2u: gravity_well_shake_run(g); break;
    case 4u: gravity_well_lift_rise(g); break;
    default: break;
    }
}

ROUTINE(gravity_well_lift_begin) {
    set_obj8(g, 0x33u, obj8(g, 0x33u) | 0x40u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0xC0u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    gravity_well_catch_begin(g);
}

ROUTINE(gravity_well_lift_rise) {
    check_far_off_screen(g);
    if (g->c) {
        g->c = false;
        return;
    }
    move_brake_both_signed(g);
    g->c = true;
}

ROUTINE(gravity_well_ignore) {
    check_gravity_well_active(g);
    if (!g->c) {
        add_obj8(g, OBJ_STATE, 2);
    }
}

ROUTINE(gravity_well_find_direction) {
    set_ram16(g, 4u, ram16(g, 0x10DDu));
    set_ram16(g, 6u, ram16(g, 0x10E0u));
    set_ram16(g, 0u, obj16(g, OBJ_X));
    set_ram16(g, 2u, obj16(g, OBJ_Y));
    direction_between(g);
    g->x = ((uint8_t)g->a & 0x1Fu) << 2;
}

ROUTINE(gravity_well_move) {
    if ((ram16(g, 4u) & 0xE000u) != 0u) {
        set_ram16(g, 4u, ram16(g, 4u) | 0xC000u);
    }
    if ((ram16(g, 6u) & 0xE000u) != 0u) {
        set_ram16(g, 6u, ram16(g, 6u) | 0xC000u);
    }
    uint16_t x_sub = obj16(g, OBJ_X_SUB);
    set_obj16(g, OBJ_X_SUB, x_sub + ram16(g, 4u));
    uint8_t value = 0u;
    if ((ram8(g, 5u) & 0x80u) == 0u) {
        value = 0u;
    } else {
        value = 0xFFu;
    }
    uint8_t value_3 = (value + obj8(g, OBJ_X + 1u)) + (((uint32_t)x_sub + ram16(g, 4u) > 0xFFFFu) ? 1u : 0u);
    set_obj8(g, OBJ_X + 1u, value_3);
    uint16_t y_sub = obj16(g, OBJ_Y_SUB);
    set_obj16(g, OBJ_Y_SUB, y_sub - ram16(g, 6u));
    set_ram8(g, 0u, 0u);
    if ((ram8(g, 7u) & 0x80u) != 0u) {
        add_ram8(g, 0u, -1);
    }
    uint8_t value_2 = (obj8(g, OBJ_Y + 1u) - ram8(g, 0u)) - ((y_sub < ram16(g, 6u)) ? 1u : 0u);
    set_obj8(g, OBJ_Y + 1u, value_2);
}

ROUTINE(gravity_well_unused_return) {
    (void)g;
}

ROUTINE(check_gravity_well_active) {
    if ((ram8(g, 0x10E2u) == 0x15u || (ram8(g, 0x10E2u) == 0x0Cu && ram8(g, 0x10E6u) != 0u)) && ram8(g, 0x10D8u) != 0u && ram8(g, 0x1108u) == 0u) {
        g->c = true;
        return;
    }
    g->c = false;
}

static void end_stun(Game *g) {
    set_obj8(g, OBJ_HEALTH, obj8(g, OBJ_HEALTH) & (uint8_t)~SLASHED);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_STATE, 2u);
}

static void die_stunned(Game *g) {
    set_obj8(g, OBJ_HEALTH, 0u);
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

static void flash(Game *g) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & (uint8_t)~PALETTE_BITS);
}

static void take_slash(Game *g) {
    uint8_t health = (obj8(g, OBJ_HEALTH) & 0x3Fu) - obj8(g, STUN_DAMAGE);
    set_obj8(g, OBJ_HEALTH, health);
    if (health == 0u || (health & 0x80u) != 0u) {
        die_stunned(g);
        return;
    }
    set_obj8(g, OBJ_INVULNERABLE, 0x20u);
    flash(g);
}

static void wait_out_stun(Game *g) {
    if ((obj8(g, OBJ_HEALTH) & SLASHED) != 0u) {
        take_slash(g);
        return;
    }
    add_obj8(g, OBJ_INVULNERABLE, -1);
    if ((obj8(g, OBJ_INVULNERABLE) & 0x80u) != 0u) {
        end_stun(g);
    }
}

static void take_drilling(Game *g) {
    add_obj8(g, OBJ_INVULNERABLE, -1);
    if (obj8(g, OBJ_INVULNERABLE) == 0u) {
        if (obj8(g, OBJ_HEALTH) == 0u) {
            die_stunned(g);
        } else {
            set_obj8(g, OBJ_STATE, 2u);
        }
        return;
    }
    take_shot_hits(g);
    if (g->z || g->v) {
        return;
    }
    if (g->n) {
        die_stunned(g);
    } else {
        flash(g);
    }
}

static bool follow_bomb(Game *g) {
    if (obj8(g, STUN_BOMB) == 0u) {
        end_stun(g);
        return true;
    }
    uint16_t bomb = obj16(g, STUN_BOMB);
    if ((near8(g, bomb) & BOMB_CARRIES_WORD) != 0u) {
        set_obj16(g, OBJ_X, near16(g, bomb + OBJ_X));
        set_obj16(g, OBJ_Y, near16(g, bomb + OBJ_Y));
        return true;
    }
    uint8_t bomb_visible = near8(g, bomb + OBJ_VISIBLE);
    set_obj8(g, OBJ_SUB_STATE, bomb_visible);
    if (bomb_visible == 0u) {
        return false;
    }
    set_obj8(g, OBJ_X, near8(g, bomb + OBJ_X));
    set_obj8(g, OBJ_Y, near8(g, bomb + OBJ_Y));
    return true;
}

static void run_stun(Game *g, bool undrawn) {
    set_ram8(g, WRAM_PASSWORD_RESULT, undrawn ? 1u : 0u);
    restore_own_palette(g);
    switch (ram8(g, WRAM_PLAYER_WEAPON)) {
    case PARASITIC_BOMB:
        if (!follow_bomb(g)) {
            set_obj8(g, OBJ_STATE, 4u);
            return;
        }
        break;
    case TORNADO_FANG: take_drilling(g); break;
    default: wait_out_stun(g); break;
    }
    if (undrawn) {
        return;
    }
    draw_on_screen(g);
    check_far_off_screen(g);
    if (g->c) {
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(run_enemy_stun) {
    run_stun(g, false);
}

ROUTINE(run_enemy_stun_undrawn) {
    run_stun(g, true);
}

ROUTINE(restore_own_palette_long) {
    restore_own_palette(g);
}

ROUTINE(restore_own_palette) {
    uint8_t index = 0u;
    uint8_t value = 0u;
    if (g->dp < 0x1318u) {
        set_ram8(g, 0u, obj8(g, OBJ_TYPE) - 1u);
        uint8_t value_2 = ram8(g, 0x18300u + rom8(g, RESTORE_OWN_PALETTE_DATA + (uint8_t)((ram8(g, 0u) << 2) + ram8(g, 0u)))) & 0x0Eu;
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | value_2);
        value = value_2;
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_GROUP));
        value = obj8(g, OBJ_GROUP);
        index = (uint8_t)g->y;
    }
    g->a = (high_byte(g->dp) << 8) | value;
    g->y = index;
}
