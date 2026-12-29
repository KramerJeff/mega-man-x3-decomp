#include "helpers.h"

ROUTINE(update_ride_armour_item) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: ride_armour_item_start(g); break;
    case 2u: ride_armour_item_run(g); break;
    case 4u: ride_armour_item_remove(g); break;
    default: break;
    }
}

ROUTINE(ride_armour_item_start) {
    if ((ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS) & obj8(g, OBJ_PARAM)) != 0u) {
        remove_object(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, 0x1823Bu));
    set_ram8(g, 0u, rom8(g, HEART_TANK_START_LOOK + ram8(g, WRAM_STAGE)));
    set_obj8(g, OBJ_ATTR, ram8(g, 0x1833Bu) | ram8(g, 0u));
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, obj8(g, OBJ_ATTR));
    set_obj16(g, OBJ_HITBOX, (uint16_t)RIDE_ARMOUR_ITEM_START_DATA);
    draw_on_screen(g);
    set_obj8(g, OBJ_SPRITE_SET, 0x3Eu);
    uint8_t value = 0u;
    if (obj8(g, OBJ_PARAM) == 1u) {
        value = 0u;
    } else if (obj8(g, OBJ_PARAM) == 2u) {
        value = 5u;
    } else if (obj8(g, OBJ_PARAM) == 4u) {
        value = 6u;
    } else {
        value = 7u;
    }
    start_anim(g, value);
}

ROUTINE(ride_armour_item_run) {
    check_far_off_screen(g);
    if (g->c) {
        remove_and_respawn(g);
        return;
    }
    ride_armour_item_set_pickup_box(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: ride_armour_item_pop_up(g); break;
    case 2u: ride_armour_item_fall(g); break;
    case 4u: ride_armour_item_rest(g); break;
    case 6u: ride_armour_item_collect(g); break;
    default: break;
    }
}

ROUTINE(ride_armour_item_pop_up) {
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
            check_player_takes_item(g);
            if (!g->z) {
                set_obj8(g, OBJ_SUB_STATE, 6u);
                set_obj8(g, OBJ_STEP, 0u);
                set_ram8(g, WRAM_PAUSE_OFF, 6u);
                ride_armour_item_collect(g);
            }
            return;
        }
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
}

ROUTINE(ride_armour_item_fall) {
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
    move_brake_both(g);
    if ((int16_t)(obj16(g, OBJ_Y_SPEED) - 0xFB00u) < 0) {
        set_obj16(g, OBJ_Y_SPEED, 0xFB00u);
    }
    draw_on_screen(g);
    item_collide_terrain(g);
    check_player_takes_item(g);
    if (!g->z) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
        set_obj8(g, OBJ_STEP, 0u);
        set_ram8(g, WRAM_PAUSE_OFF, 6u);
        ride_armour_item_collect(g);
    }
    step_anim(g);
}

ROUTINE(ride_armour_item_rest) {
    item_collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj8(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        return;
    }
    draw_on_screen(g);
    check_player_takes_item(g);
    if (!g->z) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
        set_obj8(g, OBJ_STEP, 0u);
        set_ram8(g, WRAM_PAUSE_OFF, 6u);
        ride_armour_item_collect(g);
    }
    step_anim(g);
}

ROUTINE(ride_armour_item_collect) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: ride_armour_item_collect_begin(g); break;
    case 2u: ride_armour_item_collect_wait(g); break;
    case 4u: ride_armour_item_collect_end(g); break;
    default: break;
    }
}

ROUTINE(ride_armour_item_collect_begin) {
    set_ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS, ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS) | obj8(g, OBJ_PARAM));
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
    play_sound_centred(g, 0x19u);
    set_obj8(g, OBJ_DAMAGE, 0x10u);
}

ROUTINE(ride_armour_item_collect_wait) {
    add_obj8(g, OBJ_DAMAGE, -1);
    if (obj8(g, OBJ_DAMAGE) == 0u) {
        set_obj8(g, OBJ_STEP, 4u);
    }
}

ROUTINE(ride_armour_item_collect_end) {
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

ROUTINE(ride_armour_item_remove) {
    set_ram8(g, WRAM_PAUSE_OFF, 0u);
    remove_object(g);
}

ROUTINE(ride_armour_item_set_pickup_box) {
    if (obj8(g, OBJ_WEAKNESS) == 0u) {
        set_obj16(g, OBJ_HITBOX, (uint16_t)RIDE_ARMOUR_ITEM_START_DATA);
    } else {
        set_obj16(g, OBJ_HITBOX, (uint16_t)ITEM_SET_PICKUP_BOX_DATA_3);
    }
    g->y = (uint8_t)g->y;
}
