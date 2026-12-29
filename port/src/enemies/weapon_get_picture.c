#include "helpers.h"

ROUTINE(update_weapon_get_picture) {
    uint16_t own_page = g->dp;
    g->dp = 0x0D58u;
    switch (obj8(g, OBJ_STATE)) {
    case 0u: weapon_get_picture_start(g); break;
    case 2u:
    case 6u:
    case 8u:
    case 0x0Au: weapon_get_picture_run(g); break;
    case 4u: weapon_get_picture_end(g); break;
    default: break;
    }
    g->dp = own_page;
}

ROUTINE(weapon_get_picture_unused_return) {
    (void)g;
}

ROUTINE(weapon_get_picture_start) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: weapon_get_picture_clear_vars(g); break;
    case 2u: weapon_get_picture_load(g); break;
    case 4u: weapon_get_picture_load_more(g); break;
    case 6u: weapon_get_picture_begin(g); break;
    default: break;
    }
}

ROUTINE(weapon_get_picture_clear_vars) {
    uint8_t index = 0x27u;
    do {
        set_ram16(g, WRAM_FADE_PALETTE + index, 0u);
        index = index - 2u;
    } while ((index & 0x80u) == 0u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(weapon_get_picture_load) {
    set_obj8(g, OBJ_X, 0x40u);
    set_ram8(g, 0x08A2u, 0x40u);
    set_obj8(g, OBJ_Y, 0x40u);
    set_ram8(g, 0x08A3u, 0x40u);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
    set_obj8(g, OBJ_VISIBLE, 1u);
    set_ram16(g, 0x1C942u, ram16(g, WRAM_PALETTE + 2u));
    set_ram16(g, 0x1C944u, ram16(g, WRAM_PALETTE + 4u));
    set_ram16(g, 0x1C946u, ram16(g, WRAM_PALETTE + 6u));
    set_ram16(g, WRAM_PALETTE + 2u, rom16(g, WEAPON_GET_PICTURE_LOAD_PALETTE + rom8(g, WEAPON_GET_PICTURE_LOAD_DATA + ram8(g, 0x0D4Fu))));
    set_ram16(g, WRAM_PALETTE + 4u, rom16(g, WEAPON_GET_PICTURE_LOAD_PALETTE_2 + rom8(g, WEAPON_GET_PICTURE_LOAD_DATA + ram8(g, 0x0D4Fu))));
    set_ram16(g, WRAM_PALETTE + 6u, rom16(g, WEAPON_GET_PICTURE_LOAD_PALETTE_3 + rom8(g, WEAPON_GET_PICTURE_LOAD_DATA + ram8(g, 0x0D4Fu))));
    set_ram8(g, WRAM_PALETTE_DIRTY, 1u);
    set_ram8(g, WRAM_FADE_PALETTE + 2u, rom8(g, CX4_PICTURE_LIST + rom8(g, WEAPON_GET_PICTURE_LOAD_PICTURE_DRAWING + ram8(g, 0x0D4Fu))));
    set_ram8(g, WRAM_FADE_PALETTE + 3u, rom8(g, CX4_PICTURE_LIST + rom8(g, WEAPON_GET_PICTURE_LOAD_PICTURE_DRAWING + ram8(g, 0x0D4Fu))));
    g->y = 0x00A2u;
    queue_uploads_long(g);
    set_ram8(g, WRAM_BG_MODE, 9u);
    set_ram8(g, WRAM_BG3_MAP, 9u);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
    set_obj8(g, 0x3Du, 0u);
    set_obj8(g, 0x3Eu, 0u);
    set_obj8(g, 0x3Fu, 0u);
    set_ram8(g, 0x12u, 0u);
    set_obj8(g, 0x3Cu, 1u);
    set_obj8(g, 0x3Au, 0x3Cu);
    set_obj8(g, OBJ_SUB_STATE, 4u);
}

ROUTINE(weapon_get_picture_load_more) {
    g->y = 0x00A4u;
    queue_uploads_long(g);
    set_obj8(g, OBJ_SUB_STATE, 6u);
}

ROUTINE(weapon_get_picture_begin) {
    weapon_get_picture_send_to_cx4(g);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(weapon_get_picture_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: weapon_get_picture_show(g); break;
    default: break;
    }
    weapon_get_picture_add_extra_turns(g);
    weapon_get_picture_send_to_cx4(g);
    weapon_get_picture_place_layer_3(g);
}

ROUTINE(weapon_get_picture_show) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: weapon_get_picture_grow(g); break;
    case 2u: weapon_get_picture_first_turn(g); break;
    case 4u: weapon_get_picture_second_turn(g); break;
    case 6u: weapon_get_picture_third_turn(g); break;
    case 8u: weapon_get_picture_shrink(g); break;
    default: break;
    }
}

ROUTINE(weapon_get_picture_grow) {
    uint8_t value = 0u;
    if ((uint8_t)(ram8(g, WRAM_FADE_PALETTE) + 2u) < 0x50u) {
        value = ram8(g, WRAM_FADE_PALETTE) + 2u;
    } else {
        set_obj8(g, OBJ_STEP, 2u);
        set_obj8(g, 0x3Au, 0x1Eu);
        value = 0x50u;
    }
    set_ram8(g, WRAM_FADE_PALETTE, value);
}

