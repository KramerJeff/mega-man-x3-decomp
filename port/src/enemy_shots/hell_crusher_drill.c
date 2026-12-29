#include "helpers.h"

ROUTINE(update_hell_crusher_drill) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: hell_crusher_drill_start(g); break;
    case 2u: hell_crusher_drill_run(g); break;
    case 4u: hell_crusher_drill_remove(g); break;
    case 6u: hell_crusher_drill_caught(g); break;
    case 8u: hell_crusher_drill_resume(g); break;
    case 0x0Au: hell_crusher_drill_stunned(g); break;
    default: break;
    }
}

ROUTINE(hell_crusher_drill_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            hell_crusher_drill_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(hell_crusher_drill_resume) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    hell_crusher_drill_run(g);
}

ROUTINE(hell_crusher_drill_stunned) {
    run_enemy_stun(g);
}

ROUTINE(hell_crusher_drill_start) {
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: hell_crusher_arm_drill_start(g); break;
    case 2u: hell_crusher_roof_drill_start(g); break;
    default: break;
    }
    draw_on_screen(g);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_DAMAGE, 3u);
    set_obj8(g, OBJ_HEALTH, 1u);
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x40u);
    set_obj8(g, OBJ_WEAKNESS, 0x0Du);
}

ROUTINE(hell_crusher_arm_drill_start) {
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj16(g, 0x34u, obj16(g, OBJ_X));
    set_obj16(g, OBJ_X_SPEED, 0xFD80u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)HELL_CRUSHER_ARM_DRILL_START_DATA);
    set_obj8(g, 0x37u, 0u);
    g->a = (high_byte((uint16_t)HELL_CRUSHER_ARM_DRILL_START_DATA) << 8) | 0x0Cu;
    set_anim(g);
}

ROUTINE(hell_crusher_roof_drill_start) {
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj16(g, 0x34u, obj16(g, OBJ_Y));
    set_obj16(g, OBJ_Y_SPEED, 0x0280u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)HELL_CRUSHER_ROOF_DRILL_START_DATA);
    set_obj8(g, 0x37u, 0u);
    g->a = (high_byte((uint16_t)HELL_CRUSHER_ROOF_DRILL_START_DATA) << 8) | 0x0Du;
    set_anim(g);
}

ROUTINE(hell_crusher_drill_run) {
    uint16_t second = g->y;
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    draw_on_screen(g);
    uint16_t index = 0u;
    if (near8(g, obj16(g, 0x3Eu)) != 0u) {
        if (near8(g, obj16(g, 0x3Eu) + 0x3Bu) != 2u) {
            g->y = (uint8_t)second;
            switch (obj8(g, OBJ_SUB_STATE)) {
            case 0u: hell_crusher_arm_drill_run(g); break;
            case 2u: hell_crusher_roof_drill_run(g); break;
            default: break;
            }
            take_shot_hits(g);
            hurt_player_on_touch(g);
            index = g->y;
        } else if (near8(g, obj16(g, 0x3Eu) + OBJ_STEP) != 4u) {
            index = second;
        } else {
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 4u);
            index = second;
        }
        g->y = (uint8_t)index;
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    index = second;
    g->y = (uint8_t)index;
}

ROUTINE(hell_crusher_arm_drill_run) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: hell_crusher_arm_drill_reach_out(g); break;
    case 2u: hell_crusher_arm_drill_wait(g); break;
    case 4u: hell_crusher_arm_drill_pull_back(g); break;
    default: break;
    }
}

ROUTINE(hell_crusher_arm_drill_reach_out) {
    uint16_t second = g->y;
    move_object_x(g);
    hell_crusher_arm_drill_check_reach(g);
    uint8_t index = 0u;
    if (!g->z) {
        uint8_t index_2 = 0u;
        if (((uint16_t)((obj16(g, 0x34u) - obj16(g, OBJ_X)) - rom16(g, HELL_CRUSHER_ARM_DRILL_REACH_OUT_DATA + (uint8_t)(obj8(g, 0x37u) << 1))) & 0x8000u) != 0u) {
            index_2 = second;
        } else {
            hell_crusher_arm_drill_spawn_segment(g);
            if (!g->z) {
                index = (uint8_t)g->y;
                set_obj8(g, 0x36u, 0x3Cu);
                set_obj8(g, OBJ_STEP, 2u);
                g->y = index;
                return;
            }
            add_obj8(g, 0x37u, 1);
            index_2 = (uint8_t)g->y;
        }
        g->y = index_2;
        return;
    }
    index = second;
    set_obj8(g, 0x36u, 0x3Cu);
    set_obj8(g, OBJ_STEP, 2u);
    g->y = index;
}

ROUTINE(hell_crusher_arm_drill_wait) {
    add_obj8(g, 0x36u, -1);
    if (obj8(g, 0x36u) == 0u) {
        set_obj16(g, OBJ_X_SPEED, 0x0100u);
        set_obj8(g, OBJ_STEP, 4u);
    }
}

ROUTINE(hell_crusher_arm_drill_pull_back) {
    move_object_x(g);
    if (((uint16_t)(obj16(g, OBJ_X) - obj16(g, 0x34u)) & 0x8000u) != 0u) {
        if (((uint16_t)((obj16(g, 0x34u) - obj16(g, OBJ_X)) - rom16(g, HELL_CRUSHER_ARM_DRILL_REACH_OUT_DATA + (uint8_t)(obj8(g, 0x37u) << 1))) & 0x8000u) == 0u) {
            return;
        }
    } else {
        set_obj8(g, OBJ_X, obj8(g, 0x34u));
        set_ram8(g, 0x1CD91u, 2u);
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj8(g, OBJ_STEP, 0u);
        set_ram8(g, 0x1CDC0u, 0u);
        set_ram8(g, 0x1CDC1u, 0u);
    }
    set_ram8(g, 0x1CDA0u + (uint8_t)(obj8(g, 0x37u) + 0x10u), 1u);
    add_obj8(g, 0x37u, -1);
}

