#include "helpers.h"

#define CAPSULE_TIMER 0x34u
#define DEMO_STEP 0x3Cu
#define DEMO_TIMER 0x3Du
#define SAVED_PAD_CONFIG WRAM_CAPSULE_SAVED_PAD_CONFIG
#define PAD_CONFIG_SIZE 6u

static void set_step(Game *g, uint8_t step) {
    set_obj8(g, OBJ_STEP, step);
}

static void set_phase(Game *g, uint8_t phase) {
    set_obj8(g, OBJ_SUB_STATE, phase);
    set_step(g, 0u);
}

static bool first_step(Game *g) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x != 0u) {
        return false;
    }
    add_obj8(g, OBJ_STEP, 1);
    return true;
}

static bool counted_down(Game *g) {
    add_obj8(g, CAPSULE_TIMER, -1);
    return obj8(g, CAPSULE_TIMER) == 0u;
}

static uint16_t stage_entry(const Game *g) {
    return (uint8_t)(ram8(g, WRAM_STAGE) * 4u);
}

ROUTINE(update_light_capsule) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: light_capsule_start(g); break;
    case 2u: light_capsule_run(g); break;
    case 4u: light_capsule_remove(g); break;
    default: break;
    }
}

ROUTINE(light_capsule_start) {
    set_ram8(g, 0x1CFFFu, 0u);
    uint8_t index = 0u;
    uint8_t value = 0u;
    if (ram8(g, WRAM_STAGE) == 0x0Au) {
        if ((ram8(g, WRAM_ARMOUR) & ram8(g, WRAM_HEART_TANKS)) != 0xFFu) {
            index = (uint8_t)g->y;
        } else if (ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS) != 0x0Fu) {
            index = (uint8_t)g->y;
        } else {
            if (ram8(g, WRAM_PLAYER_HEALTH) == ram8(g, WRAM_MAX_HEALTH)) {
                value = rom8(g, LIGHT_CAPSULE_START_PARAM + ram8(g, WRAM_STAGE));
                if ((rom8(g, ARMOUR_PIECE_GIVE_LEGS_DATA + value) & 0xF0u) != 0u) {
                    if ((rom8(g, ARMOUR_PIECE_GIVE_LEGS_DATA + value) & ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS)) != 0u) {
                        index = value;
                        g->y = index;
                        remove_object(g);
                        return;
                    }
                    if (((rom8(g, ARMOUR_PIECE_GIVE_LEGS_DATA + value) >> 4) & ram8(g, WRAM_ARMOUR)) == 0u) {
                        set_ram8(g, 0x1CFFFu, 1u);
                    } else if ((ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS) & 0xF0u) != 0u) {
                        set_ram8(g, 0x1CFFFu, 2u);
                    }
                } else if ((rom8(g, ARMOUR_PIECE_GIVE_LEGS_DATA + value) & ram8(g, WRAM_ARMOUR)) != 0u) {
                    index = value;
                    g->y = index;
                    remove_object(g);
                    return;
                }
                init_object(g);
                set_obj8(g, OBJ_TILE_BASE, 0xA0u);
                set_obj8(g, OBJ_DAMAGE, 0u);
                set_obj8(g, OBJ_ATTR, 0x3Fu);
                set_obj8(g, OBJ_LAYER, 2u);
                set_obj8(g, OBJ_INVULNERABLE, 2u);
                set_obj8(g, OBJ_HEALTH, 1u);
                set_obj8(g, OBJ_FRAME_FLAGS, 0u);
                set_obj8(g, OBJ_GROUP, 0x88u);
                set_obj8(g, OBJ_SUB_STATE, 2u);
                set_obj16(g, OBJ_X, rom16(g, LIGHT_CAPSULE_START_DATA_2 + (uint8_t)(ram8(g, WRAM_STAGE) << 2)));
                set_obj16(g, OBJ_Y, rom16(g, LIGHT_CAPSULE_START_DATA_3 + (uint8_t)(ram8(g, WRAM_STAGE) << 2)));
                set_obj16(g, OBJ_HITBOX, (uint16_t)LIGHT_CAPSULE_START_DATA);
                g->y = value;
                return;
            }
            index = (uint8_t)g->y;
        }
        g->y = index;
        remove_object(g);
        return;
    }
    value = rom8(g, LIGHT_CAPSULE_START_PARAM + ram8(g, WRAM_STAGE));
    if ((rom8(g, ARMOUR_PIECE_GIVE_LEGS_DATA + value) & 0xF0u) != 0u) {
        if ((rom8(g, ARMOUR_PIECE_GIVE_LEGS_DATA + value) & ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS)) != 0u) {
            index = value;
            g->y = index;
            remove_object(g);
            return;
        }
        if (((rom8(g, ARMOUR_PIECE_GIVE_LEGS_DATA + value) >> 4) & ram8(g, WRAM_ARMOUR)) == 0u) {
            set_ram8(g, 0x1CFFFu, 1u);
        } else if ((ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS) & 0xF0u) != 0u) {
            set_ram8(g, 0x1CFFFu, 2u);
        }
    } else if ((rom8(g, ARMOUR_PIECE_GIVE_LEGS_DATA + value) & ram8(g, WRAM_ARMOUR)) != 0u) {
        index = value;
        g->y = index;
        remove_object(g);
        return;
    }
    init_object(g);
    set_obj8(g, OBJ_TILE_BASE, 0xA0u);
    set_obj8(g, OBJ_DAMAGE, 0u);
    set_obj8(g, OBJ_ATTR, 0x3Fu);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 2u);
    set_obj8(g, OBJ_HEALTH, 1u);
    set_obj8(g, OBJ_FRAME_FLAGS, 0u);
    set_obj8(g, OBJ_GROUP, 0x88u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj16(g, OBJ_X, rom16(g, LIGHT_CAPSULE_START_DATA_2 + (uint8_t)(ram8(g, WRAM_STAGE) << 2)));
    set_obj16(g, OBJ_Y, rom16(g, LIGHT_CAPSULE_START_DATA_3 + (uint8_t)(ram8(g, WRAM_STAGE) << 2)));
    set_obj16(g, OBJ_HITBOX, (uint16_t)LIGHT_CAPSULE_START_DATA);
    g->y = value;
}

