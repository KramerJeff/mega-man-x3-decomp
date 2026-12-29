#include "stage_objects/common.h"

ROUTINE(update_drifting_sky) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: drifting_sky_start(g); break;
    case 2u: drifting_sky_run(g); break;
    case 4u: drifting_sky_end(g); break;
    default: break;
    }
}

ROUTINE(drifting_sky_start) {
    if (ram16(g, WRAM_PLAYER_X) < 0x0A00u) {
        return;
    }
    list_same_small_objects(g);
    if ((uint8_t)g->y != 0u) {
        remove_and_respawn(g);
        return;
    }
    set_ram8(g, WRAM_BACK_LAYER_STATE, 0x0Cu);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x80u);
    set_ram16(g, WRAM_BG2_Y, 0u);
    set_ram16(g, WRAM_BG2_X, 0u);
    set_obj16(g, OBJ_X, 0u);
    set_obj16(g, OBJ_Y, 0u);
    set_ram16(g, WRAM_BACK_LAYER_X, 0u);
    set_ram16(g, WRAM_BACK_LAYER_Y, 0u);
}

ROUTINE(drifting_sky_end) {
    set_ram8(g, WRAM_MESSAGE_FLAGS + 3u, 0u);
    remove_and_respawn(g);
}

ROUTINE(drifting_sky_run) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: drifting_sky_load_sprites(g); break;
    case 2u: drifting_sky_load_tiles(g); break;
    case 4u: drifting_sky_wait_tiles(g); break;
    case 6u: drifting_sky_drift(g); break;
    default: break;
    }
}

ROUTINE(drifting_sky_load_sprites) {
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) == 0u) {
        set_obj8(g, OBJ_STEP, ram8(g, WRAM_SECTION_DATA));
        set_ram8(g, WRAM_SECTION_DATA, 0x13u);
        set_ram8(g, WRAM_SECTION_DATA + 1u, 1u);
        start_load_section_sprites_long(g);
        set_ram8(g, WRAM_MESSAGE_FLAGS + 3u, 0x68u);
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
}

ROUTINE(drifting_sky_load_tiles) {
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) == 0u) {
        start_load_section_tiles_long(g);
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
}

ROUTINE(drifting_sky_wait_tiles) {
    if ((ram8(g, WRAM_SCENE_VARS + 10u) & 4u) == 0u) {
        set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) & 0x7Fu);
        set_obj8(g, OBJ_SUB_STATE, 6u);
    }
}

ROUTINE(drifting_sky_drift) {
    drifting_sky_scroll(g);
}

ROUTINE(back_layer_jitter_unused_return) {
    (void)g;
}

ROUTINE(drifting_sky_scroll) {
    set_ram16(g, 0u, 0u);
    if ((ram8(g, WRAM_FRAME_COUNTER) & 1u) != 0u) {
        set_ram16(g, 0u, 1u);
    }
    set_ram16(g, 2u, ram16(g, WRAM_CAMERA_X) - ram16(g, WRAM_CAMERA_LAST_X));
    set_ram16(g, WRAM_BACK_LAYER_X, (ram16(g, WRAM_BACK_LAYER_X) - ram16(g, 0u)) + ram16(g, 2u));
    set_ram16(g, 2u, ram16(g, WRAM_BACK_LAYER_X));
    g->y = (uint8_t)g->y;
}

ROUTINE(back_layer_jitter_unused_end) {
    (void)g;
}

ROUTINE(drifting_sky_unused_return) {
    (void)g;
}
