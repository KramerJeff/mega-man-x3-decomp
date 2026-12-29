#include "helpers.h"

ROUTINE(update_ride_armour_pad) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: ride_armour_pad_start(g); break;
    case 2u: ride_armour_pad_run(g); break;
    case 4u:
    case 6u:
    case 8u:
    case 0x0Au: ride_armour_pad_remove(g); break;
    default: break;
    }
}

ROUTINE(ride_armour_pad_start) {
    init_object(g);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, 0x3Bu, ram8(g, 0u));
    set_obj8(g, 0x3Cu, ram8(g, 1u));
    add_obj8(g, OBJ_INVULNERABLE, 1);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_CONTACT, 0u);
    set_obj8(g, 0x34u, 0u);
    set_obj8(g, 0x3Au, 0u);
    if (ram8(g, WRAM_VEHICLE_ACTIVE) != 0u) {
        set_obj8(g, 0x34u, ram8(g, WRAM_RIDE_ARMOUR_KIND));
    }
    start_anim(g, 0u);
    set_obj16(g, OBJ_X, rom16(g, RIDE_ARMOUR_PAD_START_DATA + (uint8_t)((ram8(g, WRAM_STAGE) - 1u) << 2)));
    set_obj16(g, OBJ_Y, rom16(g, RIDE_ARMOUR_PAD_START_DATA_2 + (uint8_t)((ram8(g, WRAM_STAGE) - 1u) << 2)));
    set_obj16(g, OBJ_HITBOX, (uint16_t)RIDE_ARMOUR_PAD_START_DATA_3);
    set_obj8(g, 0x35u, 0u);
    ride_armour_pad_spawn_parts(g);
}

ROUTINE(ride_armour_pad_run) {
    uint16_t second = g->y;
    g->x = obj16(g, 0x3Bu);
    load_object_stats(g);
    set_obj8(g, OBJ_CONTACT, obj8(g, OBJ_CONTACT) << 1);
    uint8_t index = 0u;
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        index = second;
    } else {
        set_obj8(g, OBJ_CONTACT, obj8(g, OBJ_CONTACT) | 0x80u);
        set_a8(g, 0x80u);
        g->y = (uint8_t)second;
        push_player_out(g);
        touch_player(g);
        index = (uint8_t)g->y;
    }
    set_obj8(g, OBJ_CONTACT, obj8(g, OBJ_CONTACT) << 1);
    set_obj8(g, OBJ_CONTACT, obj8(g, OBJ_CONTACT) | 0x80u);
    g->y = index;
    push_vehicle_out(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: ride_armour_pad_wait_for_player(g); break;
    case 2u: ride_armour_pad_centre_player(g); break;
    case 4u: ride_armour_pad_open_menu(g); break;
    case 6u: ride_armour_pad_grow_menu(g); break;
    case 8u: ride_armour_pad_choose(g); break;
    case 0x0Au: ride_armour_pad_shrink_menu(g); break;
    case 0x0Cu: ride_armour_pad_cancel(g); break;
    case 0x0Eu: ride_armour_pad_wait_until_left(g); break;
    case 0x10u: ride_armour_pad_start_beam(g); break;
    case 0x12u: ride_armour_pad_grow_beam(g); break;
    case 0x14u: ride_armour_pad_widen_beam(g); break;
    case 0x16u: ride_armour_pad_remove_old_armour(g); break;
    case 0x18u: ride_armour_pad_load_graphics(g); break;
    case 0x1Au: ride_armour_pad_wait_for_graphics(g); break;
    case 0x1Cu: ride_armour_pad_make_armour(g); break;
    case 0x1Eu: ride_armour_pad_narrow_beam(g); break;
    default: break;
    }
}