ROUTINE(light_capsule_run) {
    uint16_t second = g->y;
    check_far_off_screen(g);
    if (g->c) {
        remove_and_respawn(g);
        return;
    }
    set_obj8(g, OBJ_CONTACT, obj8(g, OBJ_CONTACT) | 0x80u);
    uint8_t index = 0u;
    if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x1Eu) {
        index = second;
    } else {
        set_obj16(g, OBJ_HITBOX, (obj8(g, OBJ_FRAME_FLAGS) & 0x0Fu) + (uint16_t)LIGHT_CAPSULE_START_DATA);
        set_a8(g, obj16(g, OBJ_HITBOX));
        push_player_out(g);
        light_capsule_next_hitbox(g);
        touch_player(g);
        index = (uint8_t)g->y;
    }
    set_obj16(g, OBJ_HITBOX, (obj8(g, OBJ_FRAME_FLAGS) & 0x0Fu) + (uint16_t)LIGHT_CAPSULE_RUN_DATA);
    set_a8(g, obj16(g, OBJ_HITBOX));
    g->y = index;
    push_player_out(g);
    light_capsule_next_hitbox(g);
    touch_player(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: light_capsule_rise(g); break;
    case 2u: light_capsule_wait(g); break;
    case 4u: light_capsule_hologram(g); break;
    case 6u: light_capsule_wait_for_entry(g); break;
    case 8u: light_capsule_upgrade(g); break;
    default: break;
    }
    draw_near_screen(g);
}

