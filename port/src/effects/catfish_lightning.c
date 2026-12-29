#include "helpers.h"

ROUTINE(update_catfish_lightning) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: catfish_lightning_start(g); break;
    case 2u:
    case 6u:
    case 8u:
    case 0x0Au: catfish_lightning_run(g); break;
    case 4u: catfish_lightning_remove(g); break;
    default: break;
    }
}

ROUTINE(catfish_lightning_start) {
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) - 0x0030u);
    g->a = (high_byte(obj16(g, OBJ_Y)) << 8) | 6u;
    set_anim(g);
}

ROUTINE(catfish_lightning_run) {
    if (ram8(g, WRAM_SCENE_VARS + 1u) == 4u || ram8(g, WRAM_SCENE_VARS + 2u) == 0x0Au) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: catfish_lightning_descend(g); break;
    case 2u: catfish_lightning_hold(g); break;
    default: break;
    }
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(catfish_lightning_descend) {
    uint16_t index = 0u;
    uint16_t y = 0u;
    if ((int16_t)((near16(g, obj16(g, OBJ_Y_ACCEL) + OBJ_Y) - obj16(g, OBJ_Y)) - 0x0030u) < 0) {
        y = near16(g, obj16(g, OBJ_Y_ACCEL) + OBJ_Y);
        set_obj16(g, OBJ_Y, y);
        set_obj8(g, OBJ_SUB_STATE, 2u);
        g->a = (high_byte(y) << 8) | 0x0Eu;
        set_anim(g);
        index = g->y;
    } else {
        add_obj16(g, OBJ_Y, 8);
        index = g->y;
    }
    g->y = (uint8_t)index;
}

ROUTINE(catfish_lightning_hold) {
    if (ram8(g, WRAM_SCENE_VARS + 3u) == 0x0Eu) {
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(catfish_lightning_remove) {
    remove_object(g);
}
