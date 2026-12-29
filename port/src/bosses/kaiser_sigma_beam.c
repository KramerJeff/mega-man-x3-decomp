#include "helpers.h"

ROUTINE(update_kaiser_sigma_beam) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: kaiser_sigma_beam_start(g); break;
    case 2u:
    case 6u:
    case 8u:
    case 0x0Au: kaiser_sigma_beam_run(g); break;
    case 4u: kaiser_sigma_beam_defeated(g); break;
    default: break;
    }
}

ROUTINE(kaiser_sigma_beam_start) {
    if (obj8(g, OBJ_SUB_STATE) != 0u) {
        set_ram8(g, 0x08EDu, 0u);
        set_ram8(g, 0x08F4u, 0u);
        set_ram8(g, WRAM_WINDOW_BG12, 0u);
        reg_write8(g, WBGLOG, 0u);
        reg_write8(g, WOBJLOG, 0u);
        set_ram8(g, WRAM_WINDOW_SPRITE_LOGIC, 0u);
        set_obj8(g, 0x3Cu, ram8(g, WRAM_WINDOW_MAIN));
        set_obj8(g, 0x3Du, ram8(g, WRAM_WINDOW_SUB));
        set_obj8(g, 0x34u, 0u);
        set_obj8(g, 0x35u, 0u);
        set_obj8(g, OBJ_DAMAGE, 4u);
        set_obj8(g, OBJ_STATE, 2u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        return;
    }
    uint8_t own_bank = g->db;
    copy_bytes(g, 0x000000u + 0x08EDu, 0x060000u + (uint16_t)SWEEPING_SEARCHLIGHT_START_DATA, 0x000Eu);
    g->db = 0u;
    g->db = own_bank;
    uint16_t index = 0x00FEu;
    do {
        set_ram16(g, 0x1E000u + index, 0xFFFFu);
        set_ram16(g, 0x1E200u + index, 0xFFFFu);
        set_ram16(g, 0x1E100u + index, 0u);
        set_ram16(g, 0x1E300u + index, 0u);
        index = index - 2u;
    } while ((index & 0x8000u) == 0u);
    set_obj16(g, 0x36u, 0u);
    set_obj16(g, 0x38u, 0u);
    set_ram16(g, WRAM_PALETTE, 0x7210u);
    set_obj16(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    g->y = 0x00FBu;
}

ROUTINE(kaiser_sigma_beam_run) {
    if (ram8(g, WRAM_SCENE_VARS + 1u) == 4u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 8u);
    }
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: kaiser_sigma_beam_wait_for_order(g); break;
    case 2u: kaiser_sigma_beam_place(g); break;
    case 4u: kaiser_sigma_beam_widen(g); break;
    case 6u: kaiser_sigma_beam_hold(g); break;
    case 8u: kaiser_sigma_beam_narrow(g); break;
    case 0x0Au: kaiser_sigma_beam_end(g); break;
    default: break;
    }
}

