#include "helpers.h"

#define COLOUR_LINES 0x08D8u
#define COLOUR_LINES_2 0x0962u
#define SKY_COLOUR_LINES 0x01E200u

static void copy_table(Game *g, uint32_t target, uint32_t source, uint32_t size) {
    for (uint32_t i = 0u; i < size; i++) {
        set_ram8(g, target + i, rom8(g, source + i));
    }
}

ROUTINE(fade_last_scene_text) {
    add_ram8(g, WRAM_SCENE_VARS + 3u, -1);
    uint8_t index_3 = 0u;
    if (ram8(g, WRAM_SCENE_VARS + 3u) != 0u) {
        index_3 = (uint8_t)g->y;
    } else {
        set_ram8(g, WRAM_SCENE_VARS + 3u, 4u);
        set_obj8(g, OBJ_GROUP, 0x60u);
        set_obj8(g, OBJ_ATTR, 0xB3u);
        set_obj8(g, OBJ_LAYER, 0x0Cu);
        uint8_t index = 0u;
        uint8_t index_2 = rom8(g, FADE_LAST_SCENE_TEXT_DATA + ram8(g, WRAM_SCENE_VARS + 2u));
        do {
            set_ram8(g, 0x0340u + index, mem8(g, obj24(g, OBJ_GROUP) + index_2));
            index = index + 1u;
            index_2 = index_2 + 1u;
        } while (index != 0x20u);
        set_ram8(g, WRAM_PALETTE_DIRTY, 1u);
        add_ram8(g, WRAM_SCENE_VARS + 2u, 1);
        if (ram8(g, WRAM_SCENE_VARS + 2u) == 7u) {
            g->y = index_2;
            g->z = false;
            return;
        }
        if (ram8(g, WRAM_SCENE_VARS + 2u) != 1u) {
            index_3 = index_2;
        } else {
            play_sound_centred(g, 0x1Du);
            index_3 = index_2;
        }
    }
    g->y = index_3;
    g->z = true;
}

ROUTINE(spawn_ending_explosion) {
    set_obj16(g, OBJ_X, rom16(g, SPAWN_ENDING_EXPLOSION_DATA + (uint8_t)(obj8(g, 0x36u) << 2)) + ram16(g, WRAM_CAMERA_X));
    set_ram16(g, 0u, 0u);
    set_ram16(g, 2u, 0xFFE9u);
    set_ram16(g, 4u, rom16(g, SPAWN_ENDING_EXPLOSION_DATA_2 + (uint8_t)(obj8(g, 0x36u) << 2)));
    set_ram16(g, 6u, 0x002Fu);
    spawn_effect_near(g);
}

ROUTINE(opening_riot_spawn_lights) {
    uint16_t index = 0u;
    do {
        g->y = index;
        opening_riot_spawn_light(g);
        index = index + 3u;
    } while (index < 0x0018u);
    g->y = index;
}

ROUTINE(opening_riot_spawn_light) {
    uint16_t second = g->y;
    find_effect_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x10u);
        set_near8(g, g->x + OBJ_PARAM, rom8(g, OPENING_RIOT_SPAWN_LIGHT_PARAM + second));
        set_near8(g, g->x + OBJ_SUB_STATE, 0x1Eu);
        set_near8(g, g->x + OBJ_STEP, near8(g, g->x + OBJ_STEP) + 1u);
        set_near8(g, g->x + OBJ_ATTR, 0x3Fu);
        set_near16(g, g->x + OBJ_X, rom8(g, OPENING_RIOT_SPAWN_LIGHT_DATA + second) + ram16(g, WRAM_CAMERA_X));
        set_near16(g, g->x + OBJ_Y, rom8(g, OPENING_RIOT_SPAWN_LIGHT_DATA_2 + second) + ram16(g, WRAM_CAMERA_Y));
        set_near16(g, g->x + OBJ_SPAWN_FLAG, 0x1F55u);
    }
}

ROUTINE(opening_explode_low_at_random) {
    random(g);
    set_ram16(g, 0u, (uint8_t)g->a + ram16(g, WRAM_CAMERA_X));
    random(g);
    set_ram16(g, 2u, (((uint8_t)g->a & 0x0Fu) + ram16(g, WRAM_CAMERA_Y)) + 0x00C0u);
    if ((ram8(g, WRAM_TASK_FRAMES) & 0x0Fu) != 0u) {
        return;
    }
    set_ram16(g, 4u, 0x0508u);
    spawn_effect_at(g);
    play_sound_here(g, 0x23u);
}

ROUTINE(opening_explode_right_at_random) {
    random(g);
    set_ram16(g, 0u, (((uint8_t)g->a & 0x3Fu) + ram16(g, WRAM_CAMERA_X)) + 0x00B0u);
    random(g);
    set_ram16(g, 2u, (uint8_t)g->a + ram16(g, WRAM_CAMERA_Y));
    if ((ram8(g, WRAM_TASK_FRAMES) & 0x0Fu) != 0u) {
        g->a = ram8(g, WRAM_TASK_FRAMES) & 0x0Fu;
        return;
    }
    set_ram16(g, 4u, 0x0508u);
    spawn_effect_at(g);
    play_sound_here(g, 0x23u);
}