ROUTINE(light_capsule_rise) {
    if (first_step(g)) {
        set_obj16(g, OBJ_Y_SPEED, 0x0200u);
        set_obj16(g, OBJ_PROBE_X, 0x2C00u);
        set_a8(g, 0x40u);
        start_shake_x(g);
        start_anim(g, 0u);
    }
    probe_terrain_long(g);
    if ((uint8_t)g->a < 0x33u) {
        set_phase(g, 2u);
    }
    move_object_y(g);
    step_anim(g);
}

ROUTINE(light_capsule_wait) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_STEP) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, OBJ_STEP, 1);
        start_anim(g, 0u);
        index = (uint8_t)g->y;
    }
    uint8_t index_2 = 0u;
    if (ram8(g, WRAM_PLAYER_CHARACTER) != 0u) {
        index_2 = index;
    } else {
        set_obj8(g, OBJ_HITBOX, 0xB6u);
        set_obj8(g, OBJ_HITBOX + 1u, 0xCCu);
        g->y = index;
        hurt_player_on_touch(g);
        uint16_t second = g->y;
        if (g->z) {
            index_2 = (uint8_t)g->y;
        } else {
            set_a8(g, 0xF1u);
            sound_queue_long(g);
            add_ram8(g, WRAM_PAUSE_OFF, 1);
            set_obj8(g, OBJ_SUB_STATE, 4u);
            set_obj8(g, OBJ_STEP, 0u);
            player_enter_door(g);
            set_ram16(g, 0x1F000u, ram16(g, WRAM_CAMERA_TARGET_MIN_X));
            set_ram16(g, 0x1F002u, ram16(g, WRAM_CAMERA_TARGET_MAX_X));
            set_ram16(g, 0x1F004u, ram16(g, WRAM_CAMERA_TARGET_MIN_Y));
            set_ram16(g, 0x1F006u, ram16(g, WRAM_CAMERA_TARGET_MAX_Y));
            if (rom16(g, LIGHT_CAPSULE_WAIT_DATA_2 + (uint8_t)(ram8(g, WRAM_STAGE) << 2)) != 0u) {
                set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, rom16(g, LIGHT_CAPSULE_WAIT_DATA_2 + (uint8_t)(ram8(g, WRAM_STAGE) << 2)));
                set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, rom16(g, LIGHT_CAPSULE_WAIT_DATA_2 + (uint8_t)(ram8(g, WRAM_STAGE) << 2)));
                set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, rom16(g, LIGHT_CAPSULE_WAIT_CAMERA_TARGET_MIN_Y + (uint8_t)(ram8(g, WRAM_STAGE) << 2)));
                set_ram16(g, WRAM_CAMERA_TARGET_MAX_Y, rom16(g, LIGHT_CAPSULE_WAIT_CAMERA_TARGET_MIN_Y + (uint8_t)(ram8(g, WRAM_STAGE) << 2)));
            }
            index_2 = second;
        }
    }
    g->y = index_2;
    step_anim(g);
}

ROUTINE(light_capsule_hologram) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: light_capsule_wait_camera(g); break;
    case 2u: light_capsule_open(g); break;
    case 4u: light_capsule_opening(g); break;
    default: break;
    }
}

ROUTINE(light_capsule_wait_camera) {
    uint16_t entry = stage_entry(g);
    g->x = entry;
    if (rom16(g, LIGHT_CAPSULE_WAIT_DATA_2 + entry) != 0u
        && (ram16(g, WRAM_CAMERA_X) != ram16(g, WRAM_CAMERA_LAST_X) || ram16(g, WRAM_CAMERA_Y) != ram16(g, WRAM_CAMERA_LAST_Y))) {
        return;
    }
    set_step(g, 2u);
}

ROUTINE(light_capsule_open) {
    set_step(g, 4u);
    play_sound_here(g, 0x5Cu);
    start_anim(g, 1u);
    light_capsule_opening(g);
}

