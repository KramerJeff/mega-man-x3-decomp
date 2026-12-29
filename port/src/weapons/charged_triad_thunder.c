#include "helpers.h"

ROUTINE(update_charged_triad_thunder) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: charged_triad_thunder_start(g); break;
    case 2u:
    case 4u:
    case 6u:
    case 8u: charged_triad_thunder_run(g); break;
    case 0x0Au: charged_triad_thunder_remove(g); break;
    default: break;
    }
}

ROUTINE(charged_triad_thunder_start) {
    set_obj8(g, OBJ_STATE, 2u);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, 1);
    add_obj8(g, OBJ_INVULNERABLE, 1);
    set_obj8(g, OBJ_X_SUB, 0u);
    set_obj8(g, OBJ_Y_SUB, 0u);
    set_obj8(g, 0x39u, 0u);
    play_sound_centred(g, 0x48u);
    g->y = 0x003Au;
    queue_uploads_long(g);
    set_a8(g, 0u);
    charged_triad_thunder_spawn_spark(g);
    set_a8(g, 1u);
    charged_triad_thunder_spawn_spark(g);
    set_obj8(g, OBJ_HITBOX, 0x72u);
    set_obj8(g, OBJ_HITBOX + 1u, 0xBAu);
}

ROUTINE(charged_triad_thunder_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: charged_triad_thunder_wait_for_punch(g); break;
    case 2u: charged_triad_thunder_shake(g); break;
    default: break;
    }
}

ROUTINE(charged_triad_thunder_wait_for_punch) {
    if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x72u) {
        if ((ram8(g, WRAM_PLAYER_FRAME_FLAGS) & 0x20u) != 0u) {
            add_obj8(g, OBJ_SUB_STATE, 1);
            add_obj8(g, OBJ_SUB_STATE, 1);
        }
        return;
    }
    add_obj8(g, OBJ_INVULNERABLE, 1);
    set_obj8(g, OBJ_STATE, 0x0Au);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(charged_triad_thunder_shake) {
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x0080u);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) + 0x0070u);
    set_obj8(g, OBJ_VISIBLE, 1u);
    if (ram8(g, WRAM_PLAYER_SUB_STATE) != 0x72u) {
        add_obj8(g, OBJ_INVULNERABLE, 1);
        set_obj8(g, OBJ_STATE, 0x0Au);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        return;
    }
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    uint8_t index = 0u;
    if ((obj8(g, 0x39u) & 7u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_a8(g, 6u);
        g->x = 3u;
        g->y = 1u;
        start_shake_y_with(g);
        index = 1u;
    }
    add_obj8(g, 0x39u, 1);
    g->y = index;
}

ROUTINE(charged_triad_thunder_spawn_spark) {
    set_ram8(g, 1u, (uint8_t)g->a);
    find_shot_slot(g);
    if (!g->z) {
        return;
    }
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, 1);
    set_near8(g, g->x, 1u);
    set_near8(g, g->x + OBJ_TYPE, 0x0Fu);
    set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
    set_near8(g, g->x + OBJ_PARAM, ram8(g, 1u));
    set_near8(g, g->x + OBJ_STATE, 0u);
}
