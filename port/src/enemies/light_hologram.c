#include "helpers.h"

ROUTINE(update_light_hologram) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: light_hologram_start(g); break;
    case 2u: light_hologram_run(g); break;
    case 4u: light_hologram_remove(g); break;
    default: break;
    }
}

ROUTINE(light_hologram_start) {
    init_object(g);
    g->y = 0x00E4u;
    load_palette_set(g);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 1u);
    reset_charge_with_sound(g);
    load_weapon_palette_long(g);
    add_ram8(g, WRAM_PLAYER_CHARGE_OFF, 1);
    set_obj8(g, OBJ_GROUP, 0x89u);
    set_obj8(g, OBJ_TILE_BASE, 0x80u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, 0x35u, 3u);
    set_obj8(g, 0x36u, 0u);
    set_obj8(g, 0x38u, 0u);
    if (ram8(g, WRAM_STAGE) == 0x0Au || ram8(g, WRAM_STAGE) == 6u) {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
    }
    set_ram8(g, WRAM_PLAYER_FACING, (obj8(g, OBJ_ATTR) & 0x40u) ^ 0x40u);
    set_a8(g, 0xF6u);
    g->y = 2u;
    sound_queue_long(g);
}

ROUTINE(light_hologram_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: light_hologram_appear(g); break;
    case 2u: light_hologram_talk(g); break;
    case 4u: light_hologram_vanish(g); break;
    default: break;
    }
    if (obj8(g, 0x36u) == 0u) {
        draw_on_screen(g);
    }
    add_obj8(g, 0x35u, -1);
    if (obj8(g, 0x35u) == 0u) {
        set_obj8(g, 0x36u, obj8(g, 0x36u) ^ 1u);
        set_obj8(g, 0x35u, rom8(g, LIGHT_HOLOGRAM_RUN_DATA + obj8(g, 0x36u)));
    }
}

ROUTINE(capsule_upgrade_draw_unused) {
    draw_on_screen(g);
}

ROUTINE(light_hologram_appear) {
    if (obj8(g, OBJ_STEP) == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        start_anim(g, 0u);
        return;
    }
    step_anim(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj8(g, OBJ_STEP, 0u);
        start_anim(g, 1u);
        uint16_t second = g->y;
        set_ram8(g, 8u, rom8(g, LIGHT_HOLOGRAM_APPEAR_DATA + (uint8_t)(ram8(g, WRAM_STAGE) << 1)));
        if (rom8(g, LIGHT_HOLOGRAM_APPEAR_DATA_2 + (uint8_t)(ram8(g, WRAM_STAGE) << 1)) != 0u) {
            set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) | 4u);
        }
        light_hologram_open_message(g);
        index = second;
    }
    g->y = index;
}

ROUTINE(light_hologram_talk) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: light_hologram_talk_begin(g); break;
    case 2u:
    case 6u:
    case 0x0Au: light_hologram_talk_speak(g); break;
    case 4u: light_hologram_talk_second_message(g); break;
    case 8u: light_hologram_talk_third_message(g); break;
    case 0x0Cu: light_hologram_talk_end(g); break;
    default: break;
    }
}

ROUTINE(light_hologram_talk_begin) {
    uint8_t index = 0u;
    if (ram8(g, WRAM_MESSAGE_CUE) == 0u) {
        index = (uint8_t)g->y;
    } else {
        if ((ram8(g, WRAM_PROGRESS_FLAGS) & 3u) == 0u) {
            play_sound_centred(g, 0x5Bu);
        }
        add_obj8(g, OBJ_STEP, 1);
        add_obj8(g, OBJ_STEP, 1);
        start_anim(g, 2u);
        set_obj8(g, 0x37u, ram8(g, WRAM_MESSAGE_PAUSED));
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(light_hologram_talk_speak) {
    if ((ram8(g, WRAM_MESSAGE_STATE) & 0x80u) == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        add_obj8(g, OBJ_STEP, 1);
        return;
    }
    uint8_t index_2 = 0u;
    if (ram8(g, WRAM_MESSAGE_RUNNING) == 0u) {
        index_2 = (uint8_t)g->y;
    } else {
        uint8_t index = 0u;
        if (ram8(g, WRAM_MESSAGE_PAUSED) == obj8(g, 0x37u)) {
            index = (uint8_t)g->y;
        } else if (obj8(g, 0x37u) != 0u) {
            start_anim(g, 2u);
            index = (uint8_t)g->y;
        } else {
            start_anim(g, 1u);
            index = (uint8_t)g->y;
        }
        g->y = index;
        step_anim(g);
        index_2 = (uint8_t)g->y;
    }
    set_obj8(g, 0x37u, ram8(g, WRAM_MESSAGE_PAUSED));
    g->y = index_2;
}

ROUTINE(light_hologram_talk_second_message) {
    if ((ram8(g, WRAM_MESSAGE_FLAGS + 1u) & 4u) == 0u) {
        light_hologram_talk_end(g);
        return;
    }
    add_obj8(g, OBJ_STEP, 1);
    add_obj8(g, OBJ_STEP, 1);
    set_ram8(g, 8u, rom8(g, LIGHT_HOLOGRAM_APPEAR_DATA_2 + (uint8_t)(ram8(g, WRAM_STAGE) << 1)));
    if (obj8(g, OBJ_PARAM) == 0u) {
        set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) & 0xFBu);
    }
    light_hologram_open_message(g);
}

ROUTINE(light_hologram_talk_third_message) {
    if ((ram8(g, WRAM_MESSAGE_FLAGS + 1u) & 4u) == 0u) {
        light_hologram_talk_end(g);
        return;
    }
    add_obj8(g, OBJ_STEP, 1);
    add_obj8(g, OBJ_STEP, 1);
    set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) & 0xFBu);
    set_ram8(g, 8u, rom8(g, LIGHT_HOLOGRAM_TALK_THIRD_MESSAGE_DATA + (uint8_t)(obj8(g, OBJ_PARAM) - 1u)));
    light_hologram_open_message(g);
}

ROUTINE(light_hologram_talk_end) {
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(light_hologram_vanish) {
    if (obj8(g, OBJ_STEP) == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        set_a8(g, 0xF5u);
        g->y = 0x0010u;
        sound_queue_long(g);
        start_anim(g, 5u);
        return;
    }
    step_anim(g);
    uint16_t second_2 = g->y;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) != 0u) {
        set_a8(g, 0xF1u);
        sound_queue_long(g);
    }
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = second_2;
    } else {
        set_obj8(g, OBJ_STATE, 4u);
        g->y = 0x00A0u;
        load_palette_set(g);
        uint16_t second = g->y;
        add_ram8(g, WRAM_PLAYER_CHARGE_OFF, -1);
        player_end_scene_wait(g);
        set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, ram16(g, 0x1F000u));
        set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, ram16(g, 0x1F002u));
        set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, ram16(g, 0x1F004u));
        set_ram16(g, WRAM_CAMERA_TARGET_MAX_Y, ram16(g, 0x1F006u));
        index = second;
    }
    g->y = index;
}

ROUTINE(capsule_upgrade_unused_long_return) {
    (void)g;
}

ROUTINE(capsule_upgrade_unused_return) {
    (void)g;
}

ROUTINE(light_hologram_remove) {
    add_ram8(g, WRAM_PAUSE_OFF, -1);
    remove_object(g);
}

ROUTINE(light_hologram_open_message) {
    set_ram8(g, 0u, 0x80u);
    set_ram8(g, 2u, 0x50u);
    set_ram8(g, 4u, 0x58u);
    set_ram8(g, 6u, 0x30u);
    open_message_window_at(g);
}