ROUTINE(kaiser_sigma_beam_wait_for_order) {
    if (ram8(g, WRAM_SCENE_VARS + 5u) == 1u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
}

ROUTINE(kaiser_sigma_beam_place) {
    if (ram8(g, WRAM_KAISER_LEFT_ARM_ANIM) == 9u) {
        set_obj8(g, 0x34u, 0xC0u);
        set_obj8(g, 0x35u, 0u);
        set_obj16(g, 0x36u, ram16(g, WRAM_CAMERA_X) + 0x0084u);
        set_obj16(g, 0x38u, ram16(g, WRAM_CAMERA_Y) + 0x0064u);
        set_obj16(g, OBJ_WALL_TILE, 0x0064u);
    } else {
        if (ram8(g, WRAM_KAISER_LEFT_ARM_ANIM) != 0x0Fu) {
            return;
        }
        set_obj8(g, 0x34u, 0xC0u);
        set_obj8(g, 0x35u, 0u);
        set_obj16(g, 0x36u, ram16(g, WRAM_CAMERA_X) + 0x0084u);
        set_obj16(g, 0x38u, ram16(g, WRAM_CAMERA_Y) + 0x0074u);
        set_obj16(g, OBJ_WALL_TILE, 0x0074u);
    }
    set_obj8(g, OBJ_SUB_STATE, 4u);
    kaiser_sigma_beam_set_up_window(g);
    kaiser_sigma_beam_set_edges(g);
    uint8_t index = 0u;
    if (ram8(g, WRAM_KAISER_LEFT_ARM_ANIM) == 9u) {
        searchlight_load_lines_long(g);
        index = (uint8_t)g->y;
    } else {
        copy_light_beam_windows_long(g);
        index = (uint8_t)g->y;
    }
    set_ram8(g, 0x08EDu, 1u);
    set_ram8(g, 0x08F4u, 1u);
    set_ram8(g, WRAM_MESSAGE_STATE, 0x80u);
    g->y = index;
}

ROUTINE(kaiser_sigma_beam_widen) {
    if ((ram8(g, WRAM_FRAME_COUNTER) & 1u) == 0u) {
        add_obj8(g, 0x35u, 1);
        if (0x30u == obj8(g, 0x35u)) {
            set_obj8(g, 0x35u, 0x30u);
            set_obj8(g, OBJ_SUB_STATE, 6u);
            set_obj8(g, 0x3Au, 0x78u);
        }
    }
    kaiser_sigma_beam_drain_player(g);
    kaiser_sigma_beam_set_up_window(g);
    kaiser_sigma_beam_set_edges(g);
    uint8_t index = 0u;
    if (ram8(g, WRAM_KAISER_LEFT_ARM_ANIM) == 9u) {
        searchlight_load_lines_long(g);
        index = (uint8_t)g->y;
    } else {
        copy_light_beam_windows_long(g);
        index = (uint8_t)g->y;
    }
    set_ram8(g, 0x08EDu, 1u);
    set_ram8(g, 0x08F4u, 1u);
    set_ram8(g, WRAM_MESSAGE_STATE, 0x80u);
    g->y = index;
}

ROUTINE(kaiser_sigma_beam_hold) {
    add_obj8(g, 0x3Au, -1);
    if (obj8(g, 0x3Au) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 8u);
    }
    kaiser_sigma_beam_drain_player(g);
    kaiser_sigma_beam_set_up_window(g);
    kaiser_sigma_beam_set_edges(g);
    uint8_t index = 0u;
    if (ram8(g, WRAM_KAISER_LEFT_ARM_ANIM) == 9u) {
        searchlight_load_lines_long(g);
        index = (uint8_t)g->y;
    } else {
        copy_light_beam_windows_long(g);
        index = (uint8_t)g->y;
    }
    set_ram8(g, 0x08EDu, 1u);
    set_ram8(g, 0x08F4u, 1u);
    set_ram8(g, WRAM_MESSAGE_STATE, 0x80u);
    g->y = index;
}

ROUTINE(kaiser_sigma_beam_narrow) {
    uint8_t index = 0u;
    if (obj8(g, 0x35u) != 0u) {
        kaiser_sigma_beam_drain_player(g);
        add_obj8(g, 0x35u, -1);
        if (obj8(g, 0x35u) != 0u) {
            kaiser_sigma_beam_set_up_window(g);
            kaiser_sigma_beam_set_edges(g);
            if (ram8(g, WRAM_KAISER_LEFT_ARM_ANIM) == 9u) {
                searchlight_load_lines_long(g);
                index = (uint8_t)g->y;
            } else {
                copy_light_beam_windows_long(g);
                index = (uint8_t)g->y;
            }
            set_ram8(g, 0x08EDu, 1u);
            set_ram8(g, 0x08F4u, 1u);
            set_ram8(g, WRAM_MESSAGE_STATE, 0x80u);
            g->y = index;
            return;
        }
    }
    set_obj8(g, OBJ_SUB_STATE, 0x0Au);
    kaiser_sigma_beam_set_up_window(g);
    kaiser_sigma_beam_set_edges(g);
    if (ram8(g, WRAM_KAISER_LEFT_ARM_ANIM) == 9u) {
        searchlight_load_lines_long(g);
        index = (uint8_t)g->y;
    } else {
        copy_light_beam_windows_long(g);
        index = (uint8_t)g->y;
    }
    set_ram8(g, 0x08EDu, 1u);
    set_ram8(g, 0x08F4u, 1u);
    set_ram8(g, WRAM_MESSAGE_STATE, 0x80u);
    g->y = index;
}

