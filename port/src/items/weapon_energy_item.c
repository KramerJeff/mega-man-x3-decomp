#include "helpers.h"

ROUTINE(update_weapon_energy_item) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: weapon_energy_start(g); break;
    case 2u: weapon_energy_run(g); break;
    case 4u: weapon_energy_remove(g); break;
    default: break;
    }
    item_set_pickup_box(g);
}

ROUTINE(weapon_energy_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj8(g, OBJ_DAMAGE, 0xFFu);
    set_obj8(g, OBJ_ATTR, (ram8(g, WRAM_PLAYER_ATTR) & 0x30u) | 4u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, obj8(g, OBJ_ATTR));
    draw_on_screen(g);
    set_obj8(g, OBJ_SPRITE_SET, 7u);
    start_anim(g, (obj8(g, OBJ_PARAM) & 0x7Fu) + 1u);
}

ROUTINE(weapon_energy_run) {
    check_far_off_screen(g);
    if (!g->c) {
        switch (obj8(g, OBJ_SUB_STATE)) {
        case 0u: weapon_energy_pop_up(g); break;
        case 2u: weapon_energy_fall(g); break;
        case 4u: weapon_energy_rest(g); break;
        case 6u: weapon_energy_collect(g); break;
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

ROUTINE(weapon_energy_pop_up) {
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
            check_player_takes_item_unless_zero(g);
            if (g->z) {
                step_anim(g);
                return;
            }
            set_obj8(g, OBJ_SUB_STATE, 6u);
            set_obj8(g, OBJ_STEP, 0u);
            weapon_energy_collect(g);
            return;
        }
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
}

ROUTINE(weapon_energy_fall) {
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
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
    check_player_takes_item_unless_zero(g);
    if (g->z) {
        step_anim(g);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_obj8(g, OBJ_STEP, 0u);
    weapon_energy_collect(g);
}

ROUTINE(weapon_energy_rest) {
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
            check_player_takes_item_unless_zero(g);
            if (g->z) {
                step_anim(g);
                return;
            }
            set_obj8(g, OBJ_SUB_STATE, 6u);
            set_obj8(g, OBJ_STEP, 0u);
            weapon_energy_collect(g);
            return;
        }
    }
    draw_on_screen(g);
    check_player_takes_item_unless_zero(g);
    if (g->z) {
        step_anim(g);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_obj8(g, OBJ_STEP, 0u);
    weapon_energy_collect(g);
}

ROUTINE(weapon_energy_collect) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: weapon_energy_collect_begin(g); break;
    case 2u: weapon_energy_refill(g); break;
    case 4u: weapon_energy_collect_end(g); break;
    default: break;
    }
}

ROUTINE(weapon_energy_collect_begin) {
    uint8_t index_2 = 0u;
    if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
        index_2 = (uint8_t)g->y;
    } else {
        uint8_t index = 0u;
        if ((obj8(g, OBJ_PARAM) & 0x7Fu) == 0u) {
            index = 8u;
        } else {
            index = 2u;
        }
        set_obj8(g, OBJ_HEALTH, index);
        uint8_t player_weapon = ram8(g, WRAM_PLAYER_WEAPON);
        if (player_weapon != 0u && player_weapon < 0x12u && (ram8(g, WRAM_SUB_TANKS + 3u + player_weapon) & 0x3Fu) != 0x1Cu) {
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
            player_hold_for_scene(g);
            g->y = player_weapon;
            return;
        }
        share_spare_weapon_energy(g);
        index_2 = player_weapon;
    }
    set_obj8(g, OBJ_STATE, 4u);
    g->y = index_2;
}

ROUTINE(weapon_energy_refill) {
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0u) {
        add_obj8(g, OBJ_DAMAGE, -1);
        if (obj8(g, OBJ_DAMAGE) != 0u) {
            index_2 = (uint8_t)g->y;
        } else {
            set_obj8(g, OBJ_DAMAGE, 4u);
            uint8_t player_weapon = ram8(g, WRAM_PLAYER_WEAPON);
            uint16_t value_2 = (ram16(g, WRAM_SUB_TANKS + 2u + player_weapon) & 0x3FFFu) + 0x0100u;
            uint16_t value = 0u;
            if (value_2 < 0x1C00u) {
                value = value_2;
            } else {
                if ((uint16_t)(obj8(g, OBJ_HEALTH) - 1u) != 0u) {
                    set_obj16(g, OBJ_HEALTH, obj8(g, OBJ_HEALTH) - 1u);
                    share_spare_weapon_energy(g);
                }
                set_obj8(g, OBJ_STEP, 4u);
                value = 0x1C00u;
            }
            set_ram16(g, WRAM_SUB_TANKS + 2u + player_weapon, value | 0xC000u);
            play_sound_centred(g, 0x15u);
            add_obj8(g, OBJ_HEALTH, -1);
            if (obj8(g, OBJ_HEALTH) != 0u) {
                index_2 = player_weapon;
            } else {
                index = player_weapon;
                set_obj8(g, OBJ_STEP, 4u);
                index_2 = index;
            }
        }
        g->y = index_2;
        return;
    }
    index = (uint8_t)g->y;
    set_obj8(g, OBJ_STEP, 4u);
    index_2 = index;
    g->y = index_2;
}

