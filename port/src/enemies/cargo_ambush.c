#include "helpers.h"

ROUTINE(update_cargo_ambush) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: cargo_ambush_start(g); break;
    case 2u: cargo_ambush_run(g); break;
    case 4u: cargo_ambush_end(g); break;
    default: break;
    }
}

ROUTINE(cargo_ambush_start) {
    if ((ram8(g, WRAM_WEAPON_ENERGY + 10u) & 0x40u) != 0u) {
        remove_object(g);
        return;
    }
    init_object(g);
    set_obj8(g, OBJ_LAYER, 0x0Cu);
    add_obj8(g, OBJ_INVULNERABLE, 1);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_ram8(g, WRAM_SCENE_VARS + 1u, 0u);
    set_obj16(g, 0x34u, ram16(g, WRAM_CAMERA_Y) + 0x0060u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)CARGO_AMBUSH_START_DATA);
    set_obj16(g, 0x38u, 0x0960u);
    set_obj16(g, OBJ_Y_SPEED, 0xFF80u);
    cargo_ambush_spawn_platform_part(g);
    set_obj8(g, 0x37u, 0x80u);
    start_anim(g, 0u);
}

ROUTINE(cargo_ambush_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: cargo_ambush_wait_for_camera(g); break;
    case 2u: cargo_ambush_wait_for_scroll(g); break;
    case 4u: cargo_ambush_load_graphics(g); break;
    case 6u: cargo_ambush_bring_player_forward(g); break;
    case 8u: cargo_ambush_open_window(g); break;
    case 0x0Au: cargo_ambush_lower_platform(g); break;
    case 0x0Cu: cargo_ambush_send_enemies(g); break;
    case 0x0Eu: cargo_ambush_wait_for_player(g); break;
    case 0x10u: cargo_ambush_raise_platform(g); break;
    case 0x12u: cargo_ambush_close_window(g); break;
    case 0x14u: cargo_ambush_wait_for_graphics(g); break;
    case 0x16u: cargo_ambush_unlock_camera(g); break;
    default: break;
    }
}

ROUTINE(cargo_ambush_wait_for_camera) {
    if (ram16(g, WRAM_CAMERA_X) >= 0x1380u) {
        set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, 0x1400u);
        set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, 0x1400u);
        set_obj16(g, 0x3Eu, ram16(g, WRAM_CAMERA_TARGET_MIN_Y));
        set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, 0x0500u);
        g->a = 0x1430u;
        force_walk_to_x(g);
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
    }
}

ROUTINE(cargo_ambush_wait_for_scroll) {
    if (ram16(g, WRAM_CAMERA_X) < 0x1400u) {
        cargo_ambush_update_window(g);
        draw_on_screen(g);
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    cargo_ambush_set_up_window(g);
    set_obj8(g, 0x36u, 0x78u);
}

ROUTINE(cargo_ambush_load_graphics) {
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) == 0u) {
        uint16_t own_page = g->dp;
        g->dp = 0u;
        set_ram8(g, WRAM_DRAW_COUNTS + 10u, 0x6Cu);
        set_ram8(g, WRAM_MESSAGE_FLAGS + 3u, 0x6Cu);
        start_load_graphics_set_long(g);
        g->dp = own_page;
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
    }
}

ROUTINE(cargo_ambush_bring_player_forward) {
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, 0x3Cu, ram8(g, WRAM_PLAYER_LOOK));
        set_ram8(g, WRAM_PLAYER_LOOK, ram8(g, WRAM_PLAYER_LOOK) | 0x30u);
        if (ram8(g, WRAM_VEHICLE_ACTIVE) != 0u) {
            set_obj8(g, 0x3Du, ram8(g, WRAM_VEHICLE_INVULNERABLE + 3u) & 0x30u);
            set_ram8(g, WRAM_VEHICLE_INVULNERABLE + 3u, ram8(g, WRAM_VEHICLE_INVULNERABLE + 3u) | 0x30u);
        }
    }
}