ROUTINE(ride_armour_pad_wait_for_player) {
    uint16_t second = g->y;
    uint8_t index_2 = 0u;
    if ((ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS) & 1u) != 0u && (ram8(g, WRAM_STAGE_FLAGS) & 4u) == 0u) {
        if ((obj8(g, OBJ_CONTACT) & 1u) == 0u) {
            if (ram8(g, WRAM_PLAYER_CHARACTER) != 0u || (obj8(g, OBJ_CONTACT) & 2u) == 0u || ram8(g, WRAM_VEHICLE_ACTIVE) != 0u) {
                index_2 = (uint8_t)g->y;
                g->y = index_2;
                draw_near_screen(g);
                return;
            }
        } else if ((ram8(g, WRAM_RIDE_ARMOUR_FLAGS) & 0x40u) == 0u) {
            index_2 = (uint8_t)g->y;
            g->y = index_2;
            draw_near_screen(g);
            return;
        }
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        ride_armour_pad_restart_small_objects(g);
        set_ram8(g, WRAM_MESSAGE_STATE, 0x80u);
        set_ram8(g, WRAM_WINDOW_OBJ, 0u);
        g->a = obj16(g, OBJ_X);
        force_walk_to_x(g);
        clear_shots(g);
        uint8_t index = 0u;
        if (ram8(g, WRAM_PLAYER_WEAPON) == 0x12u) {
            index = second;
        } else {
            add_ram8(g, WRAM_PLAYER_CHARGE_OFF, 1);
            reset_charge_with_sound(g);
            load_weapon_palette_long(g);
            index = (uint8_t)g->y;
        }
        set_ram8(g, WRAM_PALETTE, 0u);
        set_ram8(g, WRAM_PALETTE + 1u, 0u);
        set_ram8(g, WRAM_PALETTE + 2u, 0u);
        set_ram8(g, WRAM_PALETTE + 3u, 0u);
        set_obj8(g, 0x35u, 0x14u);
        index_2 = index;
        g->y = index_2;
        draw_near_screen(g);
        return;
    }
    index_2 = (uint8_t)g->y;
    g->y = index_2;
    draw_near_screen(g);
}

ROUTINE(ride_armour_pad_centre_player) {
    uint16_t value = 0u;
    if (((uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X)) & 0x8000u) == 0u) {
        value = obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X);
    } else {
        value = 0u - (obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X));
    }
    if ((int16_t)(value - 2u) < 0 && ram16(g, WRAM_PLAYER_X) == ram16(g, WRAM_PLAYER_LAST_X)) {
        if (ram8(g, WRAM_VEHICLE_ACTIVE) != 0u && (ram8(g, WRAM_RIDE_ARMOUR_FLAGS) & 0x40u) != 0u) {
            if ((ram8(g, WRAM_VEHICLE_HEALTH + 5u) & 4u) != 0u) {
                if (obj8(g, 0x35u) == 0u) {
                    if (ram8(g, WRAM_CAMERA_SHAKE) == 0u) {
                        set_obj16(g, 0x3Du, ram16(g, WRAM_CAMERA_TARGET_MIN_Y));
                        set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, ram16(g, WRAM_CAMERA_Y));
                        add_obj8(g, OBJ_SUB_STATE, 1);
                        add_obj8(g, OBJ_SUB_STATE, 1);
                    }
                } else {
                    add_obj8(g, 0x35u, -1);
                }
            }
            draw_near_screen(g);
            return;
        }
        set_obj16(g, 0x3Du, ram16(g, WRAM_CAMERA_TARGET_MIN_Y));
        set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, ram16(g, WRAM_CAMERA_Y));
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
    }
    draw_near_screen(g);
}

