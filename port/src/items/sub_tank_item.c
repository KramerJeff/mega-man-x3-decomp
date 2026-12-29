#include "helpers.h"

ROUTINE(update_sub_tank_item) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: sub_tank_start(g); break;
    case 2u: sub_tank_run(g); break;
    case 4u: sub_tank_remove(g); break;
    default: break;
    }
    sub_tank_set_pickup_box(g);
}

ROUTINE(sub_tank_start) {
    if ((ram8(g, WRAM_ARMOUR) & obj8(g, OBJ_PARAM)) != 0u) {
        remove_object(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj8(g, OBJ_DAMAGE, 0xFFu);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0xFFu);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, 0x1828Cu));
    set_obj8(g, OBJ_ATTR, (ram8(g, WRAM_PLAYER_ATTR) & 0x30u) | 4u);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | (ram8(g, 0x1838Cu) & 1u));
    draw_on_screen(g);
    set_obj8(g, OBJ_SPRITE_SET, 0x96u);
    start_anim(g, 0u);
}

ROUTINE(sub_tank_run) {
    check_far_off_screen(g);
    if (!g->c) {
        switch (obj8(g, OBJ_SUB_STATE)) {
        case 0u: sub_tank_pop_up(g); break;
        case 2u: sub_tank_fall(g); break;
        case 4u: sub_tank_rest(g); break;
        case 6u: sub_tank_collect(g); break;
        default: break;
        }
        return;
    }
    remove_and_respawn(g);
}

ROUTINE(sub_tank_pop_up) {
    if (obj8(g, OBJ_STEP) == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj16(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_ACCEL, 0x37u);
        set_obj8(g, OBJ_X_ACCEL, 0u);
        return;
    }
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 8u) == 0u) {
        move_brake_both(g);
        draw_on_screen(g);
        if ((obj8(g, OBJ_Y_SPEED + 1u) & 0x80u) == 0u) {
            item_collide_terrain(g);
            check_player_takes_item_unless_zero(g);
            if (!g->z) {
                set_obj8(g, OBJ_SUB_STATE, 6u);
                set_obj8(g, OBJ_STEP, 0u);
                set_ram8(g, WRAM_PAUSE_OFF, 6u);
            }
            step_anim(g);
            return;
        }
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
}

ROUTINE(sub_tank_fall) {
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
    if (!g->z) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
        set_obj8(g, OBJ_STEP, 0u);
        set_ram8(g, WRAM_PAUSE_OFF, 6u);
    }
    step_anim(g);
}

ROUTINE(sub_tank_rest) {
    item_collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj8(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        return;
    }
    if (obj8(g, OBJ_WEAKNESS) == 0u && obj8(g, OBJ_PARAM) == 0u) {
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
            if (!g->z) {
                set_obj8(g, OBJ_SUB_STATE, 6u);
                set_obj8(g, OBJ_STEP, 0u);
                set_ram8(g, WRAM_PAUSE_OFF, 6u);
            }
            step_anim(g);
            return;
        }
    }
    draw_on_screen(g);
    check_player_takes_item_unless_zero(g);
    if (!g->z) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
        set_obj8(g, OBJ_STEP, 0u);
        set_ram8(g, WRAM_PAUSE_OFF, 6u);
    }
    step_anim(g);
}

ROUTINE(sub_tank_collect) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: sub_tank_collect_begin(g); break;
    case 2u: sub_tank_collect_wait(g); break;
    case 4u: sub_tank_collect_end(g); break;
    default: break;
    }
}

ROUTINE(sub_tank_collect_begin) {
    uint16_t second = g->y;
    if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0u) {
        uint8_t index = 0u;
        for (;;) {
            if ((ram8(g, WRAM_SUB_TANKS + index) & 0x80u) != 0u) {
                index = index + 1u;
                if (index == 4u) {
                    break;
                }
                continue;
            }
            set_ram8(g, WRAM_SUB_TANKS + index, 0x80u);
            set_ram8(g, WRAM_ARMOUR, ram8(g, WRAM_ARMOUR) | obj8(g, OBJ_PARAM));
            set_obj8(g, OBJ_STEP, 2u);
            set_ram8(g, WRAM_FREEZE_SHOTS, 1u);
            set_ram8(g, WRAM_FREEZE_ENEMY_SHOTS, 1u);
            set_ram8(g, WRAM_FREEZE_ENEMIES, 1u);
            set_ram8(g, WRAM_FREEZE_ITEMS, 1u);
            set_ram8(g, WRAM_FREEZE_EFFECTS, 1u);
            set_ram8(g, WRAM_FREEZE_SMALL_OBJECTS, 1u);
            set_ram8(g, WRAM_FREEZE_CAMERA, 1u);
            set_ram8(g, WRAM_PLAYER_VISIBLE, 1u);
            set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x80u);
            player_hold_for_scene(g);
            set_obj8(g, OBJ_HEALTH, 0x50u);
            play_sound_centred(g, 0x19u);
            g->y = second;
            return;
        }
    }
    set_obj8(g, OBJ_STATE, 4u);
    g->y = second;
}

ROUTINE(sub_tank_collect_wait) {
    add_obj8(g, OBJ_HEALTH, -1);
    if (obj8(g, OBJ_HEALTH) == 0u) {
        set_obj8(g, OBJ_STEP, 4u);
    }
}

ROUTINE(sub_tank_collect_end) {
    set_ram8(g, WRAM_FREEZE_SHOTS, 0u);
    set_ram8(g, WRAM_FREEZE_ENEMY_SHOTS, 0u);
    set_ram8(g, WRAM_FREEZE_ENEMIES, 0u);
    set_ram8(g, WRAM_FREEZE_ITEMS, 0u);
    set_ram8(g, WRAM_FREEZE_EFFECTS, 0u);
    set_ram8(g, WRAM_FREEZE_SMALL_OBJECTS, 0u);
    set_ram8(g, WRAM_FREEZE_CAMERA, 0u);
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) & 0x7Fu);
    player_resume(g);
}

ROUTINE(sub_tank_remove) {
    set_ram8(g, WRAM_PAUSE_OFF, 0u);
    remove_object(g);
}

ROUTINE(sub_tank_set_pickup_box) {
    if (obj8(g, OBJ_WEAKNESS) == 0u) {
        set_obj16(g, OBJ_HITBOX, (uint16_t)SUB_TANK_SET_PICKUP_BOX_DATA);
    } else {
        set_obj16(g, OBJ_HITBOX, (uint16_t)ITEM_SET_PICKUP_BOX_DATA_3);
    }
    g->y = (uint8_t)g->y;
}
