#include "helpers.h"

ROUTINE(update_rex) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: rex_start(g); break;
    case 2u: rex_run(g); break;
    case 4u: rex_defeat(g); break;
    case 6u: rex_caught(g); break;
    case 8u: rex_resume(g); break;
    case 0x0Au: rex_stunned(g); break;
    default: break;
    }
}

ROUTINE(rex_start) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: rex_start_place(g); break;
    case 2u: rex_start_drive_in(g); break;
    case 4u: rex_start_fight(g); break;
    default: break;
    }
}

ROUTINE(rex_start_place) {
    set_ram16(g, 0x1CD98u, ram16(g, WRAM_CAMERA_TARGET_MIN_X));
    set_ram16(g, 0x1CD9Au, ram16(g, WRAM_CAMERA_TARGET_MAX_X));
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x0120u);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) + 0x00A0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)REX_START_PLACE_DATA);
    init_object(g);
    set_ram8(g, WRAM_SCENE_VARS + 4u, obj8(g, OBJ_WEAKNESS));
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_STATE, 0u);
    set_obj8(g, 0x37u, 0u);
    set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) | 1u);
    set_obj8(g, OBJ_X_SPEED, 0x80u);
    set_obj8(g, OBJ_X_SPEED + 1u, 0xFFu);
    set_obj8(g, OBJ_ATTR, 0x29u);
    set_obj8(g, 0x38u, 0x29u);
    object_face_player(g);
    player_enter_door(g);
    rex_spawn_other_part(g);
    rex_spawn_spiked_ceiling(g);
    set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) | 1u);
    set_obj8(g, 0x36u, 0x10u);
    start_anim(g, 0u);
}

ROUTINE(rex_start_drive_in) {
    uint16_t second = g->y;
    move_object_x(g);
    rex_play_drive_sounds(g);
    uint8_t index = 0u;
    if ((uint16_t)(ram16(g, WRAM_CAMERA_X) + 0x0080u) < obj16(g, OBJ_X)) {
        index = second;
    } else {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj8(g, 0x3Bu, 0u);
        g->a = (high_byte((uint16_t)(ram16(g, WRAM_CAMERA_X) + 0x0080u)) << 8) | 0x16u;
        set_anim(g);
        index = (uint8_t)g->y;
    }
    draw_on_screen(g);
    g->y = index;
    step_anim(g);
}

