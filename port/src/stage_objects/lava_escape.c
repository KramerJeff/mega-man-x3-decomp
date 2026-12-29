#include "helpers.h"

ROUTINE(update_lava_escape) {
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_STATE)) {
    case 0u: lava_escape_start(g); break;
    case 2u: lava_escape_run(g); break;
    case 4u: lava_escape_remove(g); break;
    default: break;
    }
}

ROUTINE(lava_escape_start) {
    set_ram8(g, WRAM_BACK_LAYER_STATE, 0x0Cu);
    list_same_small_objects(g);
    if ((uint8_t)g->y != 0u) {
        remove_and_respawn(g);
        return;
    }
    set_ram8(g, 0x1E98u, 0u);
    lava_escape_load_graphics(g);
    lava_escape_spawn_lava(g);
    reg_write8(g, BG2SC, 0x5Au);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
    set_ram8(g, WRAM_SUB_LAYERS, 0x13u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0xF8u);
    set_ram16(g, WRAM_BG2_X, 0u);
    set_ram16(g, WRAM_BG2_Y, 0u);
    set_ram16(g, WRAM_BACK_LAYER_X, 0u);
    set_ram16(g, WRAM_BACK_LAYER_Y, 0u);
    set_ram16(g, WRAM_BACK_LAYER_LAST_X, 0u);
    set_ram16(g, WRAM_BACK_LAYER_LAST_Y, 0u);
}

ROUTINE(lava_escape_remove) {
    reg_write8(g, BG2SC, 0x59u);
    remove_and_respawn(g);
}

ROUTINE(lava_escape_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: lava_escape_raise_lava(g); break;
    case 2u: lava_escape_raise_camera(g); break;
    case 4u: lava_escape_wait_player(g); break;
    default: break;
    }
}

ROUTINE(lava_escape_raise_lava) {
    add_obj8(g, OBJ_STEP, -1);
    if (obj8(g, OBJ_STEP) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
    } else {
        set_ram16(g, WRAM_BACK_LAYER_X, ram16(g, WRAM_CAMERA_X));
        add_ram16(g, WRAM_BG2_Y, 1);
        add_ram16(g, WRAM_BACK_LAYER_Y, 1);
        add_ram16(g, WRAM_BACK_LAYER_LAST_Y, 1);
    }
}

ROUTINE(lava_escape_raise_camera) {
    set_ram16(g, WRAM_BACK_LAYER_X, ram16(g, WRAM_CAMERA_X));
    add_ram16(g, WRAM_CAMERA_MIN_Y, -1);
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, ram16(g, WRAM_CAMERA_MIN_Y));
    add_ram16(g, WRAM_CAMERA_MAX_Y, -1);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_Y, ram16(g, WRAM_CAMERA_MAX_Y));
    if (ram16(g, WRAM_CAMERA_MAX_Y) == 0x0600u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
}

ROUTINE(lava_escape_wait_player) {
    set_ram16(g, WRAM_BACK_LAYER_X, ram16(g, WRAM_CAMERA_X));
    if (ram16(g, WRAM_PLAYER_X) >= 0x0900u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(lava_escape_load_graphics) {
    uint16_t second = g->y;
    uint16_t own_page = g->dp;
    g->dp = 0u;
    set_ram8(g, WRAM_DRAW_COUNTS + 10u, 0x90u);
    start_load_graphics_set_long(g);
    g->dp = own_page;
    g->y = (uint8_t)second;
}

ROUTINE(lava_escape_spawn_lava) {
    find_enemy_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_STATE, 0u);
        set_near8(g, g->x + OBJ_PARAM, 0u);
        set_near8(g, g->x + OBJ_TYPE, 0x2Eu);
    }
}