ROUTINE(ride_armour_pad_open_menu) {
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    save_layer_and_window_settings(g);
    ride_armour_pad_clear_window_table(g);
    ride_armour_pad_set_menu_window(g);
    ride_armour_pad_set_window_hdma(g);
    add_ram8(g, WRAM_HDMA_CHANNELS, 1);
    uint16_t value = 0u;
    if ((rom8(g, RIDE_ARMOUR_PAD_OPEN_MENU_DATA + (uint8_t)(ram8(g, WRAM_STAGE) - 1u)) & 0x80u) == 0u) {
        value = rom8(g, RIDE_ARMOUR_PAD_OPEN_MENU_DATA + (uint8_t)(ram8(g, WRAM_STAGE) - 1u));
    } else {
        value = rom8(g, RIDE_ARMOUR_PAD_OPEN_MENU_DATA + (uint8_t)(ram8(g, WRAM_STAGE) - 1u)) | 0xFF00u;
    }
    set_ram16(g, 0u, value);
    set_ram16(g, 0u, (obj16(g, OBJ_X) + ram16(g, 0u)) - ram16(g, WRAM_CAMERA_X));
    set_obj16(g, 0x38u, (((uint8_t)(ram16(g, 0u) + 0x0020u) << 8) | high_byte((uint16_t)(ram16(g, 0u) + 0x0020u))) | ram16(g, 0u));
    set_obj8(g, 0x36u, (obj16(g, OBJ_Y) - 0x0024u) - ram16(g, WRAM_CAMERA_Y));
    set_obj8(g, 0x37u, (obj16(g, OBJ_Y) - 0x0024u) - ram16(g, WRAM_CAMERA_Y));
    set_obj8(g, 0x35u, 0x34u);
    set_obj8(g, 0x34u, 0u);
    set_ram16(g, 0x1B800u + (uint16_t)(obj8(g, 0x36u) << 1), obj16(g, 0x38u));
    set_ram16(g, 0x1B800u + (uint16_t)(obj8(g, 0x37u) << 1), obj16(g, 0x38u));
    g->y = (uint8_t)g->y;
    draw_near_screen(g);
}

ROUTINE(ride_armour_pad_grow_menu) {
    add_obj8(g, 0x35u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x35u) != 0u) {
        add_obj8(g, 0x36u, -1);
        add_obj8(g, 0x37u, 1);
        set_ram16(g, 0x1B800u + (uint16_t)(obj8(g, 0x36u) << 1), obj16(g, 0x38u));
        set_ram16(g, 0x1B800u + (uint16_t)(obj8(g, 0x37u) << 1), obj16(g, 0x38u));
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, 0x3Au, 1);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_near_screen(g);
}

ROUTINE(ride_armour_pad_choose) {
    uint16_t second = g->y;
    uint8_t index_3 = 0u;
    if ((ram8(g, WRAM_PLAYER_PAD_PRESSED + 1u) & 0x40u) != 0u) {
        set_obj8(g, OBJ_STEP, 0x10u);
        play_sound_centred(g, 0x11u);
    } else {
        if ((ram8(g, WRAM_PLAYER_PAD_PRESSED + 1u) & 0x80u) == 0u) {
            if ((ram8(g, WRAM_PLAYER_PAD_PRESSED + 1u) & 8u) == 0u) {
                if ((ram8(g, WRAM_PLAYER_PAD_PRESSED + 1u) & 4u) != 0u) {
                    uint8_t index_2 = obj8(g, 0x34u);
                    while ((int8_t)(index_2 - 3u) < 0) {
                        index_2 = index_2 + 1u;
                        if ((ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS) & rom8(g, RIDE_ARMOUR_PAD_CHOOSE_DATA + index_2)) != 0u) {
                            set_obj8(g, 0x34u, index_2);
                            set_obj8(g, 0x34u, obj8(g, 0x34u) & 3u);
                            play_sound_centred(g, 0x1Cu);
                            break;
                        }
                    }
                }
                index_3 = second;
                g->y = index_3;
                draw_near_screen(g);
                return;
            }
            uint8_t index = obj8(g, 0x34u);
            bool leaving = false;
            while (index != 0u) {
                index = index - 1u;
                if ((ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS) & rom8(g, RIDE_ARMOUR_PAD_CHOOSE_DATA + index)) != 0u) {
                    set_obj8(g, 0x34u, index);
                    leaving = true;
                    break;
                }
            }
            if (!leaving) {
                index_3 = second;
                g->y = index_3;
                draw_near_screen(g);
                return;
            }
            set_obj8(g, 0x34u, obj8(g, 0x34u) & 3u);
            play_sound_centred(g, 0x1Cu);
            index_3 = second;
            g->y = index_3;
            draw_near_screen(g);
            return;
        }
        set_obj8(g, OBJ_STEP, 0x0Cu);
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    set_obj8(g, 0x3Au, 0u);
    set_obj8(g, 0x35u, 0x34u);
    set_obj8(g, 0x38u, 0xFFu);
    set_obj8(g, 0x39u, 0u);
    set_ram16(g, 0x1B800u + (uint16_t)(obj8(g, 0x36u) << 1), obj16(g, 0x38u));
    set_ram16(g, 0x1B800u + (uint16_t)(obj8(g, 0x37u) << 1), obj16(g, 0x38u));
    index_3 = second;
    g->y = index_3;
    draw_near_screen(g);
}

