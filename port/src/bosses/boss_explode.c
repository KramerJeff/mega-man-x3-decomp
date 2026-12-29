#include "helpers.h"

#define EXPLODE_TIMER 0x35u
#define FLASH_TASK_STATE 0x0058u

static void health_left(Game *g, void (*action)(Game *)) {
    uint8_t health = ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu;
    set_a8(g, health);
    if (health != 0u) {
        action(g);
    }
}

ROUTINE(boss_explode) {
    set_ram8(g, WRAM_PAUSE_OFF, 0x7Fu);
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: boss_explode_pause(g); break;
    case 2u: boss_explode_flash(g); break;
    case 4u: boss_explode_done(g); break;
    default: break;
    }
}

ROUTINE(boss_explode_pause) {
    g->x = obj8(g, OBJ_STEP);
    switch (obj8(g, OBJ_STEP)) {
    case 0u: boss_explode_freeze(g); break;
    case 2u: boss_explode_wait(g); break;
    default: break;
    }
    if (ram8(g, WRAM_CLEAR_ENEMIES) != 0u) {
        return;
    }
    if (ram8(g, WRAM_BACK_LAYER_OFFSET_Y + 6u) == 0u) {
        draw_on_screen(g);
        return;
    }
    if (ram8(g, WRAM_BACK_LAYER_BUSY) == 0u) {
        set_ram16(g, WRAM_BACK_LAYER_LAST_X, ram16(g, WRAM_BACK_LAYER_X));
        set_ram16(g, WRAM_BACK_LAYER_LAST_Y, ram16(g, WRAM_BACK_LAYER_Y));
        set_ram16(g, WRAM_BACK_LAYER_OBJECT, g->dp);
    }
    g->x = (uint8_t)g->x;
    g->y = (uint8_t)g->y;
}

ROUTINE(boss_explode_freeze) {
    freeze_for_boss_death(g);
    set_a8(g, 0xF6u);
    g->y = 3u;
    sound_queue_long(g);
    set_obj8(g, EXPLODE_TIMER, 0x3Cu);
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(boss_explode_wait) {
    add_obj8(g, 0x35u, -1);
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (obj8(g, 0x35u) != 0u) {
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    } else {
        unfreeze_after_boss_death(g);
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj8(g, OBJ_STEP, 0u);
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    }
    g->x = index;
    g->y = index_2;
}

ROUTINE(boss_explode_flash) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: boss_explode_flash_start(g); break;
    case 2u: boss_explode_flash_whiten(g); break;
    case 4u: boss_explode_flash_end(g); break;
    default: break;
    }
}

ROUTINE(boss_explode_flash_start) {
    uint16_t second = g->y;
    g->a = 0x96F6u;
    g->x = 0x0020u;
    task_start_long(g);
    set_obj8(g, OBJ_STEP, 2u);
    set_obj8(g, 0x36u, 1u);
    if (ram8(g, WRAM_CLEAR_ENEMIES) != 0u) {
        return;
    }
    if (ram8(g, WRAM_BACK_LAYER_OFFSET_Y + 6u) == 0u) {
        draw_on_screen(g);
        return;
    }
    if (ram8(g, WRAM_BACK_LAYER_BUSY) == 0u) {
        set_ram16(g, WRAM_BACK_LAYER_LAST_X, ram16(g, WRAM_BACK_LAYER_X));
        set_ram16(g, WRAM_BACK_LAYER_LAST_Y, ram16(g, WRAM_BACK_LAYER_Y));
        set_ram16(g, WRAM_BACK_LAYER_OBJECT, g->dp);
    }
    g->y = (uint8_t)second;
}

ROUTINE(boss_explode_flash_whiten) {
    uint16_t second = g->y;
    if (ram8(g, 0x0058u) == 5u) {
        if (ram8(g, WRAM_BACK_LAYER_OFFSET_Y + 6u) != 0u) {
            set_ram8(g, WRAM_MAIN_LAYERS, ram8(g, WRAM_MAIN_LAYERS) & 0xFDu);
        }
        set_obj8(g, 0x34u, 1u);
        set_obj8(g, OBJ_STEP, 4u);
        play_sound_here(g, 0x29u);
        return;
    }
    uint8_t index = 0u;
    if (ram8(g, 0x0058u) >= 3u) {
        index = (uint8_t)g->x;
    } else if (ram8(g, WRAM_STAGE) == 0u) {
        index = (uint8_t)g->x;
    } else {
        boss_explode_spawn_rays(g);
        index = (uint8_t)g->x;
    }
    add_obj8(g, 0x36u, -1);
    uint8_t index_2 = 0u;
    if (obj8(g, 0x36u) != 0u) {
        index_2 = index;
    } else {
        play_random_explosion_sound(g);
        set_obj8(g, 0x36u, rom8(g, BOSS_EXPLODE_SPAWN_RAYS_DATA_5 + ram8(g, 0x0058u)));
        if (ram8(g, WRAM_STAGE) == 0u) {
            set_ram16(g, 0u, rom16(g, BOSS_EXPLODE_SPAWN_RAYS_DATA_3 + (uint8_t)(ram8(g, 0x0058u) << 2)));
            set_ram16(g, 2u, rom16(g, BOSS_EXPLODE_SPAWN_RAYS_DATA_3 + (uint8_t)(ram8(g, 0x0058u) << 2)));
            set_ram16(g, 4u, rom16(g, BOSS_EXPLODE_SPAWN_RAYS_DATA_4 + (uint8_t)(ram8(g, 0x0058u) << 2)));
            set_ram16(g, 6u, rom16(g, BOSS_EXPLODE_SPAWN_RAYS_DATA_4 + (uint8_t)(ram8(g, 0x0058u) << 2)));
        } else {
            set_ram16(g, 0u, rom16(g, BOSS_EXPLODE_SPAWN_RAYS_DATA + (uint8_t)(ram8(g, 0x0058u) << 2)));
            set_ram16(g, 2u, rom16(g, BOSS_EXPLODE_SPAWN_RAYS_DATA + (uint8_t)(ram8(g, 0x0058u) << 2)));
            set_ram16(g, 4u, rom16(g, BOSS_EXPLODE_SPAWN_RAYS_DATA_2 + (uint8_t)(ram8(g, 0x0058u) << 2)));
            set_ram16(g, 6u, rom16(g, BOSS_EXPLODE_SPAWN_RAYS_DATA_2 + (uint8_t)(ram8(g, 0x0058u) << 2)));
        }
        spawn_effect_near(g);
        index_2 = (uint8_t)g->x;
    }
    if (ram8(g, WRAM_CLEAR_ENEMIES) != 0u) {
        g->x = index_2;
        return;
    }
    if (ram8(g, WRAM_BACK_LAYER_OFFSET_Y + 6u) == 0u) {
        g->x = index_2;
        draw_on_screen(g);
        return;
    }
    if (ram8(g, WRAM_BACK_LAYER_BUSY) == 0u) {
        set_ram16(g, WRAM_BACK_LAYER_LAST_X, ram16(g, WRAM_BACK_LAYER_X));
        set_ram16(g, WRAM_BACK_LAYER_LAST_Y, ram16(g, WRAM_BACK_LAYER_Y));
        set_ram16(g, WRAM_BACK_LAYER_OBJECT, g->dp);
    }
    g->x = index_2;
    g->y = (uint8_t)second;
}

