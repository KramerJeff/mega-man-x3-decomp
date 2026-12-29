#include "helpers.h"

ROUTINE(update_boss_intro_piece) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: boss_intro_piece_start(g); break;
    case 2u: boss_intro_piece_run(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(boss_intro_piece_start) {
    set_obj8(g, OBJ_ATTR, 0x30u);
    set_obj16(g, OBJ_X, rom16(g, BOSS_INTRO_PIECE_START_DATA + (uint8_t)(obj8(g, OBJ_PARAM) << 2)));
    set_obj16(g, OBJ_Y, rom16(g, BOSS_INTRO_PIECE_START_DATA_2 + (uint8_t)(obj8(g, OBJ_PARAM) << 2)));
    set_obj16(g, OBJ_X_SPEED, rom16(g, BOSS_INTRO_PIECE_START_DATA_3 + (uint8_t)(obj8(g, OBJ_PARAM) << 2)));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, BOSS_INTRO_PIECE_START_DATA_4 + (uint8_t)(obj8(g, OBJ_PARAM) << 2)));
    set_obj8(g, OBJ_SPRITE_SET, 0xA9u);
    set_obj8(g, 0x34u, rom8(g, BOSS_INTRO_PIECE_START_DATA_5 + (uint8_t)(obj8(g, OBJ_PARAM) << 1)));
    g->a = (rom8(g, BOSS_INTRO_PIECE_START_DATA_4 + 1u + (uint8_t)(obj8(g, OBJ_PARAM) << 2)) << 8) | obj8(g, OBJ_PARAM);
    set_anim(g);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(boss_intro_piece_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: boss_intro_piece_wait(g); break;
    case 2u: boss_intro_piece_fly(g); break;
    case 4u: boss_intro_piece_remove(g); break;
    default: break;
    }
}

ROUTINE(boss_intro_piece_wait) {
    if (obj8(g, 0x34u) == 0u) {
        set_obj8(g, 0x34u, rom8(g, BOSS_INTRO_PIECE_WAIT_DATA + (uint8_t)(obj8(g, OBJ_PARAM) << 1)));
        set_obj8(g, OBJ_SUB_STATE, 2u);
        return;
    }
    add_obj8(g, 0x34u, -1);
    step_anim(g);
}

ROUTINE(boss_intro_piece_fly) {
    move_object(g);
    step_anim(g);
    add_obj8(g, 0x34u, -1);
    if (obj8(g, 0x34u) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
}

ROUTINE(boss_intro_piece_remove) {
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    remove_object(g);
}