ROUTINE(ride_armour_pad_shrink_menu) {
    uint16_t second = g->y;
    add_obj8(g, 0x35u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x35u) != 0u) {
        add_obj8(g, 0x36u, 1);
        add_obj8(g, 0x37u, -1);
        set_ram16(g, 0x1B800u + (uint16_t)(obj8(g, 0x36u) << 1), obj16(g, 0x38u));
        set_ram16(g, 0x1B800u + (uint16_t)(obj8(g, 0x37u) << 1), obj16(g, 0x38u));
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_SUB_STATE, obj8(g, OBJ_STEP));
        load_window_settings(g);
        ride_armour_pad_clear_window_table(g);
        index = second;
    }
    g->y = index;
    draw_near_screen(g);
}

ROUTINE(ride_armour_pad_cancel) {
    player_end_scene(g);
    if (ram8(g, WRAM_PLAYER_CHARGE_OFF) != 0u) {
        add_ram8(g, WRAM_PLAYER_CHARGE_OFF, -1);
    }
    set_ram8(g, WRAM_MESSAGE_STATE, ram8(g, WRAM_MESSAGE_STATE) & 0x7Fu);
    set_ram8(g, WRAM_HDMA_CHANNELS, 0u);
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    ride_armour_pad_restore_camera(g);
    draw_near_screen(g);
}

ROUTINE(ride_armour_pad_wait_until_left) {
    if ((obj8(g, OBJ_CONTACT) & 3u) == 0u) {
        uint16_t value = ((obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X)) + 0x0048u) + ((obj16(g, OBJ_X) >= ram16(g, WRAM_PLAYER_X)) ? 1u : 0u);
        if ((value & 0x8000u) != 0u || value >= 0x0070u) {
            set_obj8(g, OBJ_SUB_STATE, 0u);
        }
    }
    draw_near_screen(g);
}

ROUTINE(ride_armour_pad_start_beam) {
    save_layer_and_window_settings(g);
    ride_armour_pad_set_beam_window(g);
    add_ram8(g, WRAM_HDMA_CHANNELS, 1);
    set_ram16(g, 0u, ((uint8_t)((obj16(g, OBJ_X) - ram16(g, WRAM_CAMERA_X)) + 1u) << 8) | high_byte((uint16_t)((obj16(g, OBJ_X) - ram16(g, WRAM_CAMERA_X)) + 1u)));
    set_obj16(g, 0x38u, ((obj16(g, OBJ_X) - ram16(g, WRAM_CAMERA_X)) - 1u) | ram16(g, 0u));
    set_obj8(g, 0x36u, (obj16(g, OBJ_Y) - ram16(g, WRAM_CAMERA_Y)) - 8u);
    set_obj8(g, 0x37u, (obj16(g, OBJ_Y) - ram16(g, WRAM_CAMERA_Y)) - 8u);
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    play_sound_centred(g, 0x4Du);
    draw_near_screen(g);
}

