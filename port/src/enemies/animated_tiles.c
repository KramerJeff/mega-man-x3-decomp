#include "helpers.h"

ROUTINE(update_animated_tiles) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: animated_tiles_start(g); break;
    case 2u: animated_tiles_run(g); break;
    case 4u: animated_tiles_remove(g); break;
    default: break;
    }
}

ROUTINE(animated_tiles_start) {
    uint16_t index = 0x0D18u;
    do {
        if (near16(g, index) != 0u) {
            set_ram16(g, 0u, g->dp);
            if (index != ram16(g, 0u) && near16(g, index + OBJ_TYPE) == obj16(g, OBJ_TYPE)) {
                remove_and_respawn(g);
                return;
            }
        }
        index = index + 0x0040u;
    } while (index < 0x10D8u);
    set_obj8(g, OBJ_WEAKNESS, 0x0Fu);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj16(g, OBJ_TILE_SET, rom16(g, ANIMATED_TILES_START_DATA_4 + (uint8_t)(obj8(g, OBJ_PARAM) << 1)));
    set_obj8(g, OBJ_TILE_BASE, rom8(g, ANIMATED_TILES_START_DATA + obj8(g, OBJ_PARAM)));
    set_obj8(g, OBJ_SPRITE_SET, rom8(g, ANIMATED_TILES_START_DATA_2 + obj8(g, OBJ_PARAM)));
    g->a = (rom8(g, ANIMATED_TILES_START_DATA_4 + 1u + (uint8_t)(obj8(g, OBJ_PARAM) << 1)) << 8) | rom8(g, ANIMATED_TILES_START_DATA_3 + obj8(g, OBJ_PARAM));
    set_anim(g);
}

ROUTINE(animated_tiles_run) {
    if (ram16(g, WRAM_CAMERA_X) < rom16(g, ANIMATED_TILES_RUN_DATA + (uint8_t)(obj8(g, OBJ_PARAM) << 2)) || ram16(g, WRAM_CAMERA_X) >= rom16(g, ANIMATED_TILES_RUN_DATA_2 + (uint8_t)(obj8(g, OBJ_PARAM) << 2))) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    if (obj8(g, OBJ_PARAM) == 0u && ram8(g, WRAM_VRAM_QUEUE_LOAD) != 0u) {
        return;
    }
    step_anim(g);
    load_frame_tiles(g);
}

ROUTINE(animated_tiles_remove) {
    remove_and_respawn(g);
}