ROUTINE(weapon_get_picture_first_turn) {
    if (obj8(g, 0x3Au) != 0u) {
        add_obj8(g, 0x3Au, -1);
        return;
    }
    weapon_get_picture_step_first_angle(g);
    if (obj8(g, 0x3Du) >= 0x80u) {
        set_obj8(g, 0x3Du, 0u);
        set_obj8(g, OBJ_STEP, 4u);
        set_obj8(g, 0x3Au, 0x1Eu);
    }
}

ROUTINE(weapon_get_picture_second_turn) {
    if (obj8(g, 0x3Au) != 0u) {
        add_obj8(g, 0x3Au, -1);
        return;
    }
    weapon_get_picture_step_second_angle(g);
    if (obj8(g, 0x3Eu) >= 0x80u) {
        set_obj8(g, 0x3Eu, 0u);
        set_obj8(g, OBJ_STEP, 6u);
        set_obj8(g, 0x3Au, 0x1Eu);
    }
}

ROUTINE(weapon_get_picture_third_turn) {
    if (obj8(g, 0x3Au) != 0u) {
        add_obj8(g, 0x3Au, -1);
        return;
    }
    weapon_get_picture_step_third_angle(g);
    if (obj8(g, 0x3Fu) >= 0x80u) {
        set_obj8(g, 0x3Fu, 0u);
        set_obj8(g, OBJ_STEP, 8u);
        set_obj8(g, 0x3Au, 0x1Eu);
    }
}

ROUTINE(weapon_get_picture_shrink) {
    if (obj8(g, 0x3Au) != 0u) {
        add_obj8(g, 0x3Au, -1);
        return;
    }
    if (ram8(g, WRAM_FADE_PALETTE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    add_ram8(g, WRAM_FADE_PALETTE, 254);
    weapon_get_picture_step_first_angle(g);
    weapon_get_picture_step_second_angle(g);
    weapon_get_picture_step_third_angle(g);
}

ROUTINE(weapon_get_picture_step_first_angle) {
    add_obj8(g, 0x3Du, 3);
}

ROUTINE(weapon_get_picture_step_second_angle) {
    add_obj8(g, 0x3Eu, 3);
}

ROUTINE(weapon_get_picture_step_third_angle) {
    add_obj8(g, 0x3Fu, 3);
}

ROUTINE(weapon_get_picture_end) {
    show_layer_3_at_object(g);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x17u);
    add_ram8(g, 0x08A7u, 1);
    set_obj16(g, OBJ_ACTIVE, 0u);
    set_obj16(g, OBJ_SUB_STATE, 0u);
    set_obj16(g, OBJ_VISIBLE, 0u);
    set_ram16(g, WRAM_PALETTE + 2u, ram16(g, 0x1C942u));
    set_ram16(g, WRAM_PALETTE + 4u, ram16(g, 0x1C944u));
    set_ram16(g, WRAM_PALETTE + 6u, ram16(g, 0x1C946u));
    set_ram8(g, WRAM_PALETTE_DIRTY, 1u);
}

ROUTINE(weapon_get_picture_add_extra_turns) {
    if (ram8(g, WRAM_FADE_PALETTE + 8u) != 0u) {
        add_ram8(g, WRAM_FADE_PALETTE + 8u, -1);
        set_obj8(g, 0x3Du, obj8(g, 0x3Du) + ram8(g, WRAM_FADE_PALETTE + 11u));
    }
    if (ram8(g, WRAM_FADE_PALETTE + 9u) != 0u) {
        add_ram8(g, WRAM_FADE_PALETTE + 9u, -1);
        set_obj8(g, 0x3Eu, obj8(g, 0x3Eu) + ram8(g, WRAM_FADE_PALETTE + 12u));
    }
    if (ram8(g, WRAM_FADE_PALETTE + 10u) != 0u) {
        add_ram8(g, WRAM_FADE_PALETTE + 10u, -1);
        set_obj8(g, 0x3Fu, obj8(g, 0x3Fu) + ram8(g, WRAM_FADE_PALETTE + 13u));
    }
}

ROUTINE(weapon_get_picture_send_to_cx4) {
    set_ram8(g, WRAM_PICTURE_DRAWING, rom8(g, WEAPON_GET_PICTURE_LOAD_PICTURE_DRAWING + ram8(g, 0x0D4Fu)));
    set_ram8(g, WRAM_PICTURE_DRAWING + 1u, obj8(g, 0x3Du));
    set_ram8(g, WRAM_PICTURE_DRAWING + 2u, obj8(g, 0x3Eu));
    set_ram8(g, WRAM_PICTURE_DRAWING + 3u, obj8(g, 0x3Fu));
    set_ram8(g, WRAM_PICTURE_DRAWING + 4u, ram8(g, WRAM_FADE_PALETTE));
    set_ram8(g, WRAM_PICTURE_DRAWING + 5u, ram8(g, WRAM_FADE_PALETTE + 1u));
    set_ram8(g, WRAM_PICTURE_DRAWING + 6u, 0x10u);
    set_ram8(g, WRAM_PICTURE_DRAWING + 7u, ram8(g, WRAM_FADE_PALETTE + 3u));
    set_ram8(g, WRAM_BIG_UPLOAD_VRAM, 0u);
    set_ram8(g, WRAM_BIG_UPLOAD_VRAM + 1u, 0u);
    add_ram8(g, WRAM_PICTURE_QUEUE_SIZE, 8);
}

ROUTINE(weapon_get_picture_place_layer_3) {
    if (obj8(g, 0x3Cu) == 0u) {
        set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
        return;
    }
    show_layer_3_at_object(g);
}
