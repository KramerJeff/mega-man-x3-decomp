#include "helpers.h"
#include "enemy_shots/cx4.h"

ROUTINE(update_sigma_virus_chase) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: sigma_virus_chase_start(g); break;
    case 2u: sigma_virus_chase_run(g); break;
    case 4u: sigma_virus_chase_remove(g); break;
    case 6u: sigma_virus_chase_caught(g); break;
    case 8u: sigma_virus_chase_resume(g); break;
    case 0x0Au: sigma_virus_chase_stunned(g); break;
    default: break;
    }
}

ROUTINE(sigma_virus_chase_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            sigma_virus_chase_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(sigma_virus_chase_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    sigma_virus_chase_run(g);
}

ROUTINE(sigma_virus_chase_stunned) {
    run_enemy_stun(g);
}

ROUTINE(sigma_virus_chase_start) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: sigma_virus_chase_start_clear(g); break;
    case 2u: sigma_virus_chase_start_set_up(g); break;
    case 4u: sigma_virus_chase_start_load(g); break;
    case 6u: sigma_virus_chase_start_draw(g); break;
    default: break;
    }
}

ROUTINE(sigma_virus_chase_start_clear) {
    uint8_t index = 0x3Eu;
    do {
        set_ram16(g, WRAM_FADE_PALETTE + index, 0u);
        index = index - 2u;
    } while ((index & 0x80u) == 0u);
    set_ram8(g, WRAM_MESSAGE_FLAGS + 2u, 0xFFu);
    set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 0u);
    set_ram8(g, WRAM_PAUSE_OFF, 0u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(sigma_virus_chase_start_set_up) {
    set_ram16(g, WRAM_FADE_PALETTE + 4u, 0x0080u);
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x0080u);
    set_ram16(g, WRAM_FADE_PALETTE + 6u, 0x0048u);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) + 0x0048u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SIGMA_VIRUS_CHASE_START_SET_UP_DATA);
    set_ram8(g, 0x08A2u, obj8(g, OBJ_X));
    set_ram8(g, 0x08A3u, obj8(g, OBJ_Y));
    set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
    set_obj8(g, OBJ_VISIBLE, 1u);
    set_obj8(g, OBJ_HEALTH, 0x40u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_WEAKNESS, 1u);
    set_ram8(g, 0x0894u, 0u);
    set_a8(g, 0u);
    sigma_virus_chase_set_colours(g);
    set_ram8(g, 0x0895u, 1u);
    set_ram8(g, WRAM_FADE_PALETTE + 2u, rom8(g, CX4_PICTURE_LIST));
    set_ram8(g, WRAM_FADE_PALETTE + 3u, rom8(g, CX4_PICTURE_LIST));
    set_ram8(g, 0x0896u, rom8(g, SIGMA_VIRUS_CHASE_START_SET_UP_FADE_PALETTE));
    set_ram8(g, 0x0897u, rom8(g, SIGMA_VIRUS_CHASE_START_SET_UP_FADE_PALETTE));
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
    set_obj8(g, 0x3Au, 0x7Eu);
    set_obj8(g, OBJ_SUB_STATE, 4u);
}

ROUTINE(sigma_virus_chase_start_load) {
    add_obj8(g, 0x3Au, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x3Au) != 0u) {
        index = (uint8_t)g->y;
    } else {
        g->y = 0x00A4u;
        queue_uploads_long(g);
        set_obj8(g, OBJ_SUB_STATE, 6u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(sigma_virus_chase_start_draw) {
    sigma_virus_chase_draw_picture(g);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(sigma_virus_chase_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: sigma_virus_chase_appear(g); break;
    case 2u: sigma_virus_chase_hunt(g); break;
    case 4u:
    case 6u: sigma_virus_chase_do_nothing(g); break;
    default: break;
    }
    sigma_virus_chase_turn_by_timers(g);
    sigma_virus_chase_draw_picture(g);
    sigma_virus_chase_place_layer(g);
}

ROUTINE(sigma_virus_chase_appear) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: sigma_virus_chase_appear_grow(g); break;
    case 2u: sigma_virus_chase_appear_turn(g); break;
    case 4u: sigma_virus_chase_appear_wait(g); break;
    default: break;
    }
}

ROUTINE(sigma_virus_chase_appear_grow) {
    set_obj8(g, 0x3Eu, (obj8(g, 0x3Eu) + 3u) & 0x7Fu);
    uint8_t value = 0u;
    if ((uint8_t)(ram8(g, WRAM_FADE_PALETTE) + 1u) < 0x70u) {
        value = ram8(g, WRAM_FADE_PALETTE) + 1u;
    } else {
        set_obj8(g, OBJ_STEP, 2u);
        value = 0x70u;
    }
    set_ram8(g, WRAM_FADE_PALETTE, value);
}

ROUTINE(sigma_virus_chase_appear_turn) {
    add_obj8(g, 0x3Eu, 3);
    if (obj8(g, 0x3Eu) >= 0x80u) {
        set_obj8(g, 0x3Eu, 0u);
        set_obj8(g, OBJ_STEP, 4u);
        set_obj8(g, 0x3Au, 0x78u);
    }
}

