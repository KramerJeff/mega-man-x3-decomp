#include "helpers.h"

ROUTINE(update_buffalo_effect) {
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: buffalo_overlay_run(g); break;
    case 2u: buffalo_shot_tip_run(g); break;
    case 4u: ice_block_run(g); break;
    default: break;
    }
}

ROUTINE(buffalo_overlay_run) {
    if (ram8(g, WRAM_SCENE_VARS + 1u) == 4u) {
        remove_object(g);
        return;
    }
    uint8_t value = near8(g, obj16(g, OBJ_X_SPEED) + 0x3Du) & 3u;
    if (value == 0u) {
        set_obj8(g, OBJ_Y_SPEED, value);
        g->y = (uint8_t)g->y;
        return;
    }
    uint8_t index = 0u;
    if (value == obj8(g, OBJ_Y_SPEED)) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_Y_SPEED, value);
        start_anim(g, 2u);
        index = (uint8_t)g->y;
    }
    buffalo_overlay_place(g);
    draw_on_screen(g);
    g->y = index;
    step_anim(g);
}

ROUTINE(buffalo_overlay_place) {
    set_obj8(g, OBJ_ATTR, near8(g, obj16(g, OBJ_X_SPEED) + OBJ_ATTR) + 2u);
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        set_obj16(g, OBJ_X, rom16(g, BUFFALO_OVERLAY_PLACE_DATA_2) + near16(g, obj16(g, OBJ_X_SPEED) + OBJ_X));
    } else {
        set_obj16(g, OBJ_X, rom16(g, BUFFALO_OVERLAY_PLACE_DATA) + near16(g, obj16(g, OBJ_X_SPEED) + OBJ_X));
    }
    set_obj16(g, OBJ_Y, rom16(g, BUFFALO_OVERLAY_PLACE_DATA_3) + near16(g, obj16(g, OBJ_X_SPEED) + OBJ_Y));
    g->y = (uint8_t)g->y;
}

ROUTINE(buffalo_shot_tip_run) {
    uint16_t value = 0u;
    if ((near8(g, obj16(g, OBJ_X_SPEED) + OBJ_ATTR) & 0x40u) == 0u) {
        value = 0xFFFAu;
    } else {
        value = 6u;
    }
    set_obj16(g, OBJ_X, value + near16(g, obj16(g, OBJ_X_SPEED) + OBJ_X_SPEED));
    uint16_t y = near16(g, obj16(g, OBJ_X_SPEED) + OBJ_Y);
    set_obj16(g, OBJ_Y, y);
    set_obj8(g, OBJ_ATTR, near8(g, obj16(g, OBJ_X_SPEED) + OBJ_ATTR) ^ 0x40u);
    set_obj8(g, OBJ_SUB_STATE, near8(g, obj16(g, OBJ_X_SPEED) + OBJ_SUB_STATE));
    if (obj8(g, OBJ_SUB_STATE) != 2u) {
        if ((int8_t)(obj8(g, OBJ_SUB_STATE) - 4u) < 0) {
            g->y = (uint8_t)g->y;
            return;
        }
        g->y = (uint8_t)g->y;
        remove_object(g);
        return;
    }
    uint8_t index = 0u;
    if (obj8(g, OBJ_STEP) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 1u);
        g->a = (high_byte(y) << 8) | 0x0Du;
        set_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(ice_block_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: ice_block_start(g); break;
    case 2u: ice_block_form(g); break;
    case 4u: ice_block_hold(g); break;
    default: break;
    }
}

ROUTINE(ice_block_start) {
    player_enter_door(g);
    set_ram8(g, 0x1CD91u, 0u);
    set_ram8(g, 0x1CD92u, 0u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    start_anim(g, 4u);
    set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_PLAYER_Y));
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(ice_block_form) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_ram8(g, 0x1CD91u, 0x1Eu);
        set_ram8(g, 0x1CD92u, 0u);
        set_obj8(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
    }
    set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_PLAYER_Y));
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(ice_block_hold) {
    if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x1Eu) {
        ice_block_count_presses(g);
        if (ram8(g, 0x1CD90u) != 0u) {
            set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
            set_obj16(g, OBJ_Y, ram16(g, WRAM_PLAYER_Y));
            draw_on_screen(g);
            step_anim(g);
            return;
        }
    }
    set_ram8(g, 0x1CD90u, 0u);
    set_ram8(g, 0u, 2u);
    set_ram8(g, 1u, 0x2Bu);
    set_a8(g, 0x0Fu);
    spawn_debris_piece(g);
    set_a8(g, 0x10u);
    spawn_debris_piece(g);
    set_a8(g, 0x11u);
    spawn_debris_piece(g);
    set_a8(g, 0x12u);
    spawn_debris_piece(g);
    set_a8(g, 0x0Eu);
    spawn_debris_piece(g);
    play_sound_centred(g, 0x2Cu);
    remove_object(g);
}

ROUTINE(ice_block_count_presses) {
    if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x80u) != 0u || ram8(g, WRAM_PLAYER_HEALTH) == 0u) {
        set_ram8(g, 0x1CD90u, 0u);
        return;
    }
    if ((ram8(g, WRAM_PAD1_PRESSED) | ram8(g, WRAM_PAD1_PRESSED + 1u)) != 0u) {
        add_ram8(g, 0x1CD92u, 1);
    }
    add_ram8(g, 0x1CD91u, -1);
    if (ram8(g, 0x1CD91u) == 0u) {
        if ((int8_t)(ram8(g, 0x1CD92u) - 8u) >= 0) {
            set_ram8(g, 0x1CD90u, 0u);
            player_end_scene_wait(g);
        }
        set_ram8(g, 0x1CD91u, 0x1Eu);
        set_ram8(g, 0x1CD92u, 0u);
    }
}