ROUTINE(hell_crusher_roof_drill_run) {
    draw_on_screen(g);
    switch (obj8(g, OBJ_STEP)) {
    case 0u: hell_crusher_roof_drill_rise(g); break;
    case 2u: hell_crusher_roof_drill_hold(g); break;
    case 4u: hell_crusher_roof_drill_pull_back(g); break;
    default: break;
    }
}

ROUTINE(hell_crusher_roof_drill_rise) {
    move_object_y(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 8u) != 0u) {
        set_obj8(g, OBJ_STEP, 2u);
        set_ram8(g, 0x1CD91u, 2u);
        set_a8(g, 0x3Cu);
        start_shake_x(g);
        return;
    }
    uint8_t index = 0u;
    if (((uint16_t)(obj16(g, OBJ_Y) - rom16(g, HELL_CRUSHER_ROOF_DRILL_RISE_DATA + (uint8_t)(obj8(g, 0x37u) << 1))) & 0x8000u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        hell_crusher_roof_drill_spawn_segment(g);
        if (!g->z) {
            set_near8(g, obj16(g, 0x3Eu) + 0x35u, 0x0Au);
            set_obj16(g, OBJ_Y_SPEED, 0xFF00u);
            set_obj8(g, OBJ_STEP, 4u);
            g->y = (uint8_t)g->y;
            return;
        }
        add_obj8(g, 0x37u, 1);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(hell_crusher_roof_drill_hold) {
    if (near8(g, obj16(g, 0x3Eu) + 0x35u) == 0x0Au) {
        set_obj16(g, OBJ_Y_SPEED, 0xFF00u);
        set_obj8(g, OBJ_STEP, 4u);
    }
    g->y = (uint8_t)g->y;
}

ROUTINE(hell_crusher_roof_drill_pull_back) {
    move_object_y(g);
    if (((uint16_t)(obj16(g, OBJ_Y) - obj16(g, 0x34u)) & 0x8000u) != 0u) {
        if (((uint16_t)(obj16(g, OBJ_Y) - rom16(g, HELL_CRUSHER_ROOF_DRILL_RISE_DATA + (uint8_t)(obj8(g, 0x37u) << 1))) & 0x8000u) != 0u) {
            return;
        }
    } else {
        set_ram8(g, 0x1CD91u, 4u);
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_ram8(g, 0x1CDC2u, 0u);
        set_ram8(g, 0x1CDC3u, 0u);
    }
    set_ram8(g, 0x1CDA0u + obj8(g, 0x37u), 1u);
    add_obj8(g, 0x37u, -1);
}

ROUTINE(hell_crusher_drill_remove) {
    remove_enemy(g);
}

ROUTINE(hell_crusher_arm_drill_check_reach) {
    if ((uint16_t)(near16(g, obj16(g, 0x3Eu) + OBJ_X) - obj16(g, OBJ_X)) >= 0x0058u) {
        g->y = (uint8_t)g->y;
        g->z = true;
        return;
    }
    g->y = (uint8_t)g->y;
    g->z = false;
}

ROUTINE(hell_crusher_roof_drill_spawn_segment) {
    uint16_t second = g->y;
    find_effect_slot(g);
    uint16_t slot = g->x;
    bool flag = false;
    uint16_t index = 0u;
    if (!g->z) {
        index = second;
        flag = g->z;
    } else {
        hell_crusher_drill_init_segment(g);
        set_near8(g, slot + OBJ_LAYER, 8u);
        set_near8(g, slot + OBJ_ATTR, 0x29u);
        set_near8(g, slot + OBJ_STEP, 0x0Au);
        set_near8(g, slot + OBJ_SUB_STATE, obj8(g, 0x37u));
        uint8_t value = obj8(g, 0x37u) << 1;
        set_near16(g, slot + OBJ_Y, rom16(g, HELL_CRUSHER_ROOF_DRILL_RISE_DATA + value));
        set_ram8(g, 0x1CDA0u + obj8(g, 0x37u), 0u);
        index = value;
        flag = true;
    }
    g->y = (uint8_t)index;
    g->z = flag;
}

ROUTINE(hell_crusher_arm_drill_spawn_segment) {
    uint16_t second = g->y;
    find_effect_slot(g);
    uint16_t slot = g->x;
    bool flag = false;
    uint16_t index = 0u;
    if (!g->z) {
        index = second;
        flag = g->z;
    } else {
        hell_crusher_drill_init_segment(g);
        set_near8(g, slot + OBJ_LAYER, 2u);
        set_near8(g, slot + OBJ_STEP, 0x0Bu);
        set_near8(g, slot + OBJ_SUB_STATE, obj8(g, 0x37u) + 0x10u);
        set_near8(g, slot + OBJ_ATTR, 0x39u);
        uint8_t value = obj8(g, 0x37u) << 1;
        set_near16(g, slot + OBJ_X, (obj16(g, 0x34u) - rom16(g, HELL_CRUSHER_ARM_DRILL_REACH_OUT_DATA + value)) + 5u);
        set_ram8(g, 0x1CDA0u + (uint8_t)(obj8(g, 0x37u) + 0x10u), 0u);
        index = value;
        flag = true;
    }
    g->y = (uint8_t)index;
    g->z = flag;
}

ROUTINE(hell_crusher_drill_init_segment) {
    set_near8(g, g->x, near8(g, g->x) + 1u);
    set_near8(g, g->x + OBJ_TYPE, 0x35u);
    set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
    set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    set_near16(g, g->x + OBJ_X_SPEED, g->dp);
}
