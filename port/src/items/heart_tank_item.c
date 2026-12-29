#include "helpers.h"

ROUTINE(update_heart_tank_item) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: heart_tank_start(g); break;
    case 2u: heart_tank_run(g); break;
    case 4u: heart_tank_remove(g); break;
    default: break;
    }
}

ROUTINE(heart_tank_start) {
    if ((ram8(g, WRAM_HEART_TANKS) & obj8(g, OBJ_PARAM)) != 0u) {
        remove_object(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, 0x18236u));
    set_ram8(g, 0u, rom8(g, HEART_TANK_START_LOOK + ram8(g, WRAM_STAGE)));
    set_obj8(g, OBJ_ATTR, ram8(g, 0x18336u) | ram8(g, 0u));
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, obj8(g, OBJ_ATTR));
    set_obj16(g, OBJ_HITBOX, (uint16_t)HEART_TANK_START_DATA);
    draw_on_screen(g);
    set_obj8(g, OBJ_SPRITE_SET, 0x38u);
    start_anim(g, 0u);
}

ROUTINE(heart_tank_run) {
    check_far_off_screen(g);
    if (g->c) {
        remove_and_respawn(g);
        return;
    }
    heart_tank_set_pickup_box(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: heart_tank_pop_up(g); break;
    case 2u: heart_tank_fall(g); break;
    case 4u: heart_tank_rest(g); break;
    case 6u: heart_tank_collect(g); break;
    default: break;
    }
}

ROUTINE(heart_tank_pop_up) {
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
            if (g->z) {
                return;
            }
            set_obj8(g, OBJ_SUB_STATE, 6u);
            set_obj8(g, OBJ_STEP, 0u);
            set_ram8(g, WRAM_PAUSE_OFF, 6u);
            heart_tank_collect(g);
            return;
        }
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
}

ROUTINE(heart_tank_fall) {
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
    check_player_takes_item_unless_zero(g);
    if (g->z) {
        step_anim(g);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_obj8(g, OBJ_STEP, 0u);
    set_ram8(g, WRAM_PAUSE_OFF, 6u);
    heart_tank_collect(g);
}

ROUTINE(heart_tank_rest) {
    item_collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj8(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        return;
    }
    draw_on_screen(g);
    check_player_takes_item_unless_zero(g);
    if (g->z) {
        step_anim(g);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_obj8(g, OBJ_STEP, 0u);
    set_ram8(g, WRAM_PAUSE_OFF, 6u);
    heart_tank_collect(g);
}

ROUTINE(heart_tank_collect) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: heart_tank_collect_begin(g); break;
    case 2u: heart_tank_collect_wait(g); break;
    case 4u: heart_tank_grow_health(g); break;
    case 6u: heart_tank_collect_end(g); break;
    default: break;
    }
}

ROUTINE(heart_tank_collect_begin) {
    if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0u) {
        set_ram8(g, WRAM_HEART_TANKS, ram8(g, WRAM_HEART_TANKS) | obj8(g, OBJ_PARAM));
        if (ram8(g, WRAM_MAX_HEALTH) < 0x20u) {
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
            set_obj8(g, OBJ_DAMAGE, 4u);
            player_hold_for_scene(g);
            set_obj8(g, OBJ_HEALTH, 0x50u);
            play_sound_centred(g, 0x19u);
            return;
        }
    }
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(heart_tank_collect_wait) {
    add_obj8(g, OBJ_HEALTH, -1);
    if (obj8(g, OBJ_HEALTH) == 0u) {
        set_obj8(g, OBJ_STEP, 4u);
        set_obj8(g, OBJ_HEALTH, 2u);
    }
}

ROUTINE(heart_tank_grow_health) {
    uint16_t second = g->y;
    uint8_t index = 0u;
    if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0u) {
        add_obj8(g, OBJ_DAMAGE, -1);
        if (obj8(g, OBJ_DAMAGE) == 0u) {
            set_obj8(g, OBJ_DAMAGE, 4u);
            uint8_t value = 0u;
            if ((uint8_t)(ram8(g, WRAM_MAX_HEALTH) + 1u) < 0x20u) {
                value = ram8(g, WRAM_MAX_HEALTH) + 1u;
            } else {
                set_obj8(g, OBJ_STEP, 6u);
                value = 0x20u;
            }
            set_ram8(g, WRAM_MAX_HEALTH, value);
            add_ram8(g, WRAM_PLAYER_HEALTH, 1);
            set_ram8(g, WRAM_PLAYER_HEALTH, ram8(g, WRAM_PLAYER_HEALTH) | 0x80u);
            play_sound_centred(g, 0x15u);
            add_obj8(g, OBJ_HEALTH, -1);
            if (obj8(g, OBJ_HEALTH) == 0u) {
                set_obj8(g, OBJ_STEP, 6u);
            }
        }
        index = 0x18u;
        do {
            reg_write8(g, 0x6003u + index, reg_read8(g, 0x6003u + index) ^ 4u);
            index = index - 4u;
        } while ((index & 0x80u) == 0u);
        g->y = second;
        return;
    }
    set_obj8(g, OBJ_STEP, 6u);
    index = 0x18u;
    do {
        reg_write8(g, 0x6003u + index, reg_read8(g, 0x6003u + index) ^ 4u);
        index = index - 4u;
    } while ((index & 0x80u) == 0u);
    g->y = second;
}

ROUTINE(heart_tank_collect_end) {
    uint16_t second = g->y;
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
    uint8_t index = 0x18u;
    do {
        reg_write8(g, 0x6003u + index, 0x34u);
        index = index - 4u;
    } while ((index & 0x80u) == 0u);
    g->y = second;
}

ROUTINE(heart_tank_remove) {
    set_ram8(g, WRAM_PAUSE_OFF, 0u);
    remove_object(g);
}

ROUTINE(heart_tank_set_pickup_box) {
    if (obj8(g, OBJ_WEAKNESS) == 0u) {
        set_obj16(g, OBJ_HITBOX, (uint16_t)HEART_TANK_START_DATA);
    } else {
        set_obj16(g, OBJ_HITBOX, (uint16_t)ITEM_SET_PICKUP_BOX_DATA_3);
    }
    g->y = (uint8_t)g->y;
}
