#include "helpers.h"

ROUTINE(update_health_item) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: health_item_start(g); break;
    case 2u: health_item_run(g); break;
    case 4u: health_item_remove(g); break;
    default: break;
    }
    item_set_pickup_box(g);
}

ROUTINE(health_item_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj8(g, OBJ_DAMAGE, 0xFFu);
    set_obj8(g, OBJ_ATTR, (ram8(g, WRAM_PLAYER_ATTR) & 0x30u) | 4u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, obj8(g, OBJ_ATTR));
    uint16_t index = 0u;
    if ((obj8(g, OBJ_PARAM) & 0x7Fu) == 0u) {
        index = (uint16_t)ITEM_SET_PICKUP_BOX_DATA_2;
    } else {
        index = (uint16_t)ITEM_SET_PICKUP_BOX_DATA;
    }
    set_obj16(g, OBJ_HITBOX, index);
    draw_on_screen(g);
    set_obj8(g, OBJ_SPRITE_SET, 0x12u);
    start_anim(g, (obj8(g, OBJ_PARAM) & 0x7Fu) + 1u);
}

ROUTINE(health_item_run) {
    check_far_off_screen(g);
    if (!g->c) {
        switch (obj8(g, OBJ_SUB_STATE)) {
        case 0u: health_item_pop_up(g); break;
        case 2u: health_item_fall(g); break;
        case 4u: health_item_rest(g); break;
        case 6u: health_item_collect(g); break;
        default: break;
        }
        return;
    }
    if ((obj8(g, OBJ_PARAM) & 0x80u) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    remove_and_respawn(g);
}

ROUTINE(health_item_pop_up) {
    if (obj8(g, OBJ_STEP) == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj16(g, OBJ_Y_SPEED, 0x02F5u);
        if ((obj8(g, OBJ_PARAM) & 0x80u) != 0u) {
            set_obj16(g, OBJ_Y_SPEED, 0u);
        }
        set_obj8(g, OBJ_Y_ACCEL, 0x37u);
        set_obj8(g, OBJ_X_ACCEL, 0u);
        g->y = obj8(g, OBJ_PARAM);
        return;
    }
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 8u) == 0u) {
        move_brake_both(g);
        draw_on_screen(g);
        if ((obj8(g, OBJ_Y_SPEED + 1u) & 0x80u) == 0u) {
            item_collide_terrain(g);
            check_player_takes_item(g);
            if (g->z) {
                return;
            }
            set_obj8(g, OBJ_SUB_STATE, 6u);
            set_obj8(g, OBJ_STEP, 0u);
            health_item_collect(g);
            return;
        }
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
}

ROUTINE(health_item_fall) {
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj8(g, OBJ_STEP, 0u);
        if ((obj8(g, OBJ_DAMAGE) & 0x80u) != 0u) {
            set_obj8(g, OBJ_DAMAGE, 0xF0u);
        }
        set_obj8(g, OBJ_HEALTH, 0u);
    }
    move_brake_both(g);
    if ((int16_t)(obj16(g, OBJ_Y_SPEED) - 0xFB00u) < 0) {
        set_obj16(g, OBJ_Y_SPEED, 0xFB00u);
    }
    if (obj8(g, OBJ_DAMAGE) >= 0x3Cu || (ram8(g, WRAM_FRAME_COUNTER) & 1u) != 0u) {
        draw_on_screen(g);
    }
    item_collide_terrain(g);
    check_player_takes_item(g);
    if (g->z) {
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_obj8(g, OBJ_STEP, 0u);
    health_item_collect(g);
}

ROUTINE(health_item_rest) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_STEP) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, OBJ_STEP, 1);
        start_anim(g, (obj8(g, OBJ_PARAM) & 0x7Fu) + 2u);
        index = (uint8_t)g->y;
    }
    g->y = index;
    item_collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj8(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        return;
    }
    if (obj8(g, OBJ_WEAKNESS) == 0u && (obj8(g, OBJ_PARAM) & 0x80u) == 0u) {
        if (obj8(g, OBJ_DAMAGE) < 0x3Cu) {
            add_obj8(g, OBJ_HEALTH, -1);
        }
        add_obj8(g, OBJ_DAMAGE, -1);
        if (obj8(g, OBJ_DAMAGE) == 0u) {
            set_obj8(g, OBJ_STATE, 4u);
            return;
        }
        if ((obj8(g, OBJ_HEALTH) & 1u) != 0u) {
            check_player_takes_item(g);
            if (g->z) {
                step_anim(g);
                return;
            }
            set_obj8(g, OBJ_SUB_STATE, 6u);
            set_obj8(g, OBJ_STEP, 0u);
            health_item_collect(g);
            return;
        }
    }
    draw_on_screen(g);
    check_player_takes_item(g);
    if (g->z) {
        step_anim(g);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_obj8(g, OBJ_STEP, 0u);
    health_item_collect(g);
}

ROUTINE(health_item_collect) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: health_item_collect_begin(g); break;
    case 2u: health_item_refill(g); break;
    case 4u: health_item_collect_end(g); break;
    case 6u: health_item_second_sound(g); break;
    default: break;
    }
}