ROUTINE(ride_armour_pad_grow_beam) {
    uint8_t index = 0u;
    if ((obj8(g, 0x36u) & 0xFEu) != 0u) {
        uint16_t value_3 = obj8(g, 0x36u) << 1;
        uint16_t value = value_3 - 2u;
        if ((value & 0x8000u) == 0u) {
            set_ram16(g, 0x1B800u + value, obj16(g, 0x38u));
            uint16_t value_2 = value_3 - 4u;
            if ((value_2 & 0x8000u) == 0u) {
                set_ram16(g, 0x1B800u + value_2, ram16(g, 0x1B800u + value));
            }
        }
        add_obj8(g, 0x36u, -1);
        add_obj8(g, 0x36u, -1);
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, 0x35u, 0x1Du);
        set_obj8(g, 0x36u, 0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_near_screen(g);
}

ROUTINE(ride_armour_pad_widen_beam) {
    if (obj8(g, 0x35u) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
    }
    add_obj8(g, 0x35u, -1);
    add_obj8(g, 0x38u, -1);
    add_obj8(g, 0x39u, 1);
    ride_armour_pad_fill_beam_window(g);
    ride_armour_pad_flicker_beam(g);
    draw_near_screen(g);
}

ROUTINE(ride_armour_pad_remove_old_armour) {
    set_ram8(g, WRAM_VEHICLE_ACTIVE, 0u);
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    ride_armour_pad_flicker_beam(g);
    draw_near_screen(g);
}

ROUTINE(ride_armour_pad_load_graphics) {
    set_ram8(g, WRAM_DRAW_COUNTS + 10u, (obj8(g, 0x34u) + 0x68u) << 1);
    uint16_t own_page = g->dp;
    g->dp = 0u;
    start_load_graphics_set_long(g);
    g->dp = own_page;
    set_obj8(g, 0x35u, 0x78u);
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    ride_armour_pad_flicker_beam(g);
    draw_near_screen(g);
}

ROUTINE(ride_armour_pad_make_armour) {
    add_obj8(g, 0x35u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x35u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, 0x35u, 0x3Cu);
        add_ram8(g, WRAM_VEHICLE_ACTIVE, 1);
        set_ram8(g, WRAM_VEHICLE_TYPE, 0u);
        set_ram8(g, WRAM_VEHICLE_INVULNERABLE + 4u, 0u);
        set_ram8(g, WRAM_RIDE_ARMOUR_KIND, obj8(g, 0x34u));
        set_ram16(g, WRAM_VEHICLE_X, obj16(g, OBJ_X));
        set_ram16(g, WRAM_VEHICLE_Y, obj16(g, OBJ_Y) - 0x0027u);
        set_ram16(g, WRAM_VEHICLE_STATE, 0x2A00u);
        set_ram16(g, WRAM_VEHICLE_STEP, 0u);
        index = (uint8_t)g->y;
    }
    ride_armour_pad_flicker_beam(g);
    g->y = index;
    draw_near_screen(g);
}

ROUTINE(ride_armour_pad_wait_for_graphics) {
    add_obj8(g, 0x35u, -1);
    if (obj8(g, 0x35u) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, 0x35u, 0x1Eu);
    }
    ride_armour_pad_flicker_beam(g);
    draw_near_screen(g);
}

ROUTINE(ride_armour_pad_narrow_beam) {
    if ((obj8(g, 0x35u) & 0x80u) == 0u) {
        add_obj8(g, 0x35u, -1);
        add_obj8(g, 0x38u, 1);
        add_obj8(g, 0x39u, -1);
        ride_armour_pad_fill_beam_window(g);
        ride_armour_pad_flicker_beam(g);
    } else {
        set_ram8(g, WRAM_MESSAGE_STATE, ram8(g, WRAM_MESSAGE_STATE) & 0x7Fu);
        set_ram8(g, WRAM_HDMA_CHANNELS, 0u);
        load_window_settings(g);
        set_obj8(g, OBJ_SUB_STATE, 0x0Eu);
        set_a8(g, 0x0Eu);
        player_end_scene(g);
        ride_armour_pad_restore_camera(g);
    }
    draw_near_screen(g);
}

ROUTINE(ride_armour_pad_restore_camera) {
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, obj16(g, 0x3Du));
}

ROUTINE(ride_armour_pad_spawn_parts) {
    set_ram8(g, 0u, rom8(g, RIDE_ARMOUR_PAD_OPEN_MENU_DATA + (uint8_t)(ram8(g, WRAM_STAGE) - 1u)) & 0x80u);
    uint16_t index = 4u;
    uint16_t index_2 = 0u;
    for (;;) {
        find_effect_slot(g);
        if (!g->z) {
            index_2 = index;
            break;
        }
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x11u);
        set_near8(g, g->x + OBJ_PARAM, index | ram8(g, 0u));
        set_near16(g, g->x + OBJ_SPAWN_FLAG, g->dp);
        index = index - 1u;
        if ((index & 0x8000u) != 0u) {
            index_2 = index;
            break;
        }
    }
    g->y = (uint8_t)index_2;
}