ROUTINE(opening_spawn_two_flyer_kinds) {
    uint16_t second = g->y;
    uint8_t index = 0u;
    if ((ram8(g, WRAM_TASK_FRAMES) & 7u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        random(g);
        set_a8(g, (uint8_t)g->a & 1u);
        g->y = (uint8_t)second;
        opening_spawn_flyer(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(opening_spawn_random_flyer) {
    uint16_t second = g->y;
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if ((ram8(g, WRAM_TASK_FRAMES) & 7u) != 0u) {
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    } else {
        random(g);
        set_a8(g, rom8(g, OPENING_SPAWN_RANDOM_FLYER_DATA + ((uint8_t)g->a & 0x0Fu)));
        g->y = (uint8_t)second;
        opening_spawn_flyer(g);
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    }
    g->x = index;
    g->y = index_2;
}

ROUTINE(opening_spawn_passing_carrier) {
    uint16_t second = g->y;
    if ((ram8(g, WRAM_TASK_FRAMES) & 0x3Fu) == 0u) {
        random(g);
        set_ram8(g, 0u, ((uint8_t)g->a & 3u) + 4u);
        find_enemy_slot(g);
        if (g->z) {
            set_near8(g, g->x, near8(g, g->x) + 1u);
            set_near8(g, g->x + OBJ_TYPE, 0x14u);
            set_near8(g, g->x + OBJ_PARAM, ram8(g, 0u));
        }
    }
    g->y = (uint8_t)second;
}

ROUTINE(opening_spawn_flyer) {
    uint16_t second = g->y;
    set_ram16(g, 0u, (uint8_t)g->a);
    find_effect_slot(g);
    uint16_t slot = g->x;
    uint16_t index_2 = 0u;
    uint8_t value_2 = 0u;
    uint8_t value_3 = 0u;
    if (!g->z) {
        value_2 = high_byte(g->a);
        value_3 = (uint8_t)g->a;
        index_2 = second;
    } else {
        set_near8(g, slot, near8(g, slot) + 1u);
        set_near8(g, slot + OBJ_TYPE, 0x10u);
        set_near8(g, slot + OBJ_PARAM, ram8(g, 0u) + 0x26u);
        set_near8(g, slot + OBJ_SUB_STATE, 0x1Cu);
        set_near8(g, slot + OBJ_ATTR, 0x20u);
        set_near16(g, slot + OBJ_X_SPEED, rom16(g, OPENING_SPAWN_FLYER_X_SPEED + (uint16_t)(ram8(g, 0u) << 2)));
        set_near16(g, slot + OBJ_Y_SPEED, rom16(g, OPENING_SPAWN_FLYER_Y_SPEED + (uint16_t)(ram8(g, 0u) << 2)));
        uint16_t index = 0u;
        uint16_t value = 0u;
        if ((int16_t)((ram8(g, 0u) << 2) - 8u) >= 0) {
            value = 0x00E0u;
            index = 0x0080u;
        } else {
            value = 0xFFF0u;
            index = 0xFF80u;
        }
        set_near16(g, slot + OBJ_Y, value + ram16(g, WRAM_CAMERA_Y));
        random(g);
        set_ram16(g, 0u, (uint8_t)g->a);
        set_near16(g, slot + OBJ_X, (index + ram16(g, WRAM_CAMERA_X)) + ram16(g, 0u));
        value_2 = high_byte(near16(g, slot + OBJ_X));
        value_3 = near16(g, slot + OBJ_X);
        index_2 = index;
    }
    g->a = (value_2 << 8) | value_3;
    g->x = (uint8_t)slot;
    g->y = (uint8_t)index_2;
}

ROUTINE(ending_start_colour_subtract) {
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0x84u);
    copy_table(g, COLOUR_LINES, ENDING_START_COLOUR_SUBTRACT_DATA, 7u);
    copy_table(g, COLOUR_LINES_2, ENDING_START_COLOUR_SUBTRACT_DATA_2, 0x49u);
}

ROUTINE(ending_clear_colour_lines) {
    for (uint32_t i = 0u; i < 0x0Fu; i++) {
        set_ram8(g, SKY_COLOUR_LINES + i, 0xE0u);
    }
}

ROUTINE(play_random_explosion_sound) {
    uint8_t roll = random8(g);
    g->x = (roll & 1u) ? 0x23u : 0x26u;
    play_sound_here(g, (uint8_t)g->x);
}

ROUTINE(spawn_effect_near) {
    random(g);
    set_ram16(g, 0x0004u, g->a & ram16(g, 0x0004u));
    set_ram16(g, 0x0000u, (uint16_t)(obj16(g, OBJ_X) + ram16(g, 0x0000u) + ram16(g, 0x0004u)));
    random(g);
    set_ram16(g, 0x0006u, g->a & ram16(g, 0x0006u));
    set_ram16(g, 0x0002u, (uint16_t)(obj16(g, OBJ_Y) + ram16(g, 0x0002u) + ram16(g, 0x0006u)));
    set_ram16(g, 0x0004u, 0x0508u);
    spawn_effect_at(g);
}
