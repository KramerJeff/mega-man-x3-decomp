#include "helpers.h"

ROUTINE(update_godkarmachine_part) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: godkarmachine_part_start(g); break;
    case 2u: godkarmachine_part_run(g); break;
    case 4u: godkarmachine_part_remove(g); break;
    case 6u: godkarmachine_part_caught(g); break;
    case 8u: godkarmachine_part_resume(g); break;
    case 0x0Au: godkarmachine_part_stunned(g); break;
    default: break;
    }
}

ROUTINE(godkarmachine_part_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: godkarmachine_part_start_body(g); break;
    case 2u: godkarmachine_part_start_grab_hand(g); break;
    case 4u: godkarmachine_part_start_punch_hand(g); break;
    case 6u: godkarmachine_part_start_carry(g); break;
    default: break;
    }
}

ROUTINE(godkarmachine_part_start_body) {
    set_obj8(g, OBJ_HEALTH, 0x7Fu);
    set_obj8(g, OBJ_DAMAGE, 8u);
    set_obj8(g, OBJ_HITBOX, 0x1Du);
    set_obj8(g, OBJ_HITBOX + 1u, 0xEAu);
    set_obj8(g, OBJ_LAYER, 0x0Cu);
    start_anim(g, 0u);
}

ROUTINE(godkarmachine_part_start_grab_hand) {
    set_obj8(g, OBJ_HEALTH, 0x7Fu);
    set_obj8(g, OBJ_WEAKNESS, 1u);
    set_obj8(g, OBJ_DAMAGE, 6u);
    set_ram8(g, 0x1CD91u, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)GODKARMACHINE_PART_START_GRAB_HAND_DATA);
    set_obj16(g, OBJ_X_SPEED, 0xFFC0u);
    set_obj16(g, OBJ_X, obj16(g, OBJ_X) - 0x0010u);
    add_obj16(g, OBJ_Y, 3);
    set_obj8(g, 0x38u, 0x28u);
    set_obj8(g, 0x39u, 0u);
    set_obj8(g, OBJ_LAYER, 2u);
    g->a = (high_byte(obj16(g, OBJ_Y)) << 8) | 0x0Fu;
    set_anim(g);
}

ROUTINE(godkarmachine_part_start_punch_hand) {
    set_obj8(g, OBJ_HEALTH, 0x7Fu);
    set_obj8(g, OBJ_WEAKNESS, 1u);
    set_obj8(g, OBJ_DAMAGE, 6u);
    set_obj8(g, OBJ_HITBOX, 0x21u);
    set_obj8(g, OBJ_HITBOX + 1u, 0xEAu);
    set_obj16(g, OBJ_X_SPEED, 0xFFC0u);
    set_obj16(g, OBJ_X, obj16(g, OBJ_X) - 0x001Cu);
    add_obj16(g, OBJ_Y, 5);
    set_obj8(g, 0x38u, 0x40u);
    set_obj8(g, OBJ_LAYER, 4u);
    g->a = (high_byte(obj16(g, OBJ_Y)) << 8) | 0x15u;
    set_anim(g);
}

ROUTINE(godkarmachine_part_start_carry) {
    set_obj8(g, OBJ_WEAKNESS, 1u);
    set_obj8(g, OBJ_DAMAGE, 1u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)GODKARMACHINE_PART_START_CARRY_DATA);
    set_obj16(g, OBJ_X_SPEED, 0xFC00u);
    set_obj8(g, OBJ_LAYER, 0x0Cu);
    player_held_by_boss(g);
    g->a = 0xFC15u;
    set_anim(g);
}

