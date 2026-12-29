#include "items/common.h"

ROUTINE(update_boss_teleporter) {
    if (obj8(g, OBJ_STATE) != 0u) {
        switch (obj8(g, OBJ_SUB_STATE)) {
        case 0u: boss_teleporter_check_beaten(g); break;
        case 2u: teleporter_wait_for_landing(g); break;
        case 4u: teleporter_jitter_player(g); break;
        case 6u: boss_teleporter_send(g); break;
        default: break;
        }
        return;
    }
    add_obj8(g, OBJ_STATE, 1);
    set_obj16(g, OBJ_HITBOX, (uint16_t)UPDATE_BOSS_TELEPORTER_DATA);
    if (obj8(g, OBJ_TYPE) == 0x1Au) {
        if (ram8(g, WRAM_STAGE) != 9u) {
            teleporter_count_beaten_bosses(g);
            if ((int8_t)((uint8_t)g->a - 2u) < 0 || (uint8_t)g->a == 8u || (ram8(g, WRAM_RIVALS_BEATEN) & 0x30u) != 0u) {
                remove_object(g);
                return;
            }
        }
        set_ram8(g, WRAM_SCENE_VARS + 10u, ram8(g, WRAM_SCENE_VARS + 10u) & 0xFDu);
        teleporter_spawn_platform(g);
        return;
    }
    if ((ram8(g, WRAM_REMATCHES_WON) & rom8(g, UPDATE_BOSS_TELEPORTER_DATA_2 + obj8(g, OBJ_PARAM))) == 0u) {
        return;
    }
    remove_object(g);
}

ROUTINE(boss_teleporter_check_beaten) {
    if ((ram8(g, WRAM_REMATCHES_WON) & rom8(g, UPDATE_BOSS_TELEPORTER_DATA_2 + obj8(g, OBJ_PARAM))) != 0u) {
        return;
    }
    boss_teleporter_wait(g);
}

ROUTINE(boss_teleporter_wait) {
    uint16_t second = g->y;
    uint8_t index = 0u;
    if (ram8(g, WRAM_PLAYER_CONTACT_IMMUNE) != 0u) {
        index = (uint8_t)g->y;
    } else {
        g->x = 0x09D8u;
        check_overlap(g);
        if (!g->c) {
            index = second;
        } else {
            if (obj8(g, OBJ_TYPE) == 0x1Au) {
                if (ram8(g, WRAM_PLAYER_CHARACTER) != 0u) {
                    index = second;
                    g->y = index;
                    return;
                }
                add_ram8(g, WRAM_PAUSE_OFF, 1);
            }
            set_obj8(g, OBJ_SUB_STATE, 2u);
            set_ram16(g, WRAM_PLAYER_X, obj16(g, OBJ_X));
            set_ram16(g, WRAM_PLAYER_Y, obj16(g, OBJ_Y));
            player_enter_door(g);
            index = second;
        }
    }
    g->y = index;
}

ROUTINE(teleporter_wait_for_landing) {
    if ((ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) & 4u) != 0u) {
        if (obj8(g, OBJ_TYPE) == 0x1Au) {
            set_ram8(g, WRAM_SCENE_VARS + 10u, ram8(g, WRAM_SCENE_VARS + 10u) | 2u);
        }
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj8(g, OBJ_DAMAGE, 0u);
        set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, ram16(g, WRAM_CAMERA_X));
        set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, ram16(g, WRAM_CAMERA_X));
    }
}

ROUTINE(teleporter_jitter_player) {
    add_obj8(g, OBJ_DAMAGE, 1);
    if (obj8(g, OBJ_DAMAGE) < 0x18u) {
        set_ram16(g, 0u, obj8(g, OBJ_DAMAGE));
        if ((ram8(g, WRAM_FRAME_COUNTER) & 1u) != 0u) {
            set_ram16(g, 0u, 0u - ram16(g, 0u));
        }
        set_ram16(g, WRAM_PLAYER_X, ram16(g, 0u) + obj16(g, OBJ_X));
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_obj8(g, OBJ_GROUP, 0x18u);
    player_grab(g);
    add_ram8(g, WRAM_PLAYER_FLOOR_SNAP_OFF, 1);
    set_ram8(g, WRAM_PLAYER_VISIBLE, 0u);
}

ROUTINE(boss_teleporter_send) {
    add_obj8(g, OBJ_GROUP, -1);
    if (obj8(g, OBJ_GROUP) == 0u) {
        set_ram8(g, WRAM_CHECKPOINT, rom8(g, BOSS_TELEPORTER_SEND_CHECKPOINT + (uint8_t)(obj8(g, OBJ_PARAM) - 1u)));
        set_ram8(g, WRAM_STAGE_KEPT_FLAGS, rom8(g, BOSS_TELEPORTER_SEND_STAGE_KEPT_FLAGS + (uint8_t)(obj8(g, OBJ_PARAM) - 1u)));
        set_ram8(g, WRAM_STAGE_END, 0x80u);
        return;
    }
    set_ram16(g, 0u, obj8(g, OBJ_DAMAGE));
    if ((ram8(g, WRAM_FRAME_COUNTER) & 1u) != 0u) {
        set_ram16(g, 0u, 0u - ram16(g, 0u));
    }
    set_ram16(g, WRAM_PLAYER_X, ram16(g, 0u) + obj16(g, OBJ_X));
}

ROUTINE(boss_teleporter_spawn_flash) {
    find_effect_slot(g);
    if (g->z) {
        set_slot8(g, g->x, OBJ_ACTIVE, (uint8_t)(slot8(g, g->x, OBJ_ACTIVE) + 1u));
        set_slot8(g, g->x, OBJ_TYPE, 0x10u);
        set_slot8(g, g->x, OBJ_PARAM, 0x2Cu);
        set_slot8(g, g->x, OBJ_SUB_STATE, 0x1Au);
        set_slot8(g, g->x, OBJ_ATTR, 0x30u);
    }
}
