#include "helpers.h"

ROUTINE(update_black_hole) {
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: black_hole_run(g); break;
    case 2u: black_hole_star_run(g); break;
    case 4u: black_hole_dust_run(g); break;
    default: break;
    }
}

ROUTINE(black_hole_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: black_hole_open(g); break;
    case 2u: black_hole_grow(g); break;
    case 4u: black_hole_hold(g); break;
    case 6u: black_hole_shrink(g); break;
    default: break;
    }
}

ROUTINE(black_hole_open) {
    uint8_t index = 0x72u;
    do {
        set_ram16(g, 0x1E100u + index, 0xFFFFu);
        set_ram16(g, 0x1E200u + index, 0u);
        index = index - 2u;
    } while ((index & 0x80u) == 0u);
    set_ram16(g, WRAM_PALETTE, 0u);
    set_ram8(g, WRAM_PALETTE_DIRTY, 1u);
    uint8_t index_2 = obj8(g, OBJ_Y);
    uint8_t index_3 = 0x1Bu;
    do {
        set_ram8(g, 0x1E100u + index_2, obj8(g, OBJ_X) + rom8(g, BLACK_HOLE_OPEN_DATA + index_3));
        index_2 = index_2 - 1u;
        index_3 = index_3 - 1u;
    } while (index_3 != 0u);
    uint8_t index_4 = obj8(g, OBJ_Y);
    uint8_t index_5 = 0x1Bu;
    do {
        set_ram8(g, 0x1E100u + index_4, obj8(g, OBJ_X) + rom8(g, BLACK_HOLE_OPEN_DATA + index_5));
        index_4 = index_4 + 1u;
        index_5 = index_5 - 1u;
    } while (index_5 != 0u);
    uint8_t index_6 = obj8(g, OBJ_Y);
    uint8_t index_7 = 0x1Bu;
    do {
        set_ram8(g, 0x1E200u + index_6, obj8(g, OBJ_X) - rom8(g, BLACK_HOLE_OPEN_DATA + index_7));
        index_6 = index_6 - 1u;
        index_7 = index_7 - 1u;
    } while (index_7 != 0u);
    uint8_t index_8 = obj8(g, OBJ_Y);
    uint8_t index_9 = 0x1Bu;
    do {
        set_ram8(g, 0x1E200u + index_8, obj8(g, OBJ_X) - rom8(g, BLACK_HOLE_OPEN_DATA + index_9));
        index_8 = index_8 + 1u;
        index_9 = index_9 - 1u;
    } while (index_9 != 0u);
    set_ram8(g, 0x08EDu, 1u);
    set_ram8(g, 0x08F4u, 1u);
    set_obj8(g, OBJ_Y_ACCEL, 0x50u);
    play_sound_centred(g, 0x71u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    g->y = index_9;
}

ROUTINE(black_hole_grow) {
    add_obj8(g, OBJ_Y_ACCEL, -1);
    if (obj8(g, OBJ_Y_ACCEL) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
    uint8_t index = 0u;
    uint8_t index_2 = 0x58u;
    do {
        if (ram8(g, 0x1E100u + index) != 0u) {
            add_ram8(g, 0x1E100u + index, -1);
        }
        if (ram8(g, 0x1E200u + index) != 0xFFu) {
            add_ram8(g, 0x1E200u + index, 1);
        }
        index = index + 1u;
        index_2 = index_2 - 1u;
    } while ((index_2 & 0x80u) == 0u);
    g->y = index_2;
}

ROUTINE(black_hole_hold) {
    if (ram8(g, WRAM_SCENE_VARS + 1u) == 4u) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
    }
    if ((ram8(g, WRAM_FRAME_COUNTER) & 3u) == 0u) {
        black_hole_spawn_dust(g);
    }
}

ROUTINE(black_hole_shrink) {
    uint8_t index = 0u;
    uint8_t index_2 = 0x58u;
    do {
        if (ram8(g, 0x1E100u + index) != 0xFFu) {
            add_ram8(g, 0x1E100u + index, 1);
        }
        if (ram8(g, 0x1E200u + index) != 0u) {
            add_ram8(g, 0x1E200u + index, -1);
        }
        index = index + 1u;
        index_2 = index_2 - 1u;
    } while ((index_2 & 0x80u) == 0u);
    if (ram8(g, 0x1E100u + obj8(g, OBJ_Y)) < obj8(g, OBJ_X)) {
        g->y = index_2;
        return;
    }
    set_ram8(g, 0x08EDu, 0u);
    set_ram8(g, 0x08F4u, 0u);
    g->y = index_2;
    remove_object(g);
}

ROUTINE(black_hole_star_run) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: black_hole_star_start(g); break;
    case 2u: black_hole_star_fall_in(g); break;
    case 4u: black_hole_star_remove(g); break;
    default: break;
    }
}