ROUTINE(kaiser_sigma_beam_end) {
    uint16_t second = g->y;
    set_ram8(g, 0x08EDu, 0u);
    set_ram8(g, 0x08F4u, 0u);
    set_ram8(g, WRAM_WINDOW_MAIN, obj8(g, 0x3Cu));
    reg_write8(g, TMW, obj8(g, 0x3Cu));
    set_ram8(g, WRAM_WINDOW_SUB, obj8(g, 0x3Du));
    reg_write8(g, TSW, obj8(g, 0x3Du));
    set_obj8(g, OBJ_X_ACCEL, 0u);
    uint16_t index = 0x00FEu;
    do {
        set_ram16(g, 0x1E000u + index, 0xFFFFu);
        set_ram16(g, 0x1E200u + index, 0xFFFFu);
        set_ram16(g, 0x1E100u + index, 0u);
        set_ram16(g, 0x1E300u + index, 0u);
        index = index - 2u;
    } while ((index & 0x8000u) == 0u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_ram8(g, WRAM_SCENE_VARS + 5u, ram8(g, WRAM_SCENE_VARS + 5u) | 0x80u);
    if (ram8(g, WRAM_SCENE_VARS + 1u) != 4u) {
        g->y = second;
        return;
    }
    hide_searchlight_long(g);
    g->y = second;
    remove_enemy(g);
}

ROUTINE(kaiser_sigma_beam_defeated) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: kaiser_sigma_beam_wait_for_order(g); break;
    case 2u: kaiser_sigma_beam_place(g); break;
    case 4u: kaiser_sigma_beam_widen(g); break;
    case 6u: kaiser_sigma_beam_hold(g); break;
    case 8u: kaiser_sigma_beam_narrow(g); break;
    case 0x0Au: kaiser_sigma_beam_end(g); break;
    default: break;
    }
}

ROUTINE(kaiser_sigma_beam_set_up_window) {
    if (obj8(g, OBJ_X_ACCEL) == 0u) {
        add_obj8(g, OBJ_X_ACCEL, 1);
        return;
    }
    set_ram8(g, WRAM_WINDOW_BG12, 0x22u);
    set_ram8(g, WRAM_WINDOW_BG34, 0u);
    set_ram8(g, WRAM_WINDOW_OBJ, 0u);
    reg_write8(g, TMW, 0x17u);
    set_ram8(g, WRAM_WINDOW_MAIN, 0x17u);
    set_ram8(g, WRAM_COLOUR_SELECT, (ram8(g, WRAM_COLOUR_SELECT) & 3u) | 0x82u);
}

ROUTINE(kaiser_sigma_beam_set_edges) {
    reg_write16(g, 0x7F8Cu, (uint8_t)(obj8(g, 0x34u) - obj16(g, 0x35u)));
    reg_write16(g, 0x7F8Fu, (uint8_t)(obj8(g, 0x34u) + obj16(g, 0x35u)));
    reg_write16(g, 0x7F92u, 0u);
    kaiser_sigma_beam_build_lines(g);
}

ROUTINE(kaiser_sigma_beam_build_lines) {
    reg_write16(g, 0x7F80u, ram16(g, WRAM_CAMERA_X));
    reg_write16(g, 0x7F83u, ram16(g, WRAM_CAMERA_Y));
    reg_write16(g, 0x7F86u, obj16(g, 0x36u));
    reg_write16(g, 0x7F89u, obj16(g, 0x38u));
    uint8_t index = 0x12u;
    do {
        reg_write8(g, 0x7F82u + index, 0u);
        index = index - 3u;
    } while ((index & 0x80u) == 0u);
    set_a8(g, 2u);
    g->y = 0x0022u;
    cx4_run(g);
}

ROUTINE(kaiser_sigma_beam_drain_player) {
    if ((ram8(g, WRAM_ARMOUR) & 4u) != 0u) {
        if ((ram8(g, WRAM_FRAME_COUNTER) & 0x0Fu) != 0u) {
            return;
        }
    } else if ((ram8(g, WRAM_FRAME_COUNTER) & 7u) != 0u) {
        return;
    }
    if (ram8(g, 0x1E000u + ram8(g, WRAM_PLAYER_Y)) < ram8(g, WRAM_PLAYER_X) && ram8(g, 0x1E100u + ram8(g, WRAM_PLAYER_Y)) >= ram8(g, WRAM_PLAYER_X) && (ram8(g, WRAM_PLAYER_HEALTH) & 0x3Fu) != 0u) {
        uint8_t value = (ram8(g, WRAM_PLAYER_HEALTH) & 0x3Fu) - 1u;
        if (value != 0u) {
            set_ram8(g, WRAM_PLAYER_HEALTH, value);
            play_sound_centred(g, 0x0Du);
            return;
        }
        damage_player(g);
    }
}
