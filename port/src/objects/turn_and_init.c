#include "helpers.h"

ROUTINE(turn_toward_direction) {
    uint8_t value = 0u;
    if (((ram8(g, 0u) - ram8(g, 2u)) & 0x0Fu) != 0u && ((ram8(g, 0u) - ram8(g, 2u)) & 0x10u) != 0u) {
        value = ram8(g, 2u) - 1u;
    } else {
        value = ram8(g, 2u) + 1u;
    }
    set_a8(g, value & 0x1Fu);
}

ROUTINE(object_face_player) {
    uint16_t value = ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X);
    if ((value & 0x8000u) == 0u) {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x40u);
    } else {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xBFu);
    }
    g->a = (high_byte(value) << 8) | 0x40u;
}

ROUTINE(init_object_as) {
    set_ram16(g, 0u, (uint8_t)g->a - 1u);
    set_ram16(g, 0u, (ram16(g, 0u) << 2) + ram16(g, 0u));
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_STATE, 2u);
    g->x = ram16(g, 0u);
    load_object_stats(g);
}

ROUTINE(init_object) {
    set_obj16(g, OBJ_INVULNERABLE, 0u);
    set_ram16(g, 0u, obj8(g, OBJ_TYPE) - 1u);
    uint16_t value_2 = ram16(g, 0u);
    uint16_t value = ram16(g, 0u) << 2;
    set_ram16(g, 0u, value + value_2);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_STATE, 2u);
    g->x = ram16(g, 0u);
    g->c = (uint32_t)value + value_2 > 0xFFFFu;
    load_object_stats(g);
}

ROUTINE(load_object_stats) {
    set_obj8(g, OBJ_DAMAGE, rom8(g, LOAD_OBJECT_STATS_DATA_2 + g->x));
    set_obj8(g, OBJ_HEALTH, rom8(g, LOAD_OBJECT_STATS_DATA_3 + g->x));
    set_obj8(g, OBJ_WEAKNESS, rom8(g, LOAD_OBJECT_STATS_DATA_4 + g->x));
    set_obj8(g, OBJ_SPRITE_SET, rom8(g, LOAD_OBJECT_STATS_DATA + g->x));
    set_obj8(g, OBJ_TILE_BASE, ram8(g, 0x18200u + rom8(g, RESTORE_OWN_PALETTE_DATA + g->x)));
    set_obj8(g, OBJ_ATTR, ram8(g, 0x18300u + rom8(g, RESTORE_OWN_PALETTE_DATA + g->x)));
    set_obj8(g, OBJ_GROUP, 0u);
    g->a = obj8(g, OBJ_ATTR);
    g->y = (uint8_t)g->y;
}

ROUTINE(spawn_blast_here) {
    set_ram16(g, 0u, 0u);
    set_ram16(g, 2u, 0u);
    spawn_rex_missile_smoke(g);
}

ROUTINE(spawn_rex_missile_smoke) {
    uint16_t second = g->y;
    find_effect_slot(g);
    uint16_t index = 0u;
    if (!g->z) {
        index = second;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x10u);
        set_near8(g, g->x + OBJ_STATE, 2u);
        set_near8(g, g->x + OBJ_LAYER, 2u);
        set_near8(g, g->x + OBJ_SPRITE_SET, 0x17u);
        set_near8(g, g->x + OBJ_ATTR, 0x34u);
        set_near8(g, g->x + OBJ_TILE_BASE, 0u);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X) + ram16(g, 0u));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) + ram16(g, 2u));
        uint16_t own_page = g->dp;
        g->dp = g->x;
        g->a = (high_byte(g->x) << 8) | 0u;
        set_anim(g);
        g->dp = own_page;
        index = g->y;
    }
    g->y = (uint8_t)index;
}

ROUTINE(restore_boss_palettes) {
    uint8_t index_2 = 0u;
    if ((ram8(g, WRAM_TASK_FRAMES) & 7u) != 0u) {
        index_2 = (uint8_t)g->y;
    } else {
        uint8_t index = 0u;
        if ((ram8(g, WRAM_SCENE_VARS + 4u) & 1u) != 0u) {
            index = (uint8_t)g->y;
        } else {
            restore_boss_back_palette(g);
            index = (uint8_t)g->y;
        }
        if ((ram8(g, WRAM_SCENE_VARS + 4u) & 2u) != 0u) {
            index_2 = index;
        } else {
            restore_boss_sprite_palette(g);
            index_2 = (uint8_t)g->y;
        }
    }
    g->y = index_2;
}

ROUTINE(restore_boss_back_palette) {
    set_ram16(g, 8u, 0x0070u);
    g->x = 0x0020u;
    step_palette_to_target(g);
    if (!g->c) {
        set_ram8(g, WRAM_SCENE_VARS + 4u, ram8(g, WRAM_SCENE_VARS + 4u) | 1u);
    }
    g->y = (uint8_t)g->y;
}

ROUTINE(restore_boss_sprite_palette) {
    set_ram16(g, 8u, 0x0020u);
    g->x = 0x0180u;
    step_palette_to_target(g);
    if (!g->c) {
        set_ram8(g, WRAM_SCENE_VARS + 4u, ram8(g, WRAM_SCENE_VARS + 4u) | 2u);
    }
    g->y = (uint8_t)g->y;
}

ROUTINE(set_talking_anim) {
    if (ram8(g, WRAM_MESSAGE_RUNNING) != 2u || ram8(g, WRAM_MESSAGE_CUE) != ram8(g, 2u) || ram8(g, WRAM_MESSAGE_PAUSED) == ram8(g, WRAM_SCENE_VARS + 3u)) {
        return;
    }
    uint8_t value = 0u;
    if (ram8(g, WRAM_SCENE_VARS + 3u) != 0u) {
        set_ram8(g, WRAM_SCENE_VARS + 3u, ram8(g, WRAM_MESSAGE_PAUSED));
        value = ram8(g, 1u);
    } else {
        set_ram8(g, WRAM_SCENE_VARS + 3u, ram8(g, WRAM_MESSAGE_PAUSED));
        value = ram8(g, 0u);
    }
    start_anim(g, value);
}

ROUTINE(check_stage_weapon_owned) {
    if (ram8(g, WRAM_SUB_TANKS + 4u + rom8(g, CHECK_STAGE_WEAPON_OWNED_DATA + ram8(g, WRAM_STAGE))) == 0u) {
        g->c = false;
        return;
    }
    g->c = true;
}
