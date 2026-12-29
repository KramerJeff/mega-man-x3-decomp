#include "effects/common.h"

ROUTINE(update_godkarmachine_jet) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: godkarmachine_jet_start(g); break;
    case 2u: godkarmachine_jet_follow(g); break;
    default: break;
    }
}

ROUTINE(godkarmachine_jet_start) {
    set_obj8(g, OBJ_STATE, 2u);
    start_anim(g, 0x0Eu);
}

ROUTINE(godkarmachine_jet_follow) {
    uint8_t value = obj8(g, OBJ_PARAM) & 0x0Fu;
    set_obj16(g, OBJ_X, near16(g, obj16(g, OBJ_Y_ACCEL) + OBJ_X) + rom16(g, GODKARMACHINE_JET_FOLLOW_DATA + value));
    set_obj16(g, OBJ_Y, near16(g, obj16(g, OBJ_Y_ACCEL) + OBJ_Y) + 0x003Cu);
    if (ram8(g, WRAM_SCENE_VARS + 1u) == 4u || (int8_t)(ram8(g, WRAM_SCENE_VARS + 3u) - 0x0Au) >= 0) {
        g->y = value;
        remove_object(g);
        return;
    }
    draw_on_screen(g);
    g->y = value;
    step_anim(g);
}