ROUTINE(boss_explode_flash_end) {
    set_a8(g, ram8(g, FLASH_TASK_STATE));
    if (g->a & 0x80u) {
        set_obj8(g, EXPLODE_TIMER, 0x3Cu);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj8(g, OBJ_STEP, 0u);
    }
}

ROUTINE(boss_explode_done) {
    add_obj8(g, 0x35u, -1);
    if (obj8(g, 0x35u) == 0u) {
        if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0u && obj8(g, OBJ_PARAM) != 0u && (ram8(g, WRAM_STAGE) != 0x0Bu || ram8(g, WRAM_VEHICLE_ACTIVE) == 0u)) {
            set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 0u);
            set_ram8(g, WRAM_PAUSE_OFF, 0u);
        }
        set_obj8(g, 0x34u, 0xFFu);
    }
}

ROUTINE(freeze_for_boss_death) {
    static const uint32_t frozen[] = {
        WRAM_FREEZE_SHOTS, WRAM_FREEZE_ENEMY_SHOTS, WRAM_FREEZE_ENEMIES,
        WRAM_FREEZE_ITEMS, WRAM_FREEZE_EFFECTS, WRAM_FREEZE_SMALL_OBJECTS,
        WRAM_FREEZE_CAMERA, WRAM_FREEZE_PALETTE_SCRIPTS, WRAM_WEAPON_SWITCH_OFF,
    };
    for (uint32_t i = 0u; i < 9u; i++) {
        set_ram8(g, frozen[i], 0x7Fu);
    }
    set_obj8(g, OBJ_ACTIVE, 0x80u);
    health_left(g, player_hold_for_scene);
}

ROUTINE(unfreeze_after_boss_death) {
    set_ram8(g, WRAM_FREEZE_SHOTS, 0u);
    set_ram8(g, WRAM_FREEZE_ENEMY_SHOTS, 0u);
    set_ram8(g, WRAM_FREEZE_ENEMIES, 0u);
    set_ram8(g, WRAM_FREEZE_ITEMS, 0u);
    set_ram8(g, WRAM_FREEZE_EFFECTS, 0u);
    set_ram8(g, WRAM_FREEZE_SMALL_OBJECTS, 0u);
    set_ram8(g, WRAM_FREEZE_CAMERA, 0u);
    set_obj8(g, OBJ_ACTIVE, 1u);
    g->y = 0x00C8u;
    load_palette_set(g);
    if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
        return;
    }
    player_resume(g);
    if (ram8(g, WRAM_STAGE) == 0x0Bu && ram8(g, WRAM_VEHICLE_ACTIVE) != 0u) {
        set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 1u);
        set_ram8(g, WRAM_PAUSE_OFF, 1u);
    }
    player_enter_door(g);
}

static uint16_t random_offset(Game *g, uint16_t mask) {
    random(g);
    uint16_t value = g->a & mask;
    uint16_t half = value >> 1;
    return (value & 1u) ? (uint16_t)(0u - half) : half;
}

ROUTINE(boss_explode_spawn_rays) {
    if (ram8(g, WRAM_FRAME_COUNTER) & 3u) {
        return;
    }
    find_effect_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        set_ram8(g, slot + OBJ_ACTIVE, (uint8_t)(ram8(g, slot + OBJ_ACTIVE) + 1u));
        set_ram8(g, slot + OBJ_TYPE, 9u);
        set_ram8(g, slot + OBJ_PARAM, 0x80u);
        set_ram8(g, slot + OBJ_SPAWN_FLAG, obj8(g, OBJ_ATTR) & 0x40u);
        uint16_t across = random_offset(g, 0x1Fu);
        set_ram16(g, slot + OBJ_X, (uint16_t)(across + obj16(g, OBJ_X)));
        uint16_t down = random_offset(g, 0x0Fu);
        set_ram16(g, slot + OBJ_Y, (uint16_t)(down + obj16(g, OBJ_Y)));
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}