ROUTINE(godkarmachine_part_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            godkarmachine_part_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(godkarmachine_part_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    godkarmachine_part_run(g);
}

ROUTINE(godkarmachine_part_stunned) {
    run_enemy_stun_undrawn(g);
    godkarmachine_part_run(g);
}

ROUTINE(godkarmachine_part_run) {
    if (ram8(g, WRAM_SCENE_VARS + 1u) == 4u) {
        set_obj8(g, OBJ_STATE, ram8(g, WRAM_SCENE_VARS + 1u));
        return;
    }
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: godkarmachine_part_body(g); break;
    case 2u: godkarmachine_part_grab_hand(g); break;
    case 4u: godkarmachine_part_punch_hand(g); break;
    case 6u: godkarmachine_part_carry(g); break;
    default: break;
    }
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(godkarmachine_part_body) {
    set_obj8(g, OBJ_CONTACT, 0x50u);
    set_obj8(g, OBJ_X, near8(g, obj16(g, 0x3Eu) + OBJ_X));
    set_obj8(g, OBJ_Y, near8(g, obj16(g, 0x3Eu) + OBJ_Y));
    g->y = (uint8_t)g->y;
    take_shot_hits(g);
    hurt_player_on_touch(g);
    push_player_out(g);
}

ROUTINE(godkarmachine_part_grab_hand) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: godkarmachine_part_grab_hand_slide_out(g); break;
    case 2u: godkarmachine_part_grab_hand_chase(g); break;
    case 4u: godkarmachine_part_grab_hand_sink(g); break;
    case 6u: godkarmachine_part_grab_hand_hit_ceiling(g); break;
    case 8u: godkarmachine_part_grab_hand_lower(g); break;
    case 0x0Au: godkarmachine_part_grab_hand_drop(g); break;
    case 0x0Cu: godkarmachine_part_grab_hand_wait_for_punch(g); break;
    case 0x0Eu: godkarmachine_part_grab_hand_return(g); break;
    default: break;
    }
}

ROUTINE(godkarmachine_part_grab_hand_slide_out) {
    move_object_x(g);
    add_obj8(g, 0x38u, -1);
    if (obj8(g, 0x38u) != 0u) {
        take_shot_hits(g);
        hurt_player_on_touch(g);
        return;
    }
    add_obj8(g, OBJ_STEP, 1);
    add_obj8(g, OBJ_STEP, 1);
    godkarmachine_part_aim_at_player(g);
    start_anim(g, 0x10u);
}

ROUTINE(godkarmachine_part_grab_hand_chase) {
    hurt_player_on_touch(g);
    uint8_t index = 0u;
    if (!g->z) {
        if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
            index = (uint8_t)g->y;
        } else {
            player_held_by_boss(g);
            set_obj16(g, OBJ_Y_SPEED, 0xFFE0u);
            set_obj16(g, OBJ_X_SPEED, 0u);
            set_obj8(g, 0x38u, 0x28u);
            g->a = 0xFF11u;
            set_anim(g);
            add_obj8(g, OBJ_STEP, 1);
            add_obj8(g, OBJ_STEP, 1);
            index = (uint8_t)g->y;
        }
    } else {
        move_object(g);
        collide_terrain(g);
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x0Cu) != 0u) {
            set_obj16(g, OBJ_X_SPEED, 0xFC00u);
            set_obj16(g, OBJ_Y_SPEED, 0u);
            index = (uint8_t)g->y;
        } else {
            if ((obj8(g, OBJ_TERRAIN_TOUCH) & 2u) != 0u) {
                set_ram8(g, 0x1CD90u, ram8(g, 0x1CD90u) | 1u);
                set_obj16(g, OBJ_X_SPEED, 0x0200u);
                set_obj8(g, OBJ_STEP, 0x0Eu);
                return;
            }
            godkarmachine_part_aim_at_player(g);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
    take_shot_hits(g);
}

ROUTINE(godkarmachine_part_grab_hand_sink) {
    godkarmachine_part_move_player(g);
    move_object_y(g);
    collide_terrain(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        add_obj8(g, 0x38u, -1);
        if (obj8(g, 0x38u) != 0u) {
            index = (uint8_t)g->y;
            g->y = index;
            return;
        }
    }
    add_obj8(g, OBJ_STEP, 1);
    add_obj8(g, OBJ_STEP, 1);
    start_anim(g, 0x12u);
    set_obj16(g, OBJ_Y_SPEED, 0x0400u);
    index = (uint8_t)g->y;
    g->y = index;
}

