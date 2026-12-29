#include "helpers.h"

ROUTINE(update_rival_fusion) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: rival_fusion_start(g); break;
    case 2u: rival_fusion_run(g); break;
    case 4u: rival_fusion_remove(g); break;
    default: break;
    }
}

ROUTINE(rival_fusion_start) {
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: rival_fusion_start_scene(g); break;
    case 2u: rival_fusion_start_bit(g); break;
    case 4u: rival_fusion_start_byte(g); break;
    default: break;
    }
}

ROUTINE(rival_fusion_start_scene) {
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        set_a8(g, 0xF6u);
        g->y = 1u;
        sound_queue_long(g);
        set_obj8(g, OBJ_SUB_STATE, 1u);
        set_ram8(g, WRAM_FIXED_RED, 0u);
        set_ram8(g, WRAM_FIXED_GREEN, 0u);
        set_ram8(g, WRAM_FIXED_BLUE, 0u);
        set_ram8(g, WRAM_COLOUR_MATH, 0u);
        reg_write8(g, CGADSUB, 0u);
        player_enter_door(g);
        return;
    }
    if ((uint8_t)(obj8(g, OBJ_SUB_STATE) - 1u) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_ram8(g, WRAM_SECTION_DATA, 0x0Du);
        start_load_section_sprites_long(g);
        return;
    }
    uint8_t index = 0u;
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_ram8(g, 0x1CD90u, 0u);
        set_obj8(g, 0x34u, 3u);
        if ((ram8(g, WRAM_RIVALS_BEATEN) & 2u) == 0u) {
            rival_fusion_spawn_bit(g);
        }
        if ((ram8(g, WRAM_RIVALS_BEATEN) & 0x0Cu) != 0x0Cu) {
            rival_fusion_spawn_byte(g);
        }
        if (obj8(g, 0x34u) == 3u) {
            set_ram8(g, WRAM_FINAL_STAGE, 1u);
            add_ram8(g, WRAM_STAGE_END, 1);
            remove_object(g);
            return;
        }
        set_obj8(g, OBJ_STATE, 2u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        uint8_t own_bank = g->db;
        copy_bytes(g, 0x7F0000u + 0xC940u, 0x000000u + 0x0300u, 0x0100u);
        g->db = 0x7Fu;
        g->db = own_bank;
        index = 0x40u;
    }
    g->y = index;
}

ROUTINE(rival_fusion_start_bit) {
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x00A0u);
    set_obj16(g, OBJ_Y_ACCEL, ram16(g, WRAM_CAMERA_Y) + 0x00A0u);
    set_obj16(g, OBJ_Y, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0x0020u);
    set_obj16(g, OBJ_X_SPEED, 0x00F0u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, 0x39u, 0u);
    g->a = 3u;
    set_anim(g);
}

ROUTINE(rival_fusion_start_byte) {
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x00D0u);
    set_obj16(g, OBJ_Y_ACCEL, ram16(g, WRAM_CAMERA_Y) + 0x00A0u);
    set_obj16(g, OBJ_Y, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0x0020u);
    set_obj16(g, OBJ_X_SPEED, 0x00F0u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, 0x39u, 0u);
    g->a = 5u;
    set_anim(g);
}

ROUTINE(rival_fusion_run) {
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: rival_fusion_scene(g); break;
    case 2u: rival_fusion_bit(g); break;
    case 4u: rival_fusion_byte(g); break;
    default: break;
    }
}

ROUTINE(rival_fusion_scene) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: rival_fusion_scene_open_message(g); break;
    case 2u: rival_fusion_scene_wait_for_message(g); break;
    case 4u: rival_fusion_scene_fade_to_white(g); break;
    case 6u: rival_fusion_scene_widen_window(g); break;
    case 8u: rival_fusion_scene_spawn_godkarmachine(g); break;
    default: break;
    }
}

ROUTINE(rival_fusion_scene_open_message) {
    if (ram8(g, 0x1CD90u) == 0u) {
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_ram8(g, 8u, 0x4Cu - obj8(g, 0x34u));
    set_a8(g, ram8(g, 8u));
    open_message_window(g);
}

ROUTINE(rival_fusion_scene_wait_for_message) {
    if ((ram8(g, WRAM_MESSAGE_STATE) & 0x80u) == 0u) {
        set_ram8(g, 0x1CD90u, 2u);
        set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) | 0x80u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        uint8_t index = 0x3Eu;
        do {
            set_ram16(g, 0x1CB00u + index, 0x7FFFu);
            index = index - 2u;
        } while ((index & 0x80u) == 0u);
        set_ram16(g, WRAM_PALETTE, 0x7FFFu);
    }
}