ROUTINE(light_capsule_opening) {
    uint16_t second = g->y;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        step_anim(g);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_obj8(g, OBJ_STEP, 0u);
    clear_shots_keep_switch_lock(g);
    find_enemy_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x5Cu);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_PARAM, ram8(g, 0x1CFFFu));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) + 0x000Au);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
    }
    g->y = (uint8_t)second;
}

ROUTINE(light_capsule_wait_for_entry) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_STEP) != 0u) {
        index = (uint8_t)g->y;
    } else {
        if (ram8(g, 0x1CFFFu) != 0u) {
            set_obj8(g, OBJ_SUB_STATE, 8u);
            set_obj8(g, OBJ_STEP, 0x10u);
            start_anim(g, 2u);
            light_capsule_upgrade(g);
            return;
        }
        add_obj8(g, OBJ_STEP, 1);
        start_anim(g, 2u);
        index = (uint8_t)g->y;
    }
    uint8_t index_2 = 0u;
    if (ram8(g, 0x1CFFFu) != 0u) {
        index_2 = index;
    } else if (ram8(g, WRAM_PLAYER_CHARACTER) != 0u) {
        index_2 = index;
    } else {
        set_obj8(g, OBJ_HITBOX, 0xBAu);
        set_obj8(g, OBJ_HITBOX + 1u, 0xCCu);
        g->y = index;
        hurt_player_on_touch(g);
        if (g->z) {
            index_2 = (uint8_t)g->y;
        } else {
            set_obj8(g, OBJ_SUB_STATE, 8u);
            set_obj8(g, OBJ_STEP, 0u);
            set_ram8(g, WRAM_PLAYER_INVULNERABLE, 8u);
            add_ram8(g, WRAM_PAUSE_OFF, 1);
            index_2 = (uint8_t)g->y;
        }
    }
    g->y = index_2;
    step_anim(g);
}

ROUTINE(light_capsule_upgrade) {
    switch (obj8(g, OBJ_STEP)) {
    case 0x00u: light_capsule_lock_player(g); break;
    case 0x02u: light_capsule_beam_start(g); break;
    case 0x04u: light_capsule_beam_grow(g); break;
    case 0x06u: light_capsule_beam_shrink(g); break;
    case 0x08u: light_capsule_show_armour_piece(g); break;
    case 0x0Au: light_capsule_player_pose(g); break;
    case 0x0Cu: light_capsule_demo_start(g); break;
    case 0x0Eu: light_capsule_demo_play(g); break;
    case 0x10u: light_capsule_leave(g); break;
    default: break;
    }
}

ROUTINE(light_capsule_lock_player) {
    set_obj8(g, OBJ_STEP, 2u);
    set_ram16(g, WRAM_PLAYER_X, obj16(g, OBJ_X));
    set_ram16(g, WRAM_PAD1_HELD, 0u);
    set_ram16(g, WRAM_PAD1_LAST, 0u);
    set_ram16(g, WRAM_PAD1_PRESSED, 0u);
    set_ram16(g, WRAM_PLAYER_PAD_HELD, 0u);
    set_ram16(g, WRAM_PLAYER_PAD_LAST, 0u);
    set_obj8(g, 0x34u, 0x14u);
    add_ram8(g, WRAM_PAD1_OFF, 1);
    add_ram8(g, WRAM_WEAPON_SWITCH_OFF, 1);
    set_ram8(g, WRAM_PLAYER_WEAPON, 0u);
    set_ram8(g, WRAM_PLAYER_CHARGE_STATE, 0u);
    set_ram8(g, WRAM_PLAYER_SHOT_LEVEL, 0u);
    set_ram8(g, WRAM_PLAYER_CHARGE_FLASH_TIMER, 0u);
    set_ram8(g, WRAM_PLAYER_CHARGE_FLASH_LEVEL, 0u);
    set_ram8(g, WRAM_PLAYER_FIRST_SHOT_READY, 0u);
    set_ram8(g, WRAM_PLAYER_SECOND_SHOT_READY, 0u);
    set_ram8(g, WRAM_SLOW_TIME, 0u);
    set_ram8(g, WRAM_SHOT_BUFFERS_USED, 0u);
    set_ram8(g, WRAM_SHOTS_AFTER_ENEMIES, 0u);
    set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0xFBu);
    set_ram8(g, WRAM_WEAPON_BAR_STATE, 4u);
    set_ram8(g, WRAM_PLAYER_SHOT_LIMIT, 3u);
    g->x = 0x0030u;
    g->y = 0x0040u;
    load_palette_set_at(g);
    g->y = 0x0100u;
    load_palette_set(g);
    uint16_t second = g->y;
    clear_shots_keep_switch_lock(g);
    reset_charge_with_sound(g);
    play_sound_here(g, 0x1Bu);
    player_enter_door(g);
    set_ram8(g, WRAM_PLAYER_SCENE_HOLD, 0u);
    set_ram8(g, 0x1CFFEu, ram8(g, WRAM_SECTION_DATA));
    set_ram8(g, WRAM_SECTION_DATA, 0x12u);
    start_load_section_sprites_long(g);
    g->y = (uint8_t)second;
}

