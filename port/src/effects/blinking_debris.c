#include "helpers.h"

ROUTINE(update_blinking_debris) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: blinking_debris_start(g); break;
    case 2u: blinking_debris_run(g); break;
    case 4u: blinking_debris_remove(g); break;
    default: break;
    }
}

ROUTINE(blinking_debris_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_ANIM_FLAGS, 0x30u);
    random(g);
    set_obj16(g, OBJ_X_SPEED, rom16(g, BLINKING_DEBRIS_START_DATA + ((uint8_t)g->a & 0x0Eu)));
    random(g);
    set_obj16(g, OBJ_Y_SPEED, rom16(g, BLINKING_DEBRIS_START_DATA_2 + ((uint8_t)g->a & 0x0Eu)));
    set_obj8(g, OBJ_Y_ACCEL, 0x30u);
    g->a = (rom8(g, BLINKING_DEBRIS_START_DATA_2 + 1u + ((uint8_t)g->a & 0x0Eu)) << 8) | obj8(g, OBJ_PARAM);
    set_anim(g);
}

ROUTINE(blinking_debris_run) {
    add_obj8(g, OBJ_ANIM_FLAGS, -1);
    if (obj8(g, OBJ_ANIM_FLAGS) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    if ((ram8(g, WRAM_FRAME_COUNTER) & 1u) == 0u) {
        draw_on_screen(g);
    }
    move_brake_both_signed(g);
}

ROUTINE(blinking_debris_remove) {
    remove_object(g);
}