ROUTINE(black_hole_star_start) {
    set_ram16(g, 4u, ram16(g, 0x1CD92u));
    set_ram16(g, 6u, ram16(g, 0x1CD94u));
    set_ram16(g, 0u, obj16(g, OBJ_X));
    set_ram16(g, 2u, obj16(g, OBJ_Y));
    direction_between(g);
    set_obj16(g, OBJ_X_SPEED, rom16(g, SLOW_DIRECTION_X_SPEEDS + (uint8_t)((uint8_t)g->a << 2)));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, SLOW_DIRECTION_Y_SPEEDS + (uint8_t)((uint8_t)g->a << 2)));
    set_obj8(g, OBJ_STATE, 2u);
    random(g);
    start_anim(g, rom8(g, BLACK_HOLE_STAR_START_DATA + ((uint8_t)g->a & 3u)));
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(black_hole_star_fall_in) {
    move_object(g);
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x0Fu) == 0u) {
        uint16_t value = 0u;
        if ((obj16(g, OBJ_X_SPEED) & 0x8000u) == 0u) {
            value = obj16(g, OBJ_X_SPEED) >> 2;
        } else {
            value = (obj16(g, OBJ_X_SPEED) >> 2) | 0xC000u;
        }
        set_obj16(g, OBJ_X_SPEED, value + obj16(g, OBJ_X_SPEED));
        uint16_t value_2 = 0u;
        if ((obj16(g, OBJ_Y_SPEED) & 0x8000u) == 0u) {
            value_2 = obj16(g, OBJ_Y_SPEED) >> 2;
        } else {
            value_2 = (obj16(g, OBJ_Y_SPEED) >> 2) | 0xC000u;
        }
        set_obj16(g, OBJ_Y_SPEED, value_2 + obj16(g, OBJ_Y_SPEED));
    }
    if (ram16(g, 0x1CD94u) >= obj16(g, OBJ_Y)) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    if ((ram8(g, WRAM_TASK_FRAMES) & 1u) == 0u) {
        return;
    }
    draw_on_screen(g);
}

ROUTINE(black_hole_star_remove) {
    remove_object(g);
}

ROUTINE(black_hole_dust_run) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: black_hole_dust_start(g); break;
    case 2u: black_hole_dust_fly(g); break;
    default: break;
    }
}

ROUTINE(black_hole_dust_start) {
    set_obj8(g, OBJ_Y_ACCEL, 0x0Cu);
    random(g);
    set_obj16(g, OBJ_X, rom16(g, BLACK_HOLE_DUST_START_DATA + (uint8_t)(((uint8_t)g->a & 0x0Fu) << 2)) + ram16(g, 0x1CD92u));
    set_obj16(g, OBJ_Y, rom16(g, BLACK_HOLE_DUST_START_DATA_2 + (uint8_t)(((uint8_t)g->a & 0x0Fu) << 2)) + ram16(g, 0x1CD94u));
    set_obj16(g, OBJ_X_SPEED, rom16(g, BLACK_HOLE_DUST_START_DATA_3 + (uint8_t)(((uint8_t)g->a & 0x0Fu) << 2)));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, BLACK_HOLE_DUST_START_DATA_4 + (uint8_t)(((uint8_t)g->a & 0x0Fu) << 2)));
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SPRITE_SET, 0x5Bu);
    g->a = (rom8(g, BLACK_HOLE_DUST_START_DATA_4 + 1u + (uint8_t)(((uint8_t)g->a & 0x0Fu) << 2)) << 8) | 0x0Eu;
    set_anim(g);
}

ROUTINE(black_hole_dust_fly) {
    add_obj8(g, OBJ_Y_ACCEL, -1);
    if (obj8(g, OBJ_Y_ACCEL) == 0u) {
        remove_object(g);
        return;
    }
    move_object(g);
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(black_hole_spawn_dust) {
    uint16_t second = g->y;
    find_effect_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x23u);
        set_near8(g, g->x + OBJ_PARAM, 4u);
        set_near8(g, g->x + OBJ_ATTR, 0x29u);
        set_near8(g, g->x + OBJ_TILE_BASE, 0u);
    }
    g->y = (uint8_t)second;
}