ROUTINE(health_item_collect_begin) {
    if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) != ram8(g, WRAM_MAX_HEALTH)) {
        set_obj8(g, OBJ_STEP, 2u);
        set_ram8(g, WRAM_FREEZE_SHOTS, 1u);
        set_ram8(g, WRAM_FREEZE_ENEMY_SHOTS, 1u);
        set_ram8(g, WRAM_FREEZE_ENEMIES, 1u);
        set_ram8(g, WRAM_FREEZE_ITEMS, 1u);
        set_ram8(g, WRAM_FREEZE_EFFECTS, 1u);
        set_ram8(g, WRAM_FREEZE_SMALL_OBJECTS, 1u);
        set_ram8(g, WRAM_FREEZE_CAMERA, 1u);
        set_ram8(g, WRAM_PLAYER_VISIBLE, 1u);
        set_ram8(g, WRAM_PAUSE_OFF, 0x7Fu);
        set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x80u);
        set_obj8(g, OBJ_DAMAGE, 4u);
        uint8_t index_6 = 0u;
        if ((obj8(g, OBJ_PARAM) & 0x7Fu) == 0u) {
            index_6 = 8u;
        } else {
            index_6 = 2u;
        }
        set_obj8(g, OBJ_HEALTH, index_6);
        player_hold_for_scene(g);
        return;
    }
    if (ram8(g, WRAM_PLAYER_CHARACTER) != 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    set_ram8(g, 0u, obj8(g, OBJ_PARAM) & 0x7Fu);
    uint8_t index = 0u;
    uint8_t index_2 = (uint8_t)g->y;
    uint8_t index_3 = 0u;
    uint8_t index_4 = 0u;
    uint8_t index_5 = 0u;
    uint8_t value = 0u;
    for (;;) {
        uint8_t sub_tanks = ram8(g, WRAM_SUB_TANKS + index);
        if ((sub_tanks & 0x80u) == 0u) {
            index_3 = index_2;
        } else {
            if (sub_tanks < 0x8Eu) {
                play_sound_centred(g, 0x16u);
                value = sub_tanks + 1u;
                set_ram8(g, WRAM_SUB_TANKS + index, value);
                if (value == 0x8Eu) {
                    index_5 = index_2;
                } else {
                    if (ram8(g, 0u) != 0u) {
                        index_4 = ram8(g, 0u);
                        break;
                    }
                    set_ram8(g, WRAM_SUB_TANKS + index, sub_tanks + 2u);
                    if (ram8(g, WRAM_SUB_TANKS + index) != 0x8Eu) {
                        set_obj8(g, OBJ_STEP, 6u);
                        set_obj8(g, OBJ_DAMAGE, 4u);
                        g->y = ram8(g, 0u);
                        return;
                    }
                    index_5 = ram8(g, 0u);
                }
                play_sound_centred(g, 0x17u);
                index_4 = index_5;
                break;
            }
            index_3 = index_2;
        }
        index = index + 1u;
        if (index != 4u) {
            index_2 = index_3;
            continue;
        }
        index_4 = index_3;
        break;
    }
    set_obj8(g, OBJ_STATE, 4u);
    g->y = index_4;
}

ROUTINE(health_item_refill) {
    if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0u) {
        add_obj8(g, OBJ_DAMAGE, -1);
        if (obj8(g, OBJ_DAMAGE) == 0u) {
            set_obj8(g, OBJ_DAMAGE, 4u);
            uint8_t value_2 = (ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) + 1u;
            uint8_t value = 0u;
            if (value_2 < ram8(g, WRAM_MAX_HEALTH)) {
                value = value_2;
            } else {
                set_obj8(g, OBJ_STEP, 4u);
                value = ram8(g, WRAM_MAX_HEALTH);
            }
            set_ram8(g, WRAM_PLAYER_HEALTH, value | 0x80u);
            play_sound_centred(g, 0x15u);
            add_obj8(g, OBJ_HEALTH, -1);
            if (obj8(g, OBJ_HEALTH) == 0u) {
                set_obj8(g, OBJ_STEP, 4u);
            }
        }
        return;
    }
    set_obj8(g, OBJ_STEP, 4u);
}

ROUTINE(health_item_collect_end) {
    set_ram8(g, WRAM_FREEZE_SHOTS, 0u);
    set_ram8(g, WRAM_FREEZE_ENEMY_SHOTS, 0u);
    set_ram8(g, WRAM_FREEZE_ENEMIES, 0u);
    set_ram8(g, WRAM_FREEZE_ITEMS, 0u);
    set_ram8(g, WRAM_FREEZE_EFFECTS, 0u);
    set_ram8(g, WRAM_FREEZE_SMALL_OBJECTS, 0u);
    set_ram8(g, WRAM_FREEZE_CAMERA, 0u);
    set_ram8(g, WRAM_PAUSE_OFF, 0u);
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) & 0x7Fu);
    player_resume(g);
}

ROUTINE(health_item_second_sound) {
    add_obj8(g, OBJ_DAMAGE, -1);
    if (obj8(g, OBJ_DAMAGE) != 0u) {
        return;
    }
    play_sound_centred(g, 0x16u);
    health_item_remove(g);
}

ROUTINE(health_item_remove) {
    remove_object(g);
}