ROUTINE(light_capsule_beam_start) {
    add_obj8(g, 0x34u, -1);
    if (obj8(g, 0x34u) == 0u) {
        set_obj8(g, OBJ_STEP, 4u);
        set_ram8(g, WRAM_SECTION_DATA, ram8(g, 0x1CFFEu));
        set_obj8(g, 0x34u, 0xFFu);
        set_obj8(g, 0x39u, 8u);
        set_obj8(g, 0x38u, 8u);
        set_obj8(g, 0x3Bu, 3u);
        set_obj8(g, 0x3Au, 0u);
        set_obj8(g, 0x37u, 8u);
        set_obj8(g, 0x36u, 8u);
        set_obj8(g, 0x35u, 1u);
    }
}

ROUTINE(light_capsule_beam_grow) {
    set_a8(g, 0u);
    light_capsule_spawn_sparks(g);
    add_obj8(g, 0x34u, -1);
    if (obj8(g, 0x34u) == 0u) {
        set_obj8(g, OBJ_STEP, 6u);
        set_obj8(g, 0x34u, 0x80u);
        return;
    }
    uint8_t index = 0u;
    if (obj8(g, 0x34u) != 0x14u) {
        index = (uint8_t)g->y;
    } else {
        set_a8(g, 0u);
        light_capsule_spawn_armour_piece(g);
        index = (uint8_t)g->y;
    }
    add_obj8(g, 0x38u, -1);
    uint8_t index_2 = 0u;
    if (obj8(g, 0x38u) != 0u) {
        index_2 = index;
    } else {
        set_obj8(g, 0x38u, obj8(g, 0x39u));
        add_obj8(g, 0x3Bu, -1);
        if (obj8(g, 0x3Bu) == 0u) {
            set_obj8(g, 0x3Bu, 3u);
            if (true) {
                light_capsule_speed_up_flash(g);
            } else {
                light_capsule_slow_down_flash(g);
            }
        }
        set_obj8(g, 0x3Au, (obj8(g, 0x3Au) + 1u) & 3u);
        set_ram8(g, 0u, obj8(g, 0x3Au));
        set_ram8(g, 1u, 0u);
        uint16_t value = 0u;
        if ((int16_t)(rom8(g, LIGHT_CAPSULE_START_PARAM + ram8(g, WRAM_STAGE)) - 4u) < 0) {
            value = 0x0162u;
        } else {
            value = 0x00D6u;
        }
        set_ram16(g, 2u, value);
        g->y = (ram8(g, 0u) << 1) + ram16(g, 2u);
        load_palette_set(g);
        index_2 = (uint8_t)g->y;
    }
    g->y = index_2;
}

