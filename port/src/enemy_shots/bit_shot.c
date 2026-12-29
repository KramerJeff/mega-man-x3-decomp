#include "helpers.h"
#include "enemy_shots/cx4.h"

#define PARENT 0x38u

ROUTINE(update_bit_shot) {
    switch (obj8(g, 0x37u)) {
    case 0u: bit_grab_ring(g); break;
    case 2u: bit_sword(g); break;
    case 4u: bit_homing_ring(g); break;
    default: break;
    }
}

ROUTINE(bit_grab_ring) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: bit_grab_ring_start(g); break;
    case 2u:
    case 6u:
    case 8u:
    case 0x0Au: bit_grab_ring_run(g); break;
    case 4u: bit_shot_remove(g); break;
    default: break;
    }
}

ROUTINE(bit_grab_ring_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_DAMAGE, 0u);
    set_obj8(g, OBJ_HEALTH, 0x10u);
    set_obj16(g, OBJ_Y, near16(g, obj16(g, 0x38u) + OBJ_Y) - 0x0018u);
    uint16_t index = 0u;
    uint16_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value = 0xFE00u;
        index = 0u;
    } else {
        value = 0x0200u;
        index = 2u;
    }
    set_obj16(g, OBJ_X_SPEED, value);
    set_obj16(g, OBJ_X, near16(g, obj16(g, 0x38u) + OBJ_X) + rom16(g, BIT_GRAB_RING_START_DATA_2 + index));
    set_obj16(g, OBJ_HITBOX, (uint16_t)BIT_GRAB_RING_START_DATA);
    set_obj16(g, OBJ_Y_SPEED, 0xFE00u);
    g->a = 0xFE0Bu;
    set_anim(g);
}

ROUTINE(bit_grab_ring_run) {
    set_obj8(g, 0x34u, near8(g, obj16(g, 0x38u) + 0x3Bu));
    if (near8(g, obj16(g, 0x38u) + OBJ_STATE) != 4u) {
        if ((obj8(g, 0x34u) & 1u) != 0u) {
            set_obj8(g, OBJ_STEP, 0x0Au);
        }
    } else {
        set_obj8(g, OBJ_STEP, 0x0Au);
    }
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_STEP)) {
    case 0u: bit_grab_ring_form(g); break;
    case 2u: bit_grab_ring_fly_to_wall(g); break;
    case 4u: bit_grab_ring_sink_to_floor(g); break;
    case 6u: bit_grab_ring_sweep_floor(g); break;
    case 8u: bit_grab_ring_hold_player(g); break;
    case 0x0Au: bit_grab_ring_end(g); break;
    default: break;
    }
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(bit_grab_ring_form) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, OBJ_STEP, 2u);
    }
}

ROUTINE(bit_grab_ring_fly_to_wall) {
    move_object_x(g);
    hurt_player_on_touch(g);
    if (!g->z && ram8(g, 0x1CD91u) == 0u) {
        bit_grab_ring_catch_player(g);
        return;
    }
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) != 0u) {
        set_obj8(g, OBJ_STEP, 4u);
        set_obj8(g, 0x3Au, 0u);
    }
}

ROUTINE(bit_grab_ring_sink_to_floor) {
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        move_object_y(g);
        return;
    }
    set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
    set_obj8(g, OBJ_STEP, 6u);
    set_obj8(g, 0x3Eu, 1u);
}

ROUTINE(bit_grab_ring_sweep_floor) {
    uint16_t second = g->y;
    move_object_x(g);
    uint8_t index = 0u;
    if (obj8(g, 0x3Au) == 0u) {
        if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x74u) {
            index = second;
        } else if (ram8(g, WRAM_PLAYER_BLINK_TIMER) != 0u) {
            index = second;
        } else {
            hurt_player_on_touch(g);
            if (g->z) {
                index = (uint8_t)g->y;
            } else {
                if (ram8(g, 0x1CD91u) == 0u) {
                    bit_grab_ring_catch_player(g);
                    return;
                }
                index = (uint8_t)g->y;
            }
        }
    } else {
        add_obj8(g, 0x3Au, -1);
        index = second;
    }
    g->y = index;
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) != 0u) {
        set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
        add_obj8(g, 0x3Eu, -1);
        if ((obj8(g, 0x3Eu) & 0x80u) != 0u) {
            set_obj8(g, OBJ_STEP, 0x0Au);
        }
    }
}