ROUTINE(rex_start_fight) {
    if ((ram8(g, WRAM_PROGRESS_FLAGS) & 0x40u) != 0u) {
        player_end_scene_wait(g);
    } else {
        set_a8(g, 0x0Cu);
        start_zero_scene(g);
        set_ram16(g, WRAM_RIDE_ARMOUR_FLAGS + 1u, g->dp);
    }
    set_obj8(g, OBJ_STATE, 2u);
    set_ram8(g, WRAM_SCENE_VARS + 1u, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(rex_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            rex_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
    if (obj8(g, OBJ_STATE) != 4u) {
        rex_run(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Bu, 0u);
    player_enter_door(g);
    set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
    draw_on_screen(g);
    if (ram8(g, WRAM_SCENE_VARS + 5u) < 4u) {
        return;
    }
    step_anim(g);
}

ROUTINE(rex_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    rex_run(g);
}

ROUTINE(rex_stunned) {
    run_enemy_stun_undrawn(g);
    if (obj8(g, OBJ_STATE) != 4u) {
        rex_run(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Bu, 0u);
    player_enter_door(g);
    set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
    draw_on_screen(g);
    if (ram8(g, WRAM_SCENE_VARS + 5u) < 4u) {
        return;
    }
    step_anim(g);
}

ROUTINE(rex_run) {
    end_if_player_dead(g);
    blink_boss_after_hit(g);
    set_ram8(g, WRAM_CAMERA_TARGET_MAX_X, 0x60u);
    set_ram8(g, WRAM_CAMERA_TARGET_MAX_X + 1u, 0x0Au);
    set_obj8(g, OBJ_CONTACT, 0x80u);
    set_a8(g, 0x80u);
    push_player_out(g);
    uint8_t index = 0u;
    if (ram8(g, WRAM_SCENE_VARS + 5u) < 4u) {
        index = (uint8_t)g->y;
    } else {
        switch (obj8(g, OBJ_SUB_STATE)) {
        case 0u: rex_drive(g); break;
        case 2u: rex_attack(g); break;
        default: break;
        }
        index = (uint8_t)g->y;
    }
    g->y = index;
    take_shot_hits(g);
    uint16_t second = g->y;
    uint8_t index_2 = 0u;
    if (!g->n) {
        if (!g->z) {
            play_sound_here(g, 0x21u);
            set_obj8(g, 0x37u, 0x3Cu);
            set_obj8(g, OBJ_WEAKNESS, 1u);
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
            index_2 = second;
        } else if (ram8(g, WRAM_SCENE_VARS + 5u) != 2u && obj8(g, OBJ_HEALTH) != 0u) {
            hurt_player_on_touch(g);
            index_2 = (uint8_t)g->y;
        } else {
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            set_obj8(g, OBJ_STEP, 0u);
            set_obj8(g, 0x3Bu, 0u);
            player_enter_door(g);
            index_2 = second;
        }
        set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
        set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
        set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
        draw_on_screen(g);
        if (ram8(g, WRAM_SCENE_VARS + 5u) < 4u) {
            g->y = index_2;
            return;
        }
        g->y = index_2;
        step_anim(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Bu, 0u);
    player_enter_door(g);
    index_2 = second;
    set_ram8(g, WRAM_SCENE_VARS + 1u, obj8(g, OBJ_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 2u, obj8(g, OBJ_SUB_STATE));
    set_ram8(g, WRAM_SCENE_VARS + 3u, obj8(g, OBJ_STEP));
    draw_on_screen(g);
    if (ram8(g, WRAM_SCENE_VARS + 5u) < 4u) {
        g->y = index_2;
        return;
    }
    g->y = index_2;
    step_anim(g);
}

ROUTINE(rex_drive) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: rex_drive_begin(g); break;
    case 2u: rex_drive_move(g); break;
    default: break;
    }
}

ROUTINE(rex_drive_begin) {
    set_obj8(g, OBJ_STEP, 2u);
    set_obj8(g, 0x36u, 0x10u);
    if (obj8(g, 0x3Bu) == 0u) {
        set_obj8(g, OBJ_X_SPEED + 1u, 0u);
        start_anim(g, 0x17u);
        return;
    }
    set_obj8(g, OBJ_X_SPEED + 1u, 0xFFu);
    start_anim(g, 0u);
}

ROUTINE(rex_drive_move) {
    uint16_t second = g->y;
    move_object_x(g);
    rex_play_drive_sounds(g);
    uint8_t index = 0u;
    uint16_t value = 0u;
    if (obj8(g, 0x3Bu) == 0u) {
        if (obj16(g, OBJ_X) < 0x0B20u) {
            index = second;
            g->y = index;
            return;
        }
        value = obj16(g, OBJ_X);
    } else {
        if (obj16(g, OBJ_X) >= 0x0A80u) {
            index = second;
            g->y = index;
            return;
        }
        value = obj16(g, OBJ_X);
    }
    set_obj8(g, 0x3Bu, obj8(g, 0x3Bu) ^ 1u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Cu, 0u);
    g->a = (high_byte(value) << 8) | 3u;
    set_anim(g);
    index = (uint8_t)g->y;
    g->y = index;
}

ROUTINE(rex_attack) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: rex_attack_first_missile(g); break;
    case 2u: rex_attack_open_mouth(g); break;
    case 4u: rex_attack_mouth_fire(g); break;
    case 6u: rex_attack_close_mouth(g); break;
    case 8u: rex_attack_last_missile(g); break;
    case 0x0Au: rex_attack_four_missiles(g); break;
    default: break;
    }
}

ROUTINE(rex_attack_first_missile) {
    uint16_t second = g->y;
    uint8_t index = 0u;
    if (obj8(g, 0x3Cu) == 0u) {
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) == 0u) {
            index = (uint8_t)g->y;
            g->y = index;
            return;
        }
        play_sound_centred(g, 0x51u);
        rex_spawn_missile(g);
        add_obj8(g, 0x3Cu, 1);
    }
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = second;
    } else {
        uint16_t player_x = ram16(g, WRAM_PLAYER_X);
        if (player_x >= obj16(g, OBJ_X)) {
            set_obj8(g, 0x39u, 4u);
            set_obj8(g, OBJ_STEP, 0x0Au);
            set_obj8(g, 0x3Cu, 0u);
            return;
        }
        set_obj8(g, OBJ_STEP, 2u);
        set_obj8(g, 0x39u, 0x78u);
        set_obj8(g, 0x3Cu, 0u);
        g->a = (high_byte(player_x) << 8) | 1u;
        set_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(rex_attack_open_mouth) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 4u);
        set_obj8(g, 0x3Cu, 0u);
        start_anim(g, 2u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(rex_attack_mouth_fire) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        set_obj8(g, 0x3Cu, 0u);
        set_obj8(g, OBJ_STEP, 6u);
        start_anim(g, 0x18u);
        return;
    }
    if (obj8(g, 0x3Cu) != 0u) {
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
            set_obj8(g, 0x3Cu, 0u);
        }
    } else if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) != 0u) {
        add_obj8(g, 0x3Cu, 1);
        play_sound_centred(g, 0x70u);
        rex_spawn_mouth_smoke(g);
        uint16_t second = g->y;
        find_enemy_shot_slot(g);
        uint16_t slot = g->x;
        if (g->z) {
            rex_set_up_shot(g);
            set_near8(g, slot + OBJ_PARAM, obj8(g, OBJ_PARAM));
            set_obj8(g, OBJ_PARAM, near8(g, slot + OBJ_PARAM) & 0x3Fu);
            set_near8(g, slot + 0x3Au, 0u);
        }
        g->y = (uint8_t)second;
    }
}