ROUTINE(sigma_virus_chase_appear_wait) {
    if (obj8(g, 0x3Au) != 0u) {
        add_obj8(g, 0x3Au, -1);
    } else {
        sigma_virus_chase_spawn_lava_escape(g);
        if (!g->z) {
            player_end_scene_wait(g);
            set_obj8(g, OBJ_SUB_STATE, 2u);
            set_obj8(g, OBJ_STEP, 0u);
        }
    }
}

ROUTINE(sigma_virus_chase_hunt) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: sigma_virus_chase_hunt_wait(g); break;
    case 2u: sigma_virus_chase_hunt_follow_player(g); break;
    case 4u: sigma_virus_chase_hunt_rise(g); break;
    case 6u: sigma_virus_chase_hunt_shrink_away(g); break;
    default: break;
    }
    set_obj16(g, OBJ_X, ram16(g, WRAM_FADE_PALETTE + 4u) + ram16(g, WRAM_CAMERA_X));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_FADE_PALETTE + 6u) + ram16(g, WRAM_CAMERA_Y));
    if (ram16(g, WRAM_CAMERA_Y) == 0x0600u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, 0x3Cu, 0u);
        return;
    }
    if ((int16_t)(ram16(g, WRAM_CAMERA_Y) - 0x0680u) >= 0) {
        return;
    }
    set_obj8(g, OBJ_STEP, 6u);
}

ROUTINE(sigma_virus_chase_hunt_wait) {
    if ((int8_t)(ram8(g, WRAM_CAMERA_Y + 1u) - 8u) < 0) {
        set_obj8(g, OBJ_STEP, 2u);
    }
}

ROUTINE(sigma_virus_chase_hunt_follow_player) {
    uint16_t second = g->y;
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (ram8(g, WRAM_PLAYER_HURT_OFF) != 0u) {
        index = (uint8_t)g->y;
    } else {
        g->x = 0x09D8u;
        check_overlap(g);
        if (!g->c) {
            if (ram8(g, WRAM_FADE_PALETTE + 4u) >= ram8(g, WRAM_PLAYER_X)) {
                add_ram8(g, WRAM_FADE_PALETTE + 4u, -1);
            } else {
                add_ram8(g, WRAM_FADE_PALETTE + 4u, 1);
            }
            if ((ram8(g, WRAM_FADE_PALETTE + 6u) & 0x80u) != 0u) {
                set_obj8(g, OBJ_STEP, 2u);
            } else if ((uint8_t)(ram8(g, WRAM_PLAYER_Y) + 8u) < ram8(g, WRAM_FADE_PALETTE + 6u)) {
                add_ram8(g, WRAM_FADE_PALETTE + 6u, -1);
            } else {
                add_ram8(g, WRAM_FADE_PALETTE + 6u, 1);
            }
            index_2 = second;
            if (ram8(g, WRAM_FADE_PALETTE) != 0u) {
                if ((ram8(g, WRAM_FADE_PALETTE) & 0x80u) != 0u) {
                    set_ram8(g, WRAM_FADE_PALETTE, 0u);
                    set_obj8(g, OBJ_STEP, 6u);
                    g->y = index_2;
                    return;
                }
                if ((ram8(g, WRAM_FRAME_COUNTER) & 0x0Fu) == 0u) {
                    add_ram8(g, WRAM_FADE_PALETTE, -1);
                }
            }
            g->y = index_2;
            return;
        }
        player_enter_door(g);
        play_sound_centred(g, 0x0Du);
        set_obj8(g, OBJ_STEP, 4u);
        index = second;
    }
    index_2 = index;
    if (ram8(g, WRAM_FADE_PALETTE) != 0u) {
        if ((ram8(g, WRAM_FADE_PALETTE) & 0x80u) != 0u) {
            set_ram8(g, WRAM_FADE_PALETTE, 0u);
            set_obj8(g, OBJ_STEP, 6u);
            g->y = index_2;
            return;
        }
        if ((ram8(g, WRAM_FRAME_COUNTER) & 0x0Fu) == 0u) {
            add_ram8(g, WRAM_FADE_PALETTE, -1);
        }
    }
    g->y = index_2;
}

ROUTINE(sigma_virus_chase_hunt_rise) {
    add_ram8(g, WRAM_FADE_PALETTE + 6u, -1);
    add_ram8(g, WRAM_FADE_PALETTE + 6u, -1);
    if (ram8(g, WRAM_FADE_PALETTE + 6u) < 0x20u) {
        set_obj8(g, OBJ_STEP, 2u);
    }
    if (ram8(g, WRAM_FADE_PALETTE) != 0u) {
        if ((ram8(g, WRAM_FADE_PALETTE) & 0x80u) != 0u) {
            set_ram8(g, WRAM_FADE_PALETTE, 0u);
            set_obj8(g, OBJ_STEP, 6u);
            return;
        }
        if ((ram8(g, WRAM_FRAME_COUNTER) & 0x0Fu) == 0u) {
            add_ram8(g, WRAM_FADE_PALETTE, -1);
        }
    }
}