ROUTINE(ride_armour_pad_set_menu_window) {
    set_ram8(g, WRAM_WINDOW_BG12, 0x22u);
    set_ram8(g, WRAM_WINDOW_BG34, 0x22u);
    set_ram8(g, WRAM_WINDOW_OBJ, 0u);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
    set_ram8(g, WRAM_SUB_LAYERS, 0x13u);
    reg_write8(g, WH0, 0xFFu);
    reg_write8(g, WH1, 0u);
    set_ram8(g, WRAM_WINDOW_MAIN, 0x17u);
    reg_write8(g, TMW, 0x17u);
}

ROUTINE(ride_armour_pad_set_beam_window) {
    set_ram8(g, WRAM_WINDOW_BG12, 0x22u);
    set_ram8(g, WRAM_WINDOW_OBJ, 0x22u);
    set_ram8(g, WRAM_WINDOW_MAIN, 0x10u);
    reg_write8(g, TMW, 0x10u);
    set_ram8(g, WRAM_COLOUR_SELECT, 0x90u);
    set_ram8(g, WRAM_COLOUR_MATH, 0x7Fu);
    set_ram8(g, WRAM_FIXED_RED, 0x18u);
    set_ram8(g, WRAM_FIXED_GREEN, 0x18u);
    set_ram8(g, WRAM_FIXED_BLUE, 0u);
}

ROUTINE(ride_armour_pad_set_window_hdma) {
    uint8_t own_bank = g->db;
    copy_bytes(g, 0x000000u + 0x08D1u, 0x060000u + (uint16_t)RIDE_ARMOUR_PAD_SET_WINDOW_HDMA_DATA, 7u);
    g->db = 0u;
    copy_bytes(g, 0x000000u + 0x0952u, 0x060000u + (uint16_t)RIDE_ARMOUR_PAD_SET_WINDOW_HDMA_DATA_2, 0x000Au);
    g->db = 0u;
    g->db = own_bank;
    g->y = 0x005Cu;
}

ROUTINE(ride_armour_pad_clear_window_table) {
    g->db = 0x7Fu;
    uint16_t index = 0x01FEu;
    do {
        set_ram16(g, 0x1B800u + index, 0x00FFu);
        index = index - 2u;
    } while ((index & 0x8000u) == 0u);
    g->db = 6u;
    g->y = (uint8_t)g->y;
}

ROUTINE(ride_armour_pad_flicker_beam) {
    set_ram8(g, WRAM_FIXED_GREEN, ram8(g, WRAM_FIXED_GREEN) & 0xF8u);
    set_ram8(g, WRAM_FIXED_GREEN, (ram8(g, WRAM_FRAME_COUNTER) & 7u) | ram8(g, WRAM_FIXED_GREEN));
}

ROUTINE(ride_armour_pad_fill_beam_window) {
    set_ram16(g, 0x1CD90u, obj8(g, 0x36u) << 1);
    uint16_t value = obj16(g, 0x38u);
    g->db = 0x7Fu;
    uint16_t index = obj8(g, 0x37u) << 1;
    do {
        set_ram16(g, 0x1B800u + index, value);
        index = index - 2u;
    } while (((uint16_t)(index - ram16(g, 0x1CD90u)) & 0x8000u) == 0u);
    g->db = 6u;
    g->y = (uint8_t)g->y;
}

ROUTINE(ride_armour_pad_remove) {
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        ride_armour_pad_clear_window_table(g);
        return;
    }
    set_ram8(g, WRAM_MESSAGE_STATE, 0u);
    set_ram8(g, WRAM_HDMA_CHANNELS, 0u);
    remove_and_respawn(g);
}

ROUTINE(ride_armour_pad_restart_small_objects) {
    uint16_t index = 0x1D18u;
    for (;;) {
        if (near8(g, index) != 0u && near8(g, index + OBJ_TYPE) == 8u) {
            set_near8(g, index + OBJ_STATE, 0u);
        }
        if (((uint16_t)(index + 0xE1F8u) & 0x8000u) == 0u) {
            break;
        }
        index = index + 0x0010u;
    }
    g->y = (uint8_t)g->y;
}