ROUTINE(light_capsule_beam_shrink) {
    set_a8(g, 1u);
    light_capsule_spawn_sparks(g);
    if (near8(g, ram16(g, 0x1CFFCu)) == 0u || near8(g, ram16(g, 0x1CFFCu) + OBJ_STATE) != 2u) {
        set_obj8(g, OBJ_STEP, 8u);
        set_obj8(g, 0x34u, 0x1Eu);
        uint16_t index = 0u;
        if ((int16_t)(rom8(g, LIGHT_CAPSULE_START_PARAM + ram8(g, WRAM_STAGE)) - 4u) < 0) {
            index = 0x0162u;
        } else {
            index = 0x00D6u;
        }
        g->y = index;
        load_palette_set(g);
        load_weapon_palette_long(g);
        g->y = (uint8_t)g->y;
        return;
    }
    add_obj8(g, 0x38u, -1);
    uint8_t index_2 = 0u;
    if (obj8(g, 0x38u) != 0u) {
        index_2 = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x38u, obj8(g, 0x39u));
        add_obj8(g, 0x3Bu, -1);
        if (obj8(g, 0x3Bu) == 0u) {
            set_obj8(g, 0x3Bu, 3u);
            if (false) {
                light_capsule_speed_up_flash(g);
            } else {
                light_capsule_slow_down_flash(g);
            }
        }
        set_obj8(g, 0x3Au, (obj8(g, 0x3Au) + 1u) & 3u);
        set_ram8(g, 0u, obj8(g, 0x3Au));
        set_ram8(g, 1u, 0u);
        uint16_t value = 0u;
        if ((int16_t)(rom8(g, LIGHT_CAPSULE_START_PARAM + ram8(g, WRAM_STAGE)) - 4u) < 0) {
            value = 0x0162u;
        } else {
            value = 0x00D6u;
        }
        set_ram16(g, 2u, value);
        g->y = (ram8(g, 0u) << 1) + ram16(g, 2u);
        load_palette_set(g);
        index_2 = (uint8_t)g->y;
    }
    g->y = index_2;
}

