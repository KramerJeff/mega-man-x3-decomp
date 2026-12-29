#include "helpers.h"

ROUTINE(update_press_disposer_chain_link) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: press_disposer_chain_link_start(g); break;
    case 2u: press_disposer_chain_link_run(g); break;
    case 4u: press_disposer_chain_link_remove(g); break;
    default: break;
    }
}

ROUTINE(press_disposer_chain_link_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_INVULNERABLE, 1u);
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x40u);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    start_anim(g, 0x0Cu);
}

ROUTINE(press_disposer_chain_link_run) {
    draw_on_screen(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: press_disposer_chain_link_fly_out(g); break;
    case 2u: press_disposer_chain_link_return(g); break;
    case 4u: press_disposer_chain_link_do_nothing(g); break;
    case 6u: press_disposer_chain_link_do_nothing_2(g); break;
    default: break;
    }
}

ROUTINE(press_disposer_chain_link_remove) {
    uint16_t second = g->y;
    remove_object(g);
    g->y = (uint8_t)second;
}

ROUTINE(press_disposer_chain_link_fly_out) {
    uint16_t second = g->y;
    move_object(g);
    if (near8(g, obj16(g, 0x3Eu) + OBJ_STEP) != 4u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
        set_obj16(g, OBJ_Y_SPEED, 0u - obj16(g, OBJ_Y_SPEED));
    }
    g->y = (uint8_t)second;
}

ROUTINE(press_disposer_chain_link_return) {
    uint16_t second = g->y;
    if (near8(g, obj16(g, 0x3Eu) + OBJ_STEP) != 6u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
    move_object(g);
    g->y = (uint8_t)second;
}

ROUTINE(press_disposer_chain_link_do_nothing) {
    (void)g;
}

ROUTINE(press_disposer_chain_link_do_nothing_2) {
    (void)g;
}