ROUTINE(rex_attack_close_mouth) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 8u);
        set_obj8(g, 0x3Cu, 0u);
        start_anim(g, 3u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(rex_attack_last_missile) {
    if (obj8(g, 0x3Cu) == 0u) {
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) == 0u) {
            return;
        }
        play_sound_centred(g, 0x51u);
        rex_spawn_missile(g);
        add_obj8(g, 0x3Cu, 1);
    }
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        set_obj8(g, 0x3Cu, 0u);
    }
}

ROUTINE(rex_attack_four_missiles) {
    if (obj8(g, 0x3Cu) == 0u) {
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) == 0u) {
            return;
        }
        play_sound_centred(g, 0x51u);
        rex_spawn_missile(g);
        add_obj8(g, 0x3Cu, 1);
    }
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, 0x3Cu, 0u);
        add_obj8(g, 0x39u, -1);
        if (obj8(g, 0x39u) == 0u) {
            set_obj8(g, OBJ_SUB_STATE, 0u);
            set_obj8(g, OBJ_STEP, 0u);
        }
    }
}

ROUTINE(rex_defeat) {
    switch (obj8(g, 0x3Bu)) {
    case 0u: rex_defeat_begin(g); break;
    case 2u: rex_defeat_explode(g); break;
    case 4u: rex_defeat_load_sprites(g); break;
    case 6u: rex_defeat_end(g); break;
    default: break;
    }
}

ROUTINE(rex_defeat_begin) {
    set_obj8(g, 0x3Bu, 2u);
    set_obj8(g, 0x39u, 0x78u);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
    draw_on_screen(g);
}

