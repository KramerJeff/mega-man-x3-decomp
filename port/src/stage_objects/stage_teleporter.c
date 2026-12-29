#include "helpers.h"

ROUTINE(update_stage_teleporter) {
    if (obj8(g, OBJ_STATE) != 0u) {
        switch (obj8(g, OBJ_SUB_STATE)) {
        case 0u: boss_teleporter_wait(g); break;
        case 2u: teleporter_wait_for_landing(g); break;
        case 4u: teleporter_jitter_player(g); break;
        case 6u: stage_teleporter_send(g); break;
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

ROUTINE(stage_teleporter_send) {
    add_obj8(g, OBJ_GROUP, -1);
    if (obj8(g, OBJ_GROUP) != 0u) {
        set_ram16(g, 0u, obj8(g, OBJ_DAMAGE));
        if ((ram8(g, WRAM_FRAME_COUNTER) & 1u) != 0u) {
            set_ram16(g, 0u, 0u - ram16(g, 0u));
        }
        set_ram16(g, WRAM_PLAYER_X, ram16(g, 0u) + obj16(g, OBJ_X));
        return;
    }
    if (obj8(g, OBJ_PARAM) != 0u) {
        set_ram8(g, WRAM_CHECKPOINT, 0u);
        set_ram8(g, WRAM_STAGE, ram8(g, WRAM_SAVED_STAGE));
        if (ram8(g, WRAM_SAVED_STAGE) != 5u) {
            set_ram8(g, WRAM_CHECKPOINT, 1u);
        }
    } else {
        set_ram8(g, WRAM_SAVED_STAGE, ram8(g, WRAM_STAGE));
        set_ram8(g, WRAM_STAGE, 9u);
        set_ram8(g, WRAM_CHECKPOINT, 0u);
    }
    set_ram8(g, WRAM_RESTART_SONG, 9u);
    set_ram8(g, WRAM_STAGE_END, 0x80u);
    set_a8(g, 0xF6u);
    g->y = 1u;
    sound_queue_long(g);
    set_a8(g, 0xF1u);
    sound_queue_long(g);
}

ROUTINE(teleporter_say_and_remove_unused) {
    set_ram8(g, 8u, 0x18u);
    set_a8(g, 0x18u);
    open_message_window(g);
    remove_object(g);
}