ROUTINE(light_capsule_show_armour_piece) {
    add_obj8(g, 0x34u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x34u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 0x0Au);
        set_obj8(g, 0x34u, 0x1Eu);
        if (rom8(g, LIGHT_CAPSULE_START_PARAM + ram8(g, WRAM_STAGE)) == 8u) {
            index = (uint8_t)g->y;
        } else {
            set_a8(g, 1u);
            light_capsule_spawn_armour_piece(g);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}

ROUTINE(light_capsule_player_pose) {
    add_obj8(g, 0x34u, -1);
    if (obj8(g, 0x34u) == 0u) {
        set_obj8(g, OBJ_STEP, 0x0Cu);
        set_obj8(g, 0x34u, 0x3Cu);
        player_start_weapon_pose(g);
    }
}

ROUTINE(light_capsule_demo_start) {
    if (!counted_down(g)) {
        return;
    }
    set_ram8(g, WRAM_PLAYER_INVULNERABLE, 0u);
    set_step(g, 0x0Eu);
    set_obj8(g, DEMO_STEP, 0u);
    set_obj8(g, DEMO_TIMER, 1u);
    for (uint32_t i = PAD_CONFIG_SIZE; i != 0u; i--) {
        set_ram8(g, SAVED_PAD_CONFIG + i - 1u, ram8(g, WRAM_PAD_CONFIG + i - 1u));
    }
    for (uint32_t i = PAD_CONFIG_SIZE; i != 0u; i--) {
        set_ram8(g, WRAM_PAD_CONFIG + i - 1u, rom8(g, TASK_BOOT_PAD_CONFIG + i - 1u));
    }
    g->x = 0x00FFu;
}

ROUTINE(light_capsule_demo_play) {
    add_obj8(g, 0x3Du, -1);
    if (obj8(g, 0x3Du) == 0u) {
        if (rom8(g, LIGHT_CAPSULE_DEMO_PLAY_DATA + (uint8_t)(rom8(g, LIGHT_CAPSULE_DEMO_PLAY_DATA + ram8(g, WRAM_STAGE)) + obj8(g, 0x3Cu))) == 0xFFu) {
            set_obj8(g, OBJ_STEP, 0x10u);
            add_ram8(g, WRAM_PAD1_OFF, -1);
            add_ram8(g, WRAM_WEAPON_SWITCH_OFF, -1);
            set_ram8(g, WRAM_PLAYER_INVULNERABLE, 0u);
            add_ram8(g, WRAM_PAUSE_OFF, -1);
            light_capsule_after_demo(g);
            uint8_t index = 5u;
            do {
                set_ram8(g, 0xFFC0u + index, ram8(g, 0x1F008u + index));
                index = index - 1u;
            } while ((index & 0x80u) == 0u);
            return;
        }
        set_obj8(g, 0x3Du, rom8(g, LIGHT_CAPSULE_DEMO_PLAY_DATA + (uint8_t)(rom8(g, LIGHT_CAPSULE_DEMO_PLAY_DATA + ram8(g, WRAM_STAGE)) + obj8(g, 0x3Cu))));
        set_obj8(g, 0x3Eu, rom8(g, LIGHT_CAPSULE_DEMO_PLAY_DATA_2 + (uint8_t)(rom8(g, LIGHT_CAPSULE_DEMO_PLAY_DATA + ram8(g, WRAM_STAGE)) + obj8(g, 0x3Cu))));
        set_obj8(g, 0x3Fu, rom8(g, LIGHT_CAPSULE_DEMO_PLAY_DATA_3 + (uint8_t)(rom8(g, LIGHT_CAPSULE_DEMO_PLAY_DATA + ram8(g, WRAM_STAGE)) + obj8(g, 0x3Cu))));
        add_obj8(g, 0x3Cu, 1);
        add_obj8(g, 0x3Cu, 1);
        add_obj8(g, 0x3Cu, 1);
    }
    set_ram16(g, WRAM_PAD1_LAST, ram16(g, WRAM_PAD1_HELD));
    set_ram16(g, WRAM_PAD1_HELD, obj16(g, 0x3Eu));
    set_ram16(g, WRAM_PAD1_PRESSED, (obj16(g, 0x3Eu) ^ ram16(g, WRAM_PAD1_LAST)) & ram16(g, WRAM_PAD1_HELD));
}

ROUTINE(light_capsule_leave) {
    check_far_off_screen(g);
    if (g->c) {
        set_obj8(g, OBJ_STATE, 4u);
    }
    step_anim(g);
}

ROUTINE(light_capsule_remove) {
    remove_object(g);
}

ROUTINE(light_capsule_spawn_sparks) {
    set_ram8(g, 0u, (uint8_t)g->a);
    add_obj8(g, 0x36u, -1);
    uint8_t index_3 = 0u;
    if (obj8(g, 0x36u) != 0u) {
        index_3 = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x36u, 9u - obj8(g, 0x35u));
        add_obj8(g, 0x37u, -1);
        if (obj8(g, 0x37u) == 0u) {
            if (ram8(g, 0u) != 0u) {
                light_capsule_slow_down_sparks(g);
            } else {
                light_capsule_speed_up_sparks(g);
            }
        }
        uint16_t index = 3u;
        uint16_t index_2 = 0u;
        for (;;) {
            find_effect_slot(g);
            uint16_t slot = g->x;
            if (!g->z) {
                index_2 = index;
                break;
            }
            set_near8(g, slot, near8(g, slot) + 1u);
            set_near8(g, slot + OBJ_TYPE, 0x39u);
            set_near8(g, slot + OBJ_ATTR, obj8(g, OBJ_ATTR));
            set_near8(g, slot + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
            set_near8(g, slot + OBJ_PARAM, obj8(g, 0x35u));
            set_near16(g, slot + OBJ_Y, obj16(g, OBJ_Y) - 0x0018u);
            random(g);
            set_ram16(g, 0u, (uint8_t)g->a & 0x1Fu);
            set_near16(g, slot + OBJ_X, (obj16(g, OBJ_X) - 0x0010u) + ram16(g, 0u));
            index = index - 1u;
            if ((index & 0x8000u) != 0u) {
                index_2 = index;
                break;
            }
        }
        index_3 = index_2;
    }
    g->y = index_3;
}

ROUTINE(light_capsule_speed_up_sparks) {
    if (obj8(g, 0x35u) != 7u) {
        add_obj8(g, 0x35u, 1);
    }
    set_obj8(g, 0x37u, 3u);
}

ROUTINE(light_capsule_slow_down_sparks) {
    if (obj8(g, 0x35u) != 1u) {
        add_obj8(g, 0x35u, -1);
    }
    set_obj8(g, 0x37u, 1u);
}

ROUTINE(light_capsule_spawn_armour_piece) {
    uint16_t second = g->y;
    set_ram8(g, 0u, (uint8_t)g->a);
    find_enemy_slot(g);
    uint16_t index = 0u;
    if (!g->z) {
        index = second;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x4Eu);
        set_near8(g, g->x + OBJ_STEP, ram8(g, 0u));
        set_near8(g, g->x + OBJ_PARAM, rom8(g, LIGHT_CAPSULE_START_PARAM + (uint16_t)((high_byte(g->a) << 8) | ram8(g, WRAM_STAGE))));
        set_ram16(g, 0x1CFFCu, g->x);
        index = (high_byte(g->a) << 8) | ram8(g, WRAM_STAGE);
    }
    g->y = (uint8_t)index;
}

