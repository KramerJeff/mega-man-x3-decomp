#include "effects/common.h"

ROUTINE(check_rematch_won) {
    g->x = table8(g, CHECK_REMATCH_WON_DATA, (uint8_t)(obj8(g, OBJ_SUB_STATE) - 1u));
    set_a8(g, 0xFFu);
    g->v = (ram8(g, WRAM_WEAPON_ENERGY + g->x) & 0x40u) != 0u;
}

ROUTINE(update_stage_select_marker) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: stage_select_marker_start(g); break;
    case 2u: stage_select_marker_run(g); break;
    default: break;
    }
}

ROUTINE(stage_select_marker_start) {
    set_obj8(g, OBJ_TILE_BASE, 0x70u);
    set_obj8(g, OBJ_ATTR, 0x3Cu);
    set_obj8(g, OBJ_SPRITE_SET, 1u);
    start_anim(g, obj8(g, OBJ_PARAM) + 1u);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj16(g, OBJ_X, rom16(g, STAGE_SELECT_MARKER_START_DATA + (uint8_t)(obj8(g, OBJ_PARAM) << 2)));
    set_obj16(g, OBJ_Y, rom16(g, STAGE_SELECT_MARKER_START_DATA_2 + (uint8_t)(obj8(g, OBJ_PARAM) << 2)));
    set_ram8(g, WRAM_SCENE_VARS, 0u);
    set_obj8(g, OBJ_STATE, 2u);
}

ROUTINE(stage_select_marker_run) {
    if (obj8(g, OBJ_PARAM) == 0u) {
        uint8_t value = 0u;
        if ((uint8_t)(ram8(g, WRAM_SCENE_VARS) + 1u) < 3u) {
            value = ram8(g, WRAM_SCENE_VARS) + 1u;
        } else {
            value = 0u;
        }
        set_ram8(g, WRAM_SCENE_VARS, value);
    }
    if (ram8(g, WRAM_CAMERA_WINDOW_TOP + 1u) == rom8(g, STAGE_SELECT_MARKER_RUN_DATA + obj8(g, OBJ_PARAM)) && ram8(g, WRAM_SCENE_VARS + 5u) != 0u) {
        check_rematch_won(g);
        if (!g->v) {
            return;
        }
    } else {
        check_rematch_won(g);
    }
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(rematch_marker_unused_return) {
    (void)g;
}