ROUTINE(cargo_ambush_open_window) {
    add_obj16(g, 0x34u, -1);
    if (obj8(g, 0x34u) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, OBJ_LAYER, 8u);
        set_near8(g, obj16(g, 0x3Au) + OBJ_LAYER, 6u);
        set_obj16(g, OBJ_X, 0x14C0u);
        set_obj16(g, OBJ_Y, 0x0548u);
    }
    cargo_ambush_update_window(g);
    draw_on_screen(g);
}

ROUTINE(cargo_ambush_lower_platform) {
    if ((int16_t)(obj16(g, OBJ_Y) - 0x058Eu) >= 0) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_a8(g, obj8(g, OBJ_Y));
        player_end_scene(g);
    } else {
        uint16_t own_page = g->dp;
        g->dp = obj16(g, 0x3Au);
        move_object_y(g);
        g->dp = own_page;
        move_object_y(g);
    }
    cargo_ambush_update_window(g);
    draw_on_screen(g);
}

ROUTINE(cargo_ambush_send_enemies) {
    if (obj16(g, 0x38u) == 0u) {
        cargo_ambush_check_meta_capsule_shots(g);
        if (!g->c && ram8(g, WRAM_SCENE_VARS + 1u) == 0u) {
            add_obj8(g, OBJ_SUB_STATE, 1);
            add_obj8(g, OBJ_SUB_STATE, 1);
            g->a = 0x1430u;
            force_walk_to_x(g);
        }
    } else {
        add_obj16(g, 0x38u, -1);
        if (obj8(g, 0x36u) == 0u) {
            if ((ram8(g, WRAM_SCENE_VARS + 1u) & 7u) != 7u) {
                if ((ram8(g, WRAM_SCENE_VARS + 1u) & 7u) != 3u) {
                    if ((ram8(g, WRAM_SCENE_VARS + 1u) & 4u) != 0u) {
                        set_obj8(g, 0x36u, 0xC4u);
                    } else {
                        cargo_ambush_spawn_flyer(g);
                    }
                } else {
                    cargo_ambush_spawn_meta_capsule(g);
                }
                add_obj8(g, 0x36u, 1);
                cargo_ambush_update_window(g);
                draw_on_screen(g);
                return;
            }
            set_obj8(g, 0x36u, 0xC4u);
        }
        add_obj8(g, 0x36u, 1);
    }
    cargo_ambush_update_window(g);
    draw_on_screen(g);
}