ROUTINE(rival_fusion_scene_fade_to_white) {
    set_ram16(g, WRAM_PALETTE, 0x7FFFu);
    set_ram16(g, 8u, 0x0020u);
    g->x = 0x01C0u;
    step_palette_to_target(g);
    if (!g->c) {
        set_ram8(g, WRAM_MESSAGE_STATE, ram8(g, WRAM_MESSAGE_STATE) | 0x80u);
        reg_write8(g, WH0, obj8(g, OBJ_X));
        reg_write8(g, WH1, obj8(g, OBJ_X));
        set_obj8(g, 0x35u, obj8(g, OBJ_X));
        set_obj8(g, 0x36u, obj8(g, OBJ_X));
        set_obj8(g, 0x39u, 0u);
        reg_write8(g, TMW, 3u);
        set_ram8(g, WRAM_WINDOW_MAIN, 3u);
        set_ram8(g, WRAM_WINDOW_BG12, 0x22u);
        reg_write8(g, W12SEL, 0x22u);
        set_obj8(g, OBJ_SUB_STATE, 6u);
    }
    g->y = (uint8_t)g->y;
}

ROUTINE(rival_fusion_scene_widen_window) {
    add_obj8(g, 0x39u, 1);
    uint8_t value = 0u;
    if ((int8_t)(obj8(g, 0x39u) - 0x10u) < 0) {
        value = 1u;
    } else if ((int8_t)(obj8(g, 0x39u) - 0x20u) < 0) {
        value = 2u;
    } else {
        value = 4u;
    }
    set_obj8(g, 0x38u, value);
    if (obj8(g, 0x36u) != 0xFFu) {
        uint8_t value_2 = 0u;
        if ((uint8_t)(obj8(g, 0x36u) + obj8(g, 0x38u)) >= 0x80u) {
            value_2 = obj8(g, 0x36u) + obj8(g, 0x38u);
        } else {
            value_2 = 0xFFu;
        }
        set_obj8(g, 0x36u, value_2);
        reg_write8(g, WH1, value_2);
    }
    if (obj8(g, 0x35u) != 0u) {
        uint8_t value_3 = 0u;
        if ((uint8_t)(obj8(g, 0x35u) - obj8(g, 0x38u)) < 0xF0u) {
            value_3 = obj8(g, 0x35u) - obj8(g, 0x38u);
        } else {
            value_3 = 0u;
        }
        set_obj8(g, 0x35u, value_3);
        reg_write8(g, WH0, value_3);
        return;
    }
    set_ram8(g, 0x1CD90u, 3u);
    uint8_t index = 0xDEu;
    do {
        set_ram16(g, 0x0320u + index, 0x7FFFu);
        index = index - 2u;
    } while (index != 0u);
    set_ram16(g, WRAM_PALETTE_DIRTY, 1u);
    set_obj16(g, OBJ_SUB_STATE, 8u);
}

ROUTINE(rival_fusion_scene_spawn_godkarmachine) {
    if (ram8(g, WRAM_BOSS_VARS + 64u) != 3u) {
        return;
    }
    find_enemy_slot(g);
    if (!g->z) {
        return;
    }
    set_near8(g, g->x, near8(g, g->x) + 1u);
    set_near8(g, g->x + OBJ_TYPE, 0x5Du);
    remove_object(g);
}

ROUTINE(rival_fusion_bit) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: rival_fusion_bit_beam_in(g); break;
    case 2u: rival_fusion_bit_talk(g); break;
    case 4u: rival_fusion_bit_step_in(g); break;
    default: break;
    }
}

ROUTINE(rival_fusion_bit_beam_in) {
    beam_in_as_two_images(g);
    if (g->z) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj8(g, 0x39u, 0x18u);
        set_obj8(g, 0x3Au, 0x18u);
        set_ram8(g, 0x1CD90u, 1u);
    }
    draw_on_screen(g);
}

