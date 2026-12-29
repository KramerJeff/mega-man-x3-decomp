#include "helpers.h"

ROUTINE(update_zero_call_line) {
    uint16_t second = g->y;
    if (obj8(g, OBJ_STATE) == 0u) {
        add_obj8(g, OBJ_STATE, 1);
        set_obj8(g, OBJ_HITBOX, 0x2Du);
        set_obj8(g, OBJ_HITBOX + 1u, 0xD8u);
    }
    uint8_t index = 0u;
    if (obj8(g, OBJ_SUB_STATE) != 0u) {
        index = (uint8_t)g->y;
    } else {
        g->x = 0x09D8u;
        check_overlap(g);
        if (!g->c) {
            return;
        }
        if (obj8(g, OBJ_PARAM) == 0u) {
            if (ram8(g, WRAM_PLAYER_CHARACTER) == 0u) {
                g->y = (uint8_t)second;
                return;
            }
            add_obj8(g, OBJ_SUB_STATE, 1);
            set_ram8(g, WRAM_SCENE_VARS + 10u, ram8(g, WRAM_SCENE_VARS + 10u) | 0x20u);
            g->y = (uint8_t)second;
            remove_and_respawn(g);
            return;
        }
        index = second;
    }
    if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x1Cu || ram8(g, WRAM_PLAYER_SUB_STATE) == 0x1Eu) {
        g->y = index;
        return;
    }
    set_ram8(g, WRAM_SCENE_VARS + 10u, ram8(g, WRAM_SCENE_VARS + 10u) & 0x7Fu);
    g->y = index;
    remove_and_respawn(g);
}