ROUTINE(sigma_virus_chase_hunt_shrink_away) {
    if (ram8(g, WRAM_FADE_PALETTE + 4u) != 0x10u) {
        if (ram8(g, WRAM_FADE_PALETTE + 4u) < 0x10u) {
            add_ram8(g, WRAM_FADE_PALETTE + 4u, 1);
        } else {
            add_ram8(g, WRAM_FADE_PALETTE + 4u, -1);
        }
    }
    if (ram8(g, WRAM_FADE_PALETTE + 6u) != 0x20u) {
        if (ram8(g, WRAM_FADE_PALETTE + 6u) >= 0x20u) {
            add_ram8(g, WRAM_FADE_PALETTE + 6u, -1);
            return;
        }
        add_ram8(g, WRAM_FADE_PALETTE + 6u, 1);
    }
    if ((ram8(g, WRAM_FRAME_COUNTER) & 3u) == 0u && ram8(g, WRAM_FADE_PALETTE) != 0u) {
        add_ram8(g, WRAM_FADE_PALETTE, -1);
    }
}

ROUTINE(sigma_virus_chase_unused_return) {
    (void)g;
}

ROUTINE(sigma_virus_chase_do_nothing) {
    (void)g;
}

ROUTINE(sigma_virus_chase_remove) {
    set_ram8(g, WRAM_MESSAGE_FLAGS + 2u, 0u);
    remove_object(g);
}

ROUTINE(sigma_virus_chase_turn_by_timers) {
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

ROUTINE(sigma_virus_chase_draw_picture) {
    set_ram8(g, WRAM_PICTURE_DRAWING, 0u);
    set_ram8(g, WRAM_PICTURE_DRAWING + 1u, obj8(g, 0x3Du));
    set_ram8(g, WRAM_PICTURE_DRAWING + 2u, obj8(g, 0x3Eu));
    set_ram8(g, WRAM_PICTURE_DRAWING + 3u, obj8(g, 0x3Fu));
    set_ram8(g, WRAM_PICTURE_DRAWING + 4u, ram8(g, WRAM_FADE_PALETTE));
    set_ram8(g, WRAM_PICTURE_DRAWING + 5u, 0u);
    set_ram8(g, WRAM_PICTURE_DRAWING + 6u, 0x10u);
    set_ram8(g, WRAM_PICTURE_DRAWING + 7u, ram8(g, WRAM_FADE_PALETTE + 3u));
    set_ram8(g, WRAM_PICTURE_DRAWING + 8u, 4u);
    set_ram8(g, WRAM_PICTURE_DRAWING + 9u, 0u);
    set_ram8(g, WRAM_PICTURE_DRAWING + 10u, obj8(g, 0x3Eu));
    set_ram8(g, WRAM_PICTURE_DRAWING + 11u, obj8(g, 0x3Fu));
    set_ram8(g, WRAM_PICTURE_DRAWING + 12u, ram8(g, WRAM_FADE_PALETTE));
    set_ram8(g, WRAM_PICTURE_DRAWING + 13u, 0u);
    set_ram8(g, WRAM_PICTURE_DRAWING + 14u, 0x10u);
    set_ram8(g, WRAM_PICTURE_DRAWING + 15u, ram8(g, 0x0897u));
    set_ram8(g, WRAM_BIG_UPLOAD_VRAM, 0u);
    set_ram8(g, WRAM_BIG_UPLOAD_VRAM + 1u, 0u);
    add_ram8(g, WRAM_PICTURE_QUEUE_SIZE, 16);
}

ROUTINE(sigma_virus_chase_place_layer) {
    if (obj8(g, 0x3Cu) == 0u) {
        set_ram8(g, WRAM_MAIN_LAYERS, 0x13u);
        return;
    }
    show_layer_3_at_object(g);
}

ROUTINE(sigma_virus_chase_set_colours) {
    g->x = (uint16_t)(uint8_t)((uint8_t)g->a << 3);
    g->y &= 0xFFu;
    set_ram16(g, WRAM_PALETTE + 2u, rom16(g, SIGMA_VIRUS_CHASE_SET_COLOURS_PALETTE + g->x));
    set_ram16(g, WRAM_PALETTE + 4u, rom16(g, SIGMA_VIRUS_CHASE_SET_COLOURS_PALETTE + g->x));
    g->a = rom16(g, SIGMA_VIRUS_CHASE_SET_COLOURS_PALETTE + g->x);
    set_ram16(g, WRAM_PALETTE + 6u, g->a);
    add_ram8(g, WRAM_PALETTE_DIRTY, 1);
}

ROUTINE(sigma_virus_chase_spawn_lava_escape) {
    uint16_t second = g->y;
    find_small_object_slot(g);
    if (!g->z) {
        g->y = (uint8_t)second;
        g->z = true;
        return;
    }
    set_near8(g, g->x, near8(g, g->x) + 1u);
    set_near8(g, g->x + OBJ_TYPE, 0x20u);
    set_near8(g, g->x + OBJ_PARAM, 0u);
    set_near16(g, g->x + OBJ_X, 0x0780u);
    set_near16(g, g->x + OBJ_Y, 0x0A40u);
    g->y = (uint8_t)second;
    g->z = false;
}
