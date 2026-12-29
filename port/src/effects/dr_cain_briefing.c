#include "helpers.h"

ROUTINE(update_dr_cain_briefing) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: dr_cain_briefing_start(g); break;
    case 2u: dr_cain_briefing_run(g); break;
    case 4u: dr_cain_briefing_remove(g); break;
    default: break;
    }
}

ROUTINE(dr_cain_briefing_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_ATTR, 0x39u);
    set_obj8(g, OBJ_SPRITE_SET, 0x9Fu);
    start_anim(g, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    add_ram8(g, WRAM_VEHICLE_ACTIVE, -1);
    set_ram8(g, WRAM_VEHICLE_TYPE, 1u);
    set_ram8(g, WRAM_VEHICLE_SUB_STATE, 0u);
    uint8_t index = 0u;
    uint8_t value = 0u;
    if (ram8(g, WRAM_PLAY_SUB_STEP) == 0x10u) {
        value = 8u;
        index = 0x53u;
    } else {
        add_obj8(g, OBJ_STEP, 1);
        set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) | 4u);
        value = 0x0Au;
        index = 0x3Du;
    }
    set_ram8(g, WRAM_VEHICLE_STATE, value);
    set_obj8(g, OBJ_X_ACCEL, index);
    draw_on_screen(g);
}

ROUTINE(dr_cain_briefing_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: dr_cain_briefing_begin(g); break;
    case 2u: dr_cain_briefing_wait_text(g); break;
    case 4u: dr_cain_briefing_idle(g); break;
    case 6u: dr_cain_briefing_nothing(g); break;
    default: break;
    }
    uint8_t index = 0u;
    if (ram8(g, WRAM_MESSAGE_PAUSED) != 0u) {
        index = (uint8_t)g->y;
    } else {
        step_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(dr_cain_briefing_begin) {
    if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        player_enter_door(g);
        set_a8(g, obj8(g, OBJ_X_ACCEL));
        open_message_window(g);
    }
}

ROUTINE(dr_cain_briefing_wait_text) {
    uint16_t second = g->y;
    if ((obj8(g, OBJ_X_ACCEL) & 0x80u) != 0u) {
        set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) & 0xFBu);
    }
    if ((ram8(g, WRAM_MESSAGE_STATE) & 0x80u) == 0u) {
        if (obj8(g, OBJ_STEP) == 0u || (obj8(g, OBJ_X_ACCEL) & 0x80u) != 0u) {
            set_obj8(g, OBJ_SUB_STATE, 6u);
            force_teleport_out(g);
            return;
        }
        uint8_t value = 0u;
        if ((ram8(g, WRAM_PROGRESS_FLAGS) & 0x40u) == 0u) {
            value = rom8(g, DR_CAIN_BRIEFING_WAIT_TEXT_DATA + obj8(g, OBJ_Y_ACCEL));
        } else {
            value = rom8(g, DR_CAIN_BRIEFING_WAIT_TEXT_DATA_2 + obj8(g, OBJ_Y_ACCEL));
        }
        set_obj8(g, OBJ_X_ACCEL, value);
        set_a8(g, value & 0x7Fu);
        open_message_window(g);
        add_obj8(g, OBJ_Y_ACCEL, 1);
    }
    uint8_t index = 0u;
    if (ram8(g, WRAM_MESSAGE_CUE) != 3u) {
        index = second;
    } else {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        start_anim(g, 1u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(dr_cain_briefing_idle) {
    if (ram8(g, WRAM_MESSAGE_CUE) == 3u) {
        dr_cain_briefing_nothing(g);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
    start_anim(g, 0u);
    dr_cain_briefing_nothing(g);
}

ROUTINE(dr_cain_briefing_nothing) {
    (void)g;
}

ROUTINE(dr_cain_briefing_remove) {
    remove_object(g);
}