ROUTINE(bit_grab_ring_catch_player) {
    set_obj8(g, OBJ_STEP, 8u);
    set_obj8(g, 0x36u, 0x1Eu);
    set_obj8(g, 0x3Du, 0u);
    set_ram8(g, 0x1CD91u, 1u);
    player_enter_door(g);
    set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_PLAYER_Y));
    set_obj16(g, OBJ_Y_SPEED, 4u);
    set_obj16(g, OBJ_Y_ACCEL, 0u);
}

ROUTINE(bit_grab_ring_hold_player) {
    if (ram8(g, WRAM_PLAYER_SUB_STATE) != 0x1Eu) {
        set_obj8(g, OBJ_STATE, 4u);
        set_ram8(g, 0x1CD91u, 0u);
    } else {
        bit_grab_ring_check_struggle(g);
        if (!g->c) {
            g->y = 0x000Au;
            check_player_near_y(g);
            if (g->c) {
                set_obj16(g, OBJ_Y_SPEED, 0u - obj16(g, OBJ_Y_SPEED));
            }
            set_obj16(g, OBJ_Y_ACCEL, obj16(g, OBJ_Y_SPEED) + obj16(g, OBJ_Y_ACCEL));
            set_obj16(g, OBJ_Y, obj16(g, OBJ_Y_ACCEL) + ram16(g, WRAM_PLAYER_Y));
            return;
        }
        set_obj8(g, OBJ_STATE, 4u);
        set_ram8(g, 0x1CD91u, 0u);
        if (ram8(g, WRAM_SCENE_VARS + 1u) != 4u) {
            player_end_scene_wait(g);
        }
    }
}

ROUTINE(bit_grab_ring_check_struggle) {
    if ((ram8(g, WRAM_PAD1_PRESSED) | ram8(g, WRAM_PAD1_PRESSED + 1u)) != 0u) {
        add_obj8(g, 0x3Du, 1);
    }
    add_obj8(g, 0x36u, -1);
    if (obj8(g, 0x36u) == 0u) {
        if ((int8_t)(obj8(g, 0x3Du) - 6u) >= 0) {
            g->c = true;
            return;
        }
        set_obj8(g, 0x36u, 0x1Eu);
        set_obj8(g, 0x3Du, 0u);
    }
    g->c = false;
}

ROUTINE(bit_grab_ring_end) {
    if (ram8(g, 0x1CD91u) != 0u && ram8(g, WRAM_SCENE_VARS + 1u) != 4u) {
        set_ram8(g, 0x1CD91u, 0u);
        player_end_scene_wait(g);
    }
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(bit_shot_remove) {
    remove_enemy(g);
}

ROUTINE(bit_sword) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: bit_sword_start(g); break;
    case 2u:
    case 6u:
    case 8u:
    case 0x0Au: bit_sword_run(g); break;
    case 4u: bit_shot_remove(g); break;
    default: break;
    }
}

ROUTINE(bit_sword_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_DAMAGE, 3u);
    set_obj8(g, OBJ_HEALTH, 3u);
    set_obj8(g, OBJ_WEAKNESS, 0x0Du);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)BIT_SWORD_START_DATA);
    g->a = (high_byte((uint16_t)BIT_SWORD_START_DATA) << 8) | 0x0Du;
    set_anim(g);
}

ROUTINE(bit_sword_run) {
    if (ram8(g, WRAM_SCENE_VARS + 1u) == 4u) {
        set_obj8(g, OBJ_STATE, ram8(g, WRAM_SCENE_VARS + 1u));
        return;
    }
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u:
    case 2u: bit_sword_cut(g); break;
    default: break;
    }
    take_shot_hits(g);
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(bit_sword_cut) {
    bit_shot_follow_bit(g);
    if ((int8_t)(ram8(g, WRAM_SCENE_VARS + 3u) - 6u) >= 0) {
        set_obj8(g, OBJ_STATE, 4u);
    }
    hurt_player_on_touch(g);
}

ROUTINE(bit_homing_ring) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: bit_homing_ring_start(g); break;
    case 2u:
    case 6u:
    case 8u:
    case 0x0Au: bit_homing_ring_run(g); break;
    case 4u: bit_shot_remove(g); break;
    default: break;
    }
}