ROUTINE(weapon_energy_collect_end) {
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

ROUTINE(weapon_energy_remove) {
    remove_object(g);
}

ROUTINE(item_collide_terrain) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_WEAKNESS) != 0u) {
        index = (uint8_t)g->y;
    } else {
        uint8_t invulnerable = obj8(g, OBJ_INVULNERABLE);
        set_obj8(g, OBJ_INVULNERABLE, 0u);
        collide_terrain(g);
        set_obj8(g, OBJ_INVULNERABLE, invulnerable);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(share_spare_weapon_energy) {
    set_ram16(g, 2u, 0u);
    set_ram16(g, 0u, (obj8(g, OBJ_HEALTH) << 8) | 0u);
    uint8_t index = 2u;
    uint8_t index_2 = (uint8_t)g->y;
    uint8_t index_3 = 0u;
    uint8_t index_4 = 0u;
    uint8_t index_5 = 0u;
    uint8_t index_6 = 0u;
    uint16_t value = 0u;
    uint16_t value_2 = 0u;
    uint16_t value_3 = 0u;
    for (;;) {
        if ((ram16(g, WRAM_SUB_TANKS + 2u + index) & 0x4000u) == 0u) {
            index_5 = index_2;
        } else {
            value_3 = ram16(g, WRAM_SUB_TANKS + 2u + index) & 0x3FFFu;
            if (value_3 >= 0x1C00u) {
                index_5 = index_2;
            } else {
                value_2 = (value_3 + ram16(g, 0u)) + ((value_3 >= 0x1C00u) ? 1u : 0u);
                if (value_2 < 0x1C00u) {
                    set_ram16(g, 2u, 0u);
                    value = value_2;
                    index_4 = index_2;
                } else {
                    set_ram16(g, 0u, (value_2 - 0x1C00u) - ((value_2 < 0x1C00u) ? 1u : 0u));
                    if (ram16(g, 0u) == 0u) {
                        index_3 = index_2;
                    } else {
                        add_ram16(g, 2u, 1);
                        index_3 = index_2;
                    }
                    value = 0x1C00u;
                    index_4 = index_3;
                }
                set_ram16(g, WRAM_SUB_TANKS + 2u + index, value | 0xC000u);
                play_sound_centred(g, 0x16u);
                if (ram16(g, 2u) == 0u) {
                    index_6 = index_4;
                    break;
                }
                index_5 = index_4;
            }
        }
        index = index + 2u;
        if (index != 0x12u) {
            index_2 = index_5;
            continue;
        }
        index_6 = index_5;
        break;
    }
    g->y = index_6;
}

ROUTINE(item_set_pickup_box) {
    if (obj8(g, OBJ_WEAKNESS) == 0u) {
        uint16_t index = 0u;
        if ((obj8(g, OBJ_PARAM) & 0x7Fu) == 0u) {
            index = (uint16_t)ITEM_SET_PICKUP_BOX_DATA_2;
        } else {
            index = (uint16_t)ITEM_SET_PICKUP_BOX_DATA;
        }
        set_obj16(g, OBJ_HITBOX, index);
    } else {
        set_obj16(g, OBJ_HITBOX, (uint16_t)ITEM_SET_PICKUP_BOX_DATA_3);
    }
    g->y = (uint8_t)g->y;
}

ROUTINE(check_player_takes_item_unless_zero) {
    if (ram8(g, WRAM_PLAYER_CHARACTER) != 0u) {
        g->z = true;
        return;
    }
    check_player_takes_item(g);
}

ROUTINE(check_player_takes_item) {
    uint16_t second = g->y;
    uint8_t index = 0u;
    if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
        index = (uint8_t)g->y;
    } else if (ram8(g, WRAM_SCENE_RUNNING) != 0u) {
        index = (uint8_t)g->y;
    } else {
        g->x = 0x09D8u;
        check_overlap(g);
        if (g->c) {
            g->y = (uint8_t)second;
            g->z = false;
            return;
        }
        index = second;
    }
    g->y = index;
    g->z = true;
}