ROUTINE(rex_defeat_explode) {
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        set_obj8(g, 0x3Bu, 4u);
        set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) & 0xFEu);
        rex_defeat_load_sprites(g);
        return;
    }
    if ((obj8(g, 0x39u) & 7u) == 0u) {
        set_ram16(g, 0u, 0xFFE1u);
        set_ram16(g, 2u, 0xFFE1u);
        set_ram16(g, 4u, 0x003Fu);
        set_ram16(g, 6u, 0x003Fu);
        set_ram8(g, 8u, 0u);
        spawn_random_explosions(g);
    }
    if ((obj8(g, 0x39u) & 1u) != 0u) {
        return;
    }
    draw_on_screen(g);
}

ROUTINE(rex_defeat_load_sprites) {
    set_ram8(g, WRAM_SCENE_VARS, ram8(g, WRAM_SCENE_VARS) & 0xFEu);
    if ((ram8(g, WRAM_PROGRESS_FLAGS) & 0x40u) == 0u) {
        set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, ram16(g, 0x1CD9Au) + 0x0100u);
        player_end_scene_wait(g);
        remove_object(g);
        return;
    }
    add_obj8(g, 0x3Bu, 1);
    add_obj8(g, 0x3Bu, 1);
    set_ram8(g, WRAM_SECTION_DATA, 0x0Eu);
    start_load_section_sprites_long(g);
}

ROUTINE(rex_defeat_end) {
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) != 0u) {
        return;
    }
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, ram16(g, 0x1CD9Au) + 0x0100u);
    player_end_scene_wait(g);
    remove_object(g);
}

ROUTINE(rex_play_drive_sounds) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x30u) != obj8(g, 0x36u)) {
        uint8_t value_2 = 0u;
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x30u) == 0u) {
            value_2 = obj8(g, OBJ_FRAME_FLAGS) & 0x30u;
        } else {
            uint8_t value = 0u;
            if ((obj8(g, OBJ_FRAME_FLAGS) & 0x10u) != 0u) {
                value = 0x33u;
            } else {
                value = 0x32u;
            }
            play_sound_centred(g, value);
            value_2 = obj8(g, OBJ_FRAME_FLAGS) & 0x30u;
        }
        set_obj8(g, 0x36u, value_2);
    }
}

ROUTINE(rex_spawn_other_part) {
    find_effect_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        rex_set_up_other_part(g);
        set_near8(g, slot + OBJ_PARAM, 0u);
    }
}

ROUTINE(rex_spawn_mouth_smoke) {
    set_ram16(g, 0u, 0xFFF0u);
    set_ram16(g, 2u, 6u);
    set_ram16(g, 4u, 0u);
    set_ram16(g, 6u, 0u);
    spawn_moving_smoke(g);
}

ROUTINE(rex_set_up_other_part) {
    set_near8(g, g->x, near8(g, g->x) + 1u);
    set_near8(g, g->x + OBJ_TYPE, 0x29u);
    set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
    set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_near8(g, g->x + OBJ_LAYER, 6u);
    set_near16(g, g->x + OBJ_Y_ACCEL, g->dp);
}

ROUTINE(rex_spawn_missile) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        rex_set_up_shot(g);
        set_near8(g, slot + 0x3Au, 2u);
    }
    g->y = (uint8_t)second;
}

ROUTINE(rex_set_up_shot) {
    set_near8(g, g->x, near8(g, g->x) + 1u);
    set_near8(g, g->x + OBJ_TYPE, 0x29u);
    set_near8(g, g->x + OBJ_ATTR, obj8(g, 0x38u));
    set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
    set_near16(g, g->x + 0x36u, g->dp);
}

ROUTINE(rex_spawn_spiked_ceiling) {
    find_enemy_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x3Eu);
        set_near8(g, g->x + OBJ_PARAM, 0u);
    }
}