ROUTINE(bit_homing_ring_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, OBJ_HEALTH, 4u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_ram8(g, 0x1CD91u, 0u);
    set_obj16(g, OBJ_Y, near16(g, obj16(g, 0x38u) + OBJ_Y) - 0x0018u);
    uint16_t index = 0u;
    uint16_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        set_obj16(g, 0x3Cu, 0x0018u);
        value = 0xFE00u;
        index = 0u;
    } else {
        set_obj16(g, 0x3Cu, 8u);
        value = 0x0200u;
        index = 2u;
    }
    set_obj16(g, OBJ_X_SPEED, value);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_X, near16(g, obj16(g, 0x38u) + OBJ_X) + rom16(g, BIT_GRAB_RING_START_DATA_2 + index));
    set_obj16(g, OBJ_HITBOX, (uint16_t)BIT_HOMING_RING_START_DATA);
    set_obj8(g, 0x3Au, 0x14u);
    g->a = (high_byte((uint16_t)BIT_HOMING_RING_START_DATA) << 8) | 8u;
    set_anim(g);
}

ROUTINE(bit_homing_ring_run) {
    if (ram8(g, WRAM_SCENE_VARS + 1u) == 4u) {
        set_obj8(g, OBJ_STATE, ram8(g, WRAM_SCENE_VARS + 1u));
        return;
    }
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: bit_homing_ring_fly_straight(g); break;
    case 2u: bit_homing_ring_chase(g); break;
    default: break;
    }
    draw_on_screen(g);
    hurt_player_on_touch(g);
    step_anim(g);
}

ROUTINE(bit_homing_ring_fly_straight) {
    add_obj8(g, 0x3Au, -1);
    if (obj8(g, 0x3Au) == 0u) {
        set_obj8(g, 0x3Au, 4u);
        set_obj8(g, 0x36u, 0x1Eu);
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
}

ROUTINE(bit_homing_ring_chase) {
    uint16_t second_2 = g->y;
    move_object(g);
    uint8_t index = 0u;
    if ((ram8(g, WRAM_FRAME_COUNTER) & 3u) != 0u) {
        index = second_2;
    } else {
        bit_homing_ring_spawn_trail(g);
        index = (uint8_t)g->y;
    }
    uint8_t index_2 = 0u;
    uint8_t index_3 = 0u;
    if (obj8(g, 0x36u) != 0u) {
        add_obj8(g, 0x3Au, -1);
        if (obj8(g, 0x3Au) != 0u) {
            index_3 = index;
        } else {
            add_obj8(g, 0x36u, -1);
            set_obj8(g, 0x3Au, 4u);
            direction_to_player(g);
            uint16_t second = g->y;
            if ((uint8_t)g->a != obj8(g, 0x3Cu)) {
                set_ram8(g, 0u, (uint8_t)g->a);
                set_ram8(g, 2u, obj8(g, 0x3Cu));
                turn_toward_direction(g);
                set_obj8(g, 0x3Cu, (uint8_t)g->a);
                set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)((uint8_t)g->a << 2)));
                set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)((uint8_t)g->a << 2)));
                index_3 = second;
            } else {
                set_obj8(g, 0x3Au, 0x10u);
                index_2 = (uint8_t)g->y;
                set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)(obj8(g, 0x3Cu) << 2)) << 1);
                set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)(obj8(g, 0x3Cu) << 2)) << 1);
                index_3 = index_2;
            }
        }
        if (obj8(g, OBJ_VISIBLE) == 0u) {
            set_obj8(g, OBJ_STATE, 4u);
        }
        g->y = index_3;
        return;
    }
    index_2 = index;
    set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)(obj8(g, 0x3Cu) << 2)) << 1);
    set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)(obj8(g, 0x3Cu) << 2)) << 1);
    index_3 = index_2;
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
    g->y = index_3;
}

ROUTINE(bit_shot_follow_bit) {
    uint16_t parent = obj16(g, PARENT);
    set_obj16(g, OBJ_X, ram16(g, (uint16_t)(parent + OBJ_X)));
    g->a = ram16(g, (uint16_t)(parent + OBJ_Y));
    set_obj16(g, OBJ_Y, g->a);
    g->x = parent & 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(bit_homing_ring_spawn_trail) {
    find_effect_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x10u);
        set_near8(g, g->x + OBJ_STATE, 1u);
        set_near8(g, g->x + OBJ_TILE_BASE, 0u);
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        uint16_t own_page = g->dp;
        g->dp = g->x;
        g->a = (high_byte(g->x) << 8) | 0x0Au;
        set_anim(g);
        g->dp = own_page;
    }
}