ROUTINE(cargo_ambush_wait_for_player) {
    if (ram8(g, WRAM_VEHICLE_ACTIVE) == 0u || (ram8(g, WRAM_RIDE_ARMOUR_FLAGS) & 0x40u) == 0u) {
        if (ram8(g, WRAM_PLAYER_SUB_STATE) != 0x66u) {
            g->a = 0x1430u;
            force_walk_to_x(g);
        } else if (ram8(g, WRAM_PLAYER_STEP) == 8u) {
            set_obj16(g, OBJ_Y_SPEED, 0u - obj16(g, OBJ_Y_SPEED));
            set_near16(g, obj16(g, 0x3Au) + OBJ_Y_SPEED, 0u - near16(g, obj16(g, 0x3Au) + OBJ_Y_SPEED));
            set_obj8(g, 0x37u, 0u);
            set_obj8(g, OBJ_CONTACT, 0u);
            set_ram8(g, WRAM_PLAYER_LOOK, obj8(g, 0x3Cu));
            if (ram8(g, WRAM_VEHICLE_ACTIVE) != 0u) {
                set_ram8(g, WRAM_VEHICLE_INVULNERABLE + 3u, ram8(g, WRAM_VEHICLE_INVULNERABLE + 3u) & 0xCFu);
                set_ram8(g, WRAM_VEHICLE_INVULNERABLE + 3u, ram8(g, WRAM_VEHICLE_INVULNERABLE + 3u) | obj8(g, 0x3Du));
            }
            add_obj8(g, OBJ_SUB_STATE, 1);
            add_obj8(g, OBJ_SUB_STATE, 1);
        }
        cargo_ambush_update_window(g);
        draw_on_screen(g);
        return;
    }
    if (ram8(g, WRAM_VEHICLE_SUB_STATE) != 0x28u) {
        cargo_ambush_update_window(g);
        draw_on_screen(g);
        return;
    }
    set_obj16(g, OBJ_Y_SPEED, 0u - obj16(g, OBJ_Y_SPEED));
    set_near16(g, obj16(g, 0x3Au) + OBJ_Y_SPEED, 0u - near16(g, obj16(g, 0x3Au) + OBJ_Y_SPEED));
    set_obj8(g, 0x37u, 0u);
    set_obj8(g, OBJ_CONTACT, 0u);
    set_ram8(g, WRAM_PLAYER_LOOK, obj8(g, 0x3Cu));
    if (ram8(g, WRAM_VEHICLE_ACTIVE) != 0u) {
        set_ram8(g, WRAM_VEHICLE_INVULNERABLE + 3u, ram8(g, WRAM_VEHICLE_INVULNERABLE + 3u) & 0xCFu);
        set_ram8(g, WRAM_VEHICLE_INVULNERABLE + 3u, ram8(g, WRAM_VEHICLE_INVULNERABLE + 3u) | obj8(g, 0x3Du));
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    cargo_ambush_update_window(g);
    draw_on_screen(g);
}

ROUTINE(cargo_ambush_raise_platform) {
    if ((int16_t)(obj16(g, OBJ_Y) - 0x0530u) < 0) {
        set_obj16(g, 0x3Au, 0u);
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, OBJ_LAYER, 0x0Cu);
    } else {
        uint16_t own_page = g->dp;
        g->dp = obj16(g, 0x3Au);
        move_object_y(g);
        g->dp = own_page;
        move_object_y(g);
    }
    cargo_ambush_update_window(g);
    draw_on_screen(g);
}

ROUTINE(cargo_ambush_close_window) {
    add_obj16(g, 0x34u, 1);
    if (obj8(g, 0x34u) != 0x60u) {
        cargo_ambush_update_window(g);
        draw_on_screen(g);
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    uint16_t own_page = g->dp;
    g->dp = 0u;
    set_ram8(g, WRAM_DRAW_COUNTS + 10u, 0x60u);
    start_load_graphics_set_long(g);
    g->dp = own_page;
    set_ram8(g, 0x0973u, ram8(g, WRAM_CAMERA_Y));
    set_ram8(g, 0x0974u, ram8(g, WRAM_CAMERA_Y + 1u));
    cargo_ambush_wait_for_graphics(g);
}

ROUTINE(cargo_ambush_wait_for_graphics) {
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, 0x36u, 0x3Cu);
    }
}

ROUTINE(cargo_ambush_unlock_camera) {
    if (obj8(g, 0x36u) != 0u) {
        add_obj8(g, 0x36u, -1);
        return;
    }
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_ram8(g, WRAM_HDMA_CHANNELS, 0u);
        set_ram8(g, WRAM_HDMA_CHANNELS + 7u, 0u);
        set_ram8(g, WRAM_WINDOW_BG12, 0u);
        set_ram8(g, WRAM_WINDOW_MAIN, 0u);
        reg_write8(g, TMW, 0u);
        set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, 0x0C00u);
        set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, 0x1600u);
        set_obj8(g, 0x36u, 0x78u);
    }
}

ROUTINE(cargo_ambush_end) {
    add_obj8(g, 0x36u, -1);
    if (obj8(g, 0x36u) != 0u) {
        return;
    }
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, obj16(g, 0x3Eu));
    set_a8(g, obj8(g, 0x3Eu));
    player_end_scene(g);
    reg_write8(g, BG1SC, 0x51u);
    reg_write8(g, BG2SC, 0x59u);
    set_ram8(g, WRAM_MESSAGE_FLAGS + 3u, 0u);
    remove_object(g);
}