ROUTINE(rival_fusion_bit_talk) {
    uint8_t index_2 = 0u;
    if (ram8(g, WRAM_MESSAGE_RUNNING) != 2u) {
        index_2 = (uint8_t)g->y;
    } else if (ram8(g, WRAM_MESSAGE_CUE) != 2u) {
        index_2 = (uint8_t)g->y;
    } else {
        uint8_t index = 0u;
        if (ram8(g, WRAM_MESSAGE_PAUSED) == obj8(g, 0x3Au)) {
            index = (uint8_t)g->y;
        } else if (obj8(g, 0x3Au) != 0u) {
            set_obj8(g, 0x3Au, ram8(g, WRAM_MESSAGE_PAUSED));
            start_anim(g, 4u);
            index = (uint8_t)g->y;
        } else {
            set_obj8(g, 0x3Au, ram8(g, WRAM_MESSAGE_PAUSED));
            start_anim(g, 3u);
            index = (uint8_t)g->y;
        }
        g->y = index;
        step_anim(g);
        index_2 = (uint8_t)g->y;
    }
    if ((ram8(g, WRAM_MESSAGE_STATE) & 0x80u) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
    g->y = index_2;
    draw_on_screen(g);
}

ROUTINE(rival_fusion_bit_step_in) {
    if ((int8_t)(ram8(g, 0x1CD90u) - 2u) < 0) {
        draw_on_screen(g);
        return;
    }
    if (obj8(g, 0x39u) != 0u) {
        add_obj8(g, 0x39u, -1);
        add_obj8(g, OBJ_X, 1);
        set_obj8(g, OBJ_LAYER, 2u);
    }
    if (ram8(g, 0x1CD90u) == 3u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
    draw_on_screen(g);
}

ROUTINE(rival_fusion_byte) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: rival_fusion_byte_beam_in(g); break;
    case 2u: rival_fusion_byte_talk(g); break;
    case 4u: rival_fusion_byte_step_in(g); break;
    default: break;
    }
}

ROUTINE(rival_fusion_byte_beam_in) {
    beam_in_as_two_images(g);
    if (g->z) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj8(g, 0x39u, 0x18u);
        set_obj8(g, 0x3Au, 0x18u);
        set_ram8(g, 0x1CD90u, 1u);
    }
    draw_on_screen(g);
}

ROUTINE(rival_fusion_byte_talk) {
    uint8_t index_2 = 0u;
    if (ram8(g, WRAM_MESSAGE_RUNNING) != 2u) {
        index_2 = (uint8_t)g->y;
    } else if (ram8(g, WRAM_MESSAGE_CUE) != 1u) {
        index_2 = (uint8_t)g->y;
    } else {
        uint8_t index = 0u;
        if (ram8(g, WRAM_MESSAGE_PAUSED) == obj8(g, 0x3Au)) {
            index = (uint8_t)g->y;
        } else if (obj8(g, 0x3Au) != 0u) {
            set_obj8(g, 0x3Au, ram8(g, WRAM_MESSAGE_PAUSED));
            start_anim(g, 6u);
            index = (uint8_t)g->y;
        } else {
            set_obj8(g, 0x3Au, ram8(g, WRAM_MESSAGE_PAUSED));
            start_anim(g, 5u);
            index = (uint8_t)g->y;
        }
        g->y = index;
        step_anim(g);
        index_2 = (uint8_t)g->y;
    }
    if ((ram8(g, WRAM_MESSAGE_STATE) & 0x80u) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
    g->y = index_2;
    draw_on_screen(g);
}

ROUTINE(rival_fusion_byte_step_in) {
    if ((int8_t)(ram8(g, 0x1CD90u) - 2u) < 0) {
        draw_on_screen(g);
        return;
    }
    if (obj8(g, 0x39u) != 0u) {
        add_obj8(g, 0x39u, -1);
        add_obj8(g, OBJ_X, -1);
    }
    if (ram8(g, 0x1CD90u) == 3u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
    draw_on_screen(g);
}

ROUTINE(rival_fusion_remove) {
    remove_object(g);
}

ROUTINE(rival_fusion_spawn_bit) {
    uint16_t second = g->y;
    find_enemy_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        rival_fusion_init_rival(g);
        set_near8(g, slot + OBJ_PARAM, 2u);
        set_near8(g, slot + OBJ_ATTR, 0x2Du);
        set_obj8(g, 0x34u, obj8(g, 0x34u) & 0xFEu);
    }
    g->y = (uint8_t)second;
}

ROUTINE(rival_fusion_spawn_byte) {
    uint16_t second = g->y;
    find_enemy_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        rival_fusion_init_rival(g);
        set_near8(g, slot + OBJ_PARAM, 4u);
        set_near8(g, slot + OBJ_ATTR, 0x2Fu);
        set_obj8(g, 0x34u, obj8(g, 0x34u) & 0xFDu);
    }
    g->y = (uint8_t)second;
}

ROUTINE(rival_fusion_init_rival) {
    set_obj8(g, 0x3Au, 0u);
    set_near8(g, g->x, near8(g, g->x) + 1u);
    set_near8(g, g->x + OBJ_TYPE, 0x45u);
    set_near8(g, g->x + OBJ_SPRITE_SET, 0xACu);
    set_near8(g, g->x + OBJ_TILE_BASE, 0u);
    set_near8(g, g->x + OBJ_LAYER, 4u);
}