ROUTINE(light_capsule_speed_up_flash) {
    if (obj8(g, 0x39u) != 1u) {
        add_obj8(g, 0x39u, -1);
    }
}

ROUTINE(light_capsule_slow_down_flash) {
    if (obj8(g, 0x39u) != 8u) {
        add_obj8(g, 0x39u, 1);
    }
}

ROUTINE(light_capsule_next_hitbox) {
    add_obj16(g, OBJ_HITBOX, 0x10);
}

ROUTINE(light_capsule_after_demo) {
    g->c = (rom8(g, LIGHT_CAPSULE_START_PARAM + ram8(g, WRAM_STAGE)) & 0x80u) != 0u;
    switch ((uint8_t)(rom8(g, LIGHT_CAPSULE_START_PARAM + ram8(g, WRAM_STAGE)) << 1)) {
    case 0u: light_capsule_after_demo_head(g); break;
    case 2u:
    case 6u:
    case 8u:
    case 0x0Au:
    case 0x0Eu:
    case 0x10u: light_capsule_after_demo_nothing(g); break;
    case 4u: light_capsule_after_demo_body(g); break;
    case 0x0Cu: light_capsule_after_demo_body_chip(g); break;
    default: break;
    }
}

ROUTINE(light_capsule_after_demo_nothing) {
    (void)g;
}

ROUTINE(light_capsule_after_demo_head) {
    add_ram8(g, WRAM_WEAPON_SWITCH_OFF, 1);
    add_ram8(g, WRAM_PAUSE_OFF, 1);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, 1);
    light_capsule_show_item_map(g);
}

ROUTINE(light_capsule_after_demo_body) {
    set_ram8(g, WRAM_PLAYER_FLAGS, ram8(g, WRAM_PLAYER_FLAGS) | 0x80u);
    try_start_body_armour_field_long(g);
}

ROUTINE(light_capsule_after_demo_body_chip) {
    set_ram8(g, WRAM_PLAYER_FLAGS, ram8(g, WRAM_PLAYER_FLAGS) | 0x20u);
    try_start_body_armour_field_long(g);
}
