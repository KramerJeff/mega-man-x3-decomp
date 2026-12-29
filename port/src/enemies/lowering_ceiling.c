#include "helpers.h"

ROUTINE(update_lowering_ceiling) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: lowering_ceiling_start(g); break;
    case 2u: lowering_ceiling_run(g); break;
    case 4u: lowering_ceiling_remove(g); break;
    default: break;
    }
}

ROUTINE(lowering_ceiling_start) {
    init_object(g);
    if ((ram8(g, WRAM_SCENE_VARS + 1u) & rom8(g, LOWERING_CEILING_START_DATA + obj8(g, OBJ_PARAM))) != 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        g->y = obj8(g, OBJ_PARAM);
        return;
    }
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, 0x35u, 0u);
    set_obj8(g, 0x36u, 0u);
    set_obj8(g, 0x35u, 0u);
    if ((rom8(g, LOWERING_CEILING_START_DATA_2 + obj8(g, OBJ_PARAM)) & 0x80u) != 0u) {
        set_obj8(g, 0x35u, 1u);
    }
    g->y = obj8(g, OBJ_PARAM);
}

ROUTINE(lowering_ceiling_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: lowering_ceiling_wait_for_player(g); break;
    case 2u: lowering_ceiling_lower(g); break;
    default: break;
    }
}

ROUTINE(lowering_ceiling_remove) {
    remove_object(g);
}

ROUTINE(lowering_ceiling_wait_for_player) {
    set_obj8(g, 0x3Bu, 0x40u);
    if (obj8(g, 0x35u) != 0u) {
        set_obj8(g, 0x3Bu, 0x32u);
    }
    if (((uint16_t)((obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X)) - obj16(g, 0x3Bu)) & 0x8000u) == 0u) {
        return;
    }
    set_obj8(g, 0x34u, 8u);
    set_obj8(g, 0x36u, 0u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(lowering_ceiling_lower) {
    if (((uint8_t)((rom8(g, LOWERING_CEILING_START_DATA_2 + obj8(g, OBJ_PARAM)) & 0x7Fu) - obj8(g, 0x36u)) & 0x80u) != 0u) {
        set_ram8(g, WRAM_SCENE_VARS + 1u, ram8(g, WRAM_SCENE_VARS + 1u) | rom8(g, LOWERING_CEILING_START_DATA + obj8(g, OBJ_PARAM)));
        set_obj8(g, OBJ_STATE, 4u);
        g->y = obj8(g, OBJ_PARAM);
        return;
    }
    set_a8(g, 0x10u);
    start_shake_x(g);
    add_obj8(g, 0x34u, -1);
    if (obj8(g, 0x34u) != 0u) {
        return;
    }
    add_obj16(g, OBJ_Y, -32);
    g->y = 0u;
    lowering_ceiling_draw_row(g);
    g->y = 2u;
    lowering_ceiling_draw_row(g);
    g->y = 4u;
    lowering_ceiling_draw_row(g);
    add_obj8(g, 0x36u, 1);
    set_obj8(g, 0x34u, 8u);
}

ROUTINE(lowering_ceiling_draw_row) {
    set_obj16(g, 0x39u, 0x0018u);
    set_obj8(g, 0x3Du, rom8(g, LOWERING_CEILING_DRAW_ROW_DATA + g->y));
    if (obj8(g, 0x35u) != 0u) {
        set_obj8(g, 0x3Du, rom8(g, LOWERING_CEILING_DRAW_ROW_DATA_2 + g->y));
        set_obj16(g, 0x39u, 0x0010u);
    }
    set_ram16(g, 0x002Cu, obj16(g, OBJ_X) - obj16(g, 0x39u));
    add_obj16(g, OBJ_Y, 16);
    set_ram16(g, 0x002Eu, obj16(g, OBJ_Y));
    set_a8(g, obj8(g, 0x3Du));
    change_blocks_at(g);
}