ROUTINE(cargo_ambush_set_up_window) {
    reg_write8(g, TMW, 1u);
    set_ram8(g, WRAM_WINDOW_MAIN, 1u);
    set_ram8(g, WRAM_WINDOW_BG12, 2u);
    uint8_t own_bank = g->db;
    copy_bytes(g, 0x000000u + 0x08D1u, 0x060000u + (uint16_t)START_SCENE_WINDOW_DATA, 7u);
    g->db = 0u;
    copy_bytes(g, 0x000000u + 0x08D8u, 0x070000u + (uint16_t)CARGO_AMBUSH_SET_UP_WINDOW_DATA, 7u);
    g->db = 0u;
    copy_bytes(g, 0x000000u + 0x0972u, 0x070000u + (uint16_t)CARGO_AMBUSH_SET_UP_WINDOW_DATA_2, 7u);
    g->db = 0u;
    g->db = own_bank;
    cargo_ambush_update_window(g);
}

ROUTINE(cargo_ambush_update_window) {
    set_ram16(g, 0x0973u, obj16(g, 0x34u));
    set_ram16(g, 0x0976u, ram16(g, WRAM_CAMERA_Y));
    set_ram16(g, 2u, 0u);
    set_ram16(g, 4u, 0x00FFu);
    set_ram16(g, 6u, obj8(g, 0x34u));
    set_ram16(g, 6u, 0x0060u - ram16(g, 6u));
    set_ram16(g, 8u, 0x006Eu);
    uint16_t own_page = g->dp;
    g->dp = 2u;
    build_window_box_long(g);
    g->dp = own_page;
}

ROUTINE(cargo_ambush_draw_if_near_unused) {
    if ((uint16_t)((obj16(g, OBJ_X) - ram16(g, WRAM_CAMERA_X)) + 0x003Fu) < 0x0180u && (uint16_t)((obj16(g, OBJ_Y) - ram16(g, WRAM_CAMERA_Y)) - 0x0060u) < 0x01A0u) {
        add_to_draw_list(g);
        return;
    }
    set_obj8(g, OBJ_VISIBLE, 0u);
}

ROUTINE(cargo_ambush_spawn_flyer) {
    find_enemy_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x0Au);
        set_near8(g, g->x + OBJ_PARAM, 0u);
    }
}

ROUTINE(cargo_ambush_spawn_platform_part) {
    find_effect_slot(g);
    uint16_t value = 0u;
    if (!g->z) {
        value = g->a;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x10u);
        set_near8(g, g->x + OBJ_SUB_STATE, 0x1Eu);
        set_near8(g, g->x + OBJ_STEP, 0x1Eu);
        set_near8(g, g->x + OBJ_PARAM, 0x20u);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near16(g, g->x + OBJ_X, 0x14C0u);
        set_near16(g, g->x + OBJ_Y, 0x0560u);
        set_near16(g, g->x + OBJ_SPAWN_FLAG, g->dp + 0x003Au);
        set_near16(g, g->x + OBJ_Y_SPEED, 0xFFB0u);
        set_obj16(g, 0x3Au, g->x);
        value = 0xFFB0u;
    }
    g->a = value;
}

ROUTINE(cargo_ambush_spawn_meta_capsule) {
    find_enemy_slot(g);
    if (g->z) {
        set_ram8(g, WRAM_SCENE_VARS + 1u, ram8(g, WRAM_SCENE_VARS + 1u) | 4u);
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x16u);
        set_near8(g, g->x + OBJ_PARAM, 3u);
        set_near16(g, g->x + OBJ_X, 0x1484u);
        set_near16(g, g->x + OBJ_Y, 0x0562u);
    }
}

ROUTINE(cargo_ambush_check_meta_capsule_shots) {
    uint16_t index = 0x1318u;
    while (!(near8(g, index + OBJ_TYPE) == 0x0Au && near8(g, index) != 0u)) {
        if ((uint16_t)(index + 0x0040u) >= 0x1518u) {
            g->c = false;
            return;
        }
        index = index + 0x0040u;
    }
    g->c = true;
}