ROUTINE(godkarmachine_part_grab_hand_hit_ceiling) {
    uint16_t second = g->y;
    godkarmachine_part_move_player(g);
    uint8_t index = 0u;
    if (obj8(g, 0x39u) != 0u) {
        add_obj8(g, 0x38u, -1);
        if (obj8(g, 0x38u) != 0u) {
            index = second;
        } else {
            start_anim(g, 0x13u);
            set_obj8(g, 0x38u, 0x3Cu);
            add_obj8(g, OBJ_STEP, 1);
            add_obj8(g, OBJ_STEP, 1);
            set_obj16(g, OBJ_Y_SPEED, 0xFFE0u);
            index = (uint8_t)g->y;
        }
    } else {
        move_object_y(g);
        collide_terrain(g);
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 8u) == 0u) {
            index = (uint8_t)g->y;
        } else {
            set_a8(g, 0x3Cu);
            start_shake_y(g);
            damage_player(g);
            set_obj8(g, 0x38u, 0x60u);
            add_obj8(g, 0x39u, 1);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}

ROUTINE(godkarmachine_part_grab_hand_lower) {
    uint16_t second = g->y;
    godkarmachine_part_move_player(g);
    move_object_y(g);
    add_obj8(g, 0x38u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x38u) != 0u) {
        index = second;
    } else {
        start_anim(g, 0x14u);
        add_obj8(g, OBJ_STEP, 1);
        add_obj8(g, OBJ_STEP, 1);
        set_obj16(g, OBJ_Y_SPEED, 0xFC00u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(godkarmachine_part_grab_hand_drop) {
    uint16_t second = g->y;
    godkarmachine_part_move_player(g);
    move_object_y(g);
    godkarmachine_part_check_low_enough(g);
    uint8_t index = 0u;
    if (!g->z) {
        index = second;
    } else {
        start_anim(g, 0x13u);
        set_ram8(g, 0x1CD90u, ram8(g, 0x1CD90u) | 1u);
        set_ram8(g, 0x1CD91u, obj8(g, OBJ_X));
        add_obj8(g, OBJ_STEP, 1);
        add_obj8(g, OBJ_STEP, 1);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(godkarmachine_part_grab_hand_wait_for_punch) {
    uint16_t second = g->y;
    godkarmachine_part_move_player(g);
    uint8_t index = 0u;
    if (ram8(g, 0x1CD91u) != 0u) {
        index = second;
    } else {
        player_release_grab(g);
        start_anim(g, 0x0Fu);
        set_obj16(g, OBJ_X_SPEED, 0x0200u);
        set_obj16(g, OBJ_Y_SPEED, 0u);
        add_obj8(g, OBJ_STEP, 1);
        add_obj8(g, OBJ_STEP, 1);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(godkarmachine_part_grab_hand_return) {
    uint8_t index = 0u;
    if ((ram8(g, 0x1CD90u) & 3u) != 3u) {
        index = (uint8_t)g->y;
    } else {
        move_object_x(g);
        g->x = obj16(g, 0x3Eu);
        close_in_on_object(g);
        if (g->c) {
            index = (uint8_t)g->y;
        } else {
            set_ram8(g, 0x1CD90u, ram8(g, 0x1CD90u) | 0x80u);
            set_obj8(g, OBJ_STATE, 4u);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}

ROUTINE(godkarmachine_part_punch_hand) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: godkarmachine_part_punch_hand_slide_out(g); break;
    case 2u: godkarmachine_part_punch_hand_fly(g); break;
    case 4u: godkarmachine_part_punch_hand_return(g); break;
    default: break;
    }
}

ROUTINE(godkarmachine_part_punch_hand_slide_out) {
    uint16_t second = g->y;
    move_object_x(g);
    add_obj8(g, 0x38u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x38u) != 0u) {
        index = second;
    } else {
        add_obj8(g, OBJ_STEP, 1);
        add_obj8(g, OBJ_STEP, 1);
        set_obj16(g, OBJ_X_SPEED, 0xFC00u);
        set_obj16(g, OBJ_Y_SPEED, 0u);
        g->a = 0xFC16u;
        set_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(godkarmachine_part_punch_hand_fly) {
    godkarmachine_part_check_reached_held_player(g);
    uint8_t index = 0u;
    if (g->z) {
        move_object_x(g);
        collide_terrain(g);
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) != 0u) {
            set_obj16(g, OBJ_X_SPEED, 0x0200u);
            set_ram8(g, 0x1CD90u, ram8(g, 0x1CD90u) | 2u);
            add_obj8(g, OBJ_STEP, 1);
            add_obj8(g, OBJ_STEP, 1);
            return;
        }
        hurt_player_on_touch(g);
        index = (uint8_t)g->y;
    } else {
        damage_player(g);
        if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0u) {
            godkarmachine_part_spawn_carry(g);
            set_obj16(g, OBJ_X_SPEED, 0x0200u);
            set_ram8(g, 0x1CD91u, 0u);
            add_obj8(g, OBJ_STEP, 1);
            add_obj8(g, OBJ_STEP, 1);
            return;
        }
        index = (uint8_t)g->y;
    }
    g->y = index;
    take_shot_hits(g);
}

ROUTINE(godkarmachine_part_punch_hand_return) {
    uint8_t index = 0u;
    if ((ram8(g, 0x1CD90u) & 3u) != 3u) {
        index = (uint8_t)g->y;
    } else {
        move_object_x(g);
        g->x = obj16(g, 0x3Eu);
        close_in_on_object(g);
        if (g->c) {
            index = (uint8_t)g->y;
        } else {
            set_ram8(g, 0x1CD90u, ram8(g, 0x1CD90u) | 0x80u);
            set_obj8(g, OBJ_STATE, 4u);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}

ROUTINE(godkarmachine_part_carry) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: godkarmachine_part_carry_player_to_wall(g); break;
    case 2u: godkarmachine_part_carry_hold_player(g); break;
    default: break;
    }
}

ROUTINE(godkarmachine_part_carry_player_to_wall) {
    godkarmachine_part_move_player(g);
    move_object_x(g);
    collide_terrain(g);
    uint8_t index = 0u;
    if (obj8(g, OBJ_TERRAIN_TOUCH) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_a8(g, 0x30u);
        start_shake_x(g);
        add_obj8(g, OBJ_STEP, 1);
        add_obj8(g, OBJ_STEP, 1);
        set_obj8(g, 0x38u, 0x30u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(godkarmachine_part_carry_hold_player) {
    godkarmachine_part_move_player(g);
    add_obj8(g, 0x38u, -1);
    if (obj8(g, 0x38u) == 0u) {
        player_release_grab(g);
        set_ram8(g, 0x1CD90u, ram8(g, 0x1CD90u) | 2u);
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(godkarmachine_part_remove) {
    remove_object(g);
}

ROUTINE(godkarmachine_part_aim_at_player) {
    direction_to_player(g);
    uint8_t value = 0u;
    if (((uint8_t)g->a & 0x7Fu) >= 0x1Eu) {
        value = 0x1Eu;
    } else if (((uint8_t)g->a & 0x7Fu) >= 0x12u) {
        value = (uint8_t)g->a & 0x7Fu;
    } else if (((uint8_t)g->a & 0x7Fu) < 0x10u) {
        value = 0x18u;
    } else {
        value = 0x12u;
    }
    set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)(value << 2)) << 1);
    set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)(value << 2)) << 1);
    g->a = obj16(g, OBJ_Y_SPEED);
    g->y = (uint8_t)(value << 2);
}

ROUTINE(godkarmachine_part_check_low_enough) {
    if (obj8(g, OBJ_Y) >= 0x78u) {
        g->y = (uint8_t)g->y;
        g->z = true;
        return;
    }
    g->y = (uint8_t)g->y;
    g->z = false;
}

ROUTINE(godkarmachine_part_move_player) {
    set_ram16(g, WRAM_PLAYER_X, obj16(g, OBJ_X));
    set_ram16(g, WRAM_PLAYER_Y, obj16(g, OBJ_Y));
    g->a = ram16(g, WRAM_PLAYER_Y);
}

ROUTINE(godkarmachine_part_check_reached_held_player) {
    if (ram8(g, 0x1CD91u) != 0u && ((uint8_t)(obj8(g, OBJ_X) - ram8(g, 0x1CD91u)) & 0x80u) != 0u) {
        g->z = false;
        return;
    }
    g->z = true;
}

ROUTINE(godkarmachine_part_spawn_carry) {
    uint16_t second = g->y;
    find_enemy_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x43u);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_PARAM, 6u);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    }
    g->y = (uint8_t)second;
}
