#include "game/common.h"

ROUTINE(start_camera) {
    find_checkpoint(g);
    set_ram8(g, WRAM_BACK_LAYER_STATE, rom8(g, START_CAMERA_BACK_LAYER_STATE + g->x));
    set_ram16(g, WRAM_CAMERA_X, rom16(g, START_CAMERA_CAMERA_X + g->x));
    set_ram16(g, WRAM_CAMERA_LAST_X, rom16(g, START_CAMERA_CAMERA_X + g->x));
    set_ram16(g, WRAM_BG1_X, rom16(g, START_CAMERA_CAMERA_X + g->x));
    set_ram16(g, WRAM_CAMERA_Y, rom16(g, START_CAMERA_CAMERA_Y + g->x));
    set_ram16(g, WRAM_CAMERA_LAST_Y, rom16(g, START_CAMERA_CAMERA_Y + g->x));
    set_ram16(g, WRAM_BG1_Y, rom16(g, START_CAMERA_CAMERA_Y + g->x));
    set_ram16(g, WRAM_CAMERA_MIN_Y, rom16(g, START_CAMERA_CAMERA_Y + g->x));
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, rom16(g, START_CAMERA_CAMERA_Y + g->x));
    set_ram16(g, WRAM_BACK_LAYER_X, rom16(g, START_CAMERA_BACK_LAYER_X + g->x));
    set_ram16(g, WRAM_BACK_LAYER_LAST_X, rom16(g, START_CAMERA_BACK_LAYER_X + g->x));
    set_ram16(g, WRAM_BG2_X, rom16(g, START_CAMERA_BACK_LAYER_X + g->x));
    set_ram16(g, WRAM_BACK_LAYER_Y, rom16(g, START_CAMERA_BACK_LAYER_Y + g->x));
    set_ram16(g, WRAM_BACK_LAYER_LAST_Y, rom16(g, START_CAMERA_BACK_LAYER_Y + g->x));
    set_ram16(g, WRAM_BG2_Y, rom16(g, START_CAMERA_BACK_LAYER_Y + g->x));
    set_ram16(g, WRAM_CAMERA_MIN_X, rom16(g, START_CAMERA_CAMERA_MIN_X + g->x));
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, rom16(g, START_CAMERA_CAMERA_MIN_X + g->x));
    set_ram16(g, WRAM_CAMERA_MAX_X, rom16(g, START_CAMERA_CAMERA_MAX_X + g->x));
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, rom16(g, START_CAMERA_CAMERA_MAX_X + g->x));
    set_ram16(g, WRAM_CAMERA_MAX_Y, rom16(g, START_CAMERA_CAMERA_MAX_Y + g->x));
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_Y, rom16(g, START_CAMERA_CAMERA_MAX_Y + g->x));
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, rom16(g, START_CAMERA_BACK_LAYER_OFFSET_X + g->x));
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, rom16(g, START_CAMERA_BACK_LAYER_OFFSET_Y + g->x));
    g->y = rom8(g, START_CAMERA_DATA + g->x);
    write_ram_list_long(g);
}

ROUTINE(place_player_at_checkpoint) {
    bool c = g->c;
    bool z = g->z;
    bool n = g->n;
    bool v = g->v;
    find_checkpoint(g);
    set_obj8(g, PLAYER_TERRAIN_OFF, rom8(g, PLACE_PLAYER_AT_CHECKPOINT_TERRAIN_OFF + g->x));
    set_obj8(g, PLAYER_FACING, rom8(g, PLACE_PLAYER_AT_CHECKPOINT_FACING + g->x));
    set_obj16(g, PLAYER_X, rom16(g, PLACE_PLAYER_AT_CHECKPOINT_X + g->x));
    g->a = rom16(g, PLACE_PLAYER_AT_CHECKPOINT_Y + g->x);
    set_obj16(g, PLAYER_Y, g->a);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    g->c = c;
    g->z = z;
    g->n = n;
    g->v = v;
}

ROUTINE(reset_camera_top) {
    bool c = g->c;
    bool z = g->z;
    bool n = g->n;
    bool v = g->v;
    find_checkpoint(g);
    g->a = rom16(g, RESET_CAMERA_TOP_CAMERA_MIN_Y + g->x);
    set_ram16(g, WRAM_CAMERA_MIN_Y, g->a);
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, g->a);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    g->c = c;
    g->z = z;
    g->n = n;
    g->v = v;
}

ROUTINE(find_checkpoint) {
    set_ram16(g, 0u, ram8(g, WRAM_CHECKPOINT) << 1);
    g->x = rom16(g, LOAD_STAGE_SECTION_DATA + (uint16_t)(rom16(g, LOAD_STAGE_SECTION_DATA + (uint16_t)(ram8(g, WRAM_STAGE) << 1)) + ram16(g, 0u)));
}
