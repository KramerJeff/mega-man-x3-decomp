#include "helpers.h"

ROUTINE(update_godkarmachine_shot) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: godkarmachine_shot_start(g); break;
    case 2u: godkarmachine_shot_run(g); break;
    case 4u: godkarmachine_shot_remove(g); break;
    case 6u: godkarmachine_shot_caught(g); break;
    case 8u: godkarmachine_shot_resume(g); break;
    case 0x0Au: godkarmachine_shot_stunned(g); break;
    default: break;
    }
}

ROUTINE(godkarmachine_shot_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: godkarmachine_cannon_shot_start(g); break;
    case 2u: godkarmachine_homing_shot_start(g); break;
    case 4u: godkarmachine_cannon_start(g); break;
    default: break;
    }
}

ROUTINE(godkarmachine_cannon_shot_start) {
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x40u);
    set_obj8(g, OBJ_DAMAGE, 8u);
    set_obj8(g, OBJ_HEALTH, 8u);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    set_obj8(g, OBJ_HITBOX, 0x18u);
    set_obj8(g, OBJ_HITBOX + 1u, 0xEEu);
    set_obj8(g, OBJ_X_SPEED + 1u, 0xFCu);
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_LAYER, 6u);
    start_anim(g, 0x0Au);
}

ROUTINE(godkarmachine_cannon_start) {
    set_obj8(g, OBJ_DAMAGE, 0u);
    set_obj8(g, OBJ_HEALTH, 0u);
    set_obj8(g, OBJ_WEAKNESS, 0x0Du);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x30u);
    set_obj8(g, OBJ_HITBOX, 0x18u);
    set_obj8(g, OBJ_HITBOX + 1u, 0xEEu);
    set_obj8(g, OBJ_LAYER, 6u);
    start_anim(g, 7u);
}

ROUTINE(godkarmachine_homing_shot_start) {
    set_obj8(g, OBJ_DAMAGE, 0x0Fu);
    set_obj8(g, OBJ_HEALTH, 0x0Fu);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    uint16_t value = 0u;
    if ((obj8(g, 0x3Au) & 1u) == 0u) {
        set_obj16(g, 0x37u, 8u);
        add_obj16(g, OBJ_X, 24);
        value = 0x0400u;
    } else {
        set_obj16(g, 0x37u, 0x0018u);
        add_obj16(g, OBJ_X, -28);
        add_obj16(g, OBJ_Y, 4);
        value = 0xFC00u;
    }
    set_obj16(g, OBJ_X_SPEED, value);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)GODKARMACHINE_HOMING_SHOT_START_DATA);
    set_obj8(g, 0x38u, 0x1Eu);
    set_obj8(g, OBJ_LAYER, 6u);
    g->a = (high_byte((uint16_t)GODKARMACHINE_HOMING_SHOT_START_DATA) << 8) | 0x0Bu;
    set_anim(g);
}

ROUTINE(godkarmachine_shot_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            godkarmachine_shot_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(godkarmachine_shot_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    godkarmachine_shot_run(g);
}

ROUTINE(godkarmachine_shot_stunned) {
    run_enemy_stun(g);
}

ROUTINE(godkarmachine_shot_run) {
    if (ram8(g, WRAM_SCENE_VARS + 1u) == 4u) {
        set_obj8(g, OBJ_STATE, ram8(g, WRAM_SCENE_VARS + 1u));
        return;
    }
    draw_on_screen(g);
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: godkarmachine_cannon_shot_run(g); break;
    case 2u: godkarmachine_homing_shot_run(g); break;
    case 4u: godkarmachine_cannon_run(g); break;
    default: break;
    }
    hurt_player_on_touch(g);
    step_anim(g);
}

ROUTINE(godkarmachine_cannon_shot_run) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: godkarmachine_cannon_shot_fly(g); break;
    case 2u: godkarmachine_cannon_shot_split(g); break;
    case 4u: godkarmachine_split_shot_begin(g); break;
    case 6u: godkarmachine_split_shot_fly(g); break;
    case 8u: godkarmachine_split_shot_end(g); break;
    default: break;
    }
}

ROUTINE(godkarmachine_cannon_shot_fly) {
    move_object_x(g);
    collide_terrain(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_DAMAGE, 0u);
        start_anim(g, 0x0Bu);
        set_obj8(g, OBJ_STEP, 2u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(godkarmachine_cannon_shot_split) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj16(g, OBJ_Y_SPEED, obj16(g, OBJ_X_SPEED));
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x80u);
        godkarmachine_cannon_shot_spawn_half(g);
        set_obj16(g, OBJ_Y_SPEED, 0u - obj16(g, OBJ_Y_SPEED));
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0x7Fu);
        godkarmachine_cannon_shot_spawn_half(g);
        set_obj8(g, OBJ_STATE, 4u);
        play_sound_centred(g, 0x4Eu);
    }
}

ROUTINE(godkarmachine_split_shot_begin) {
    set_obj8(g, OBJ_HITBOX, 0x27u);
    set_obj8(g, OBJ_HITBOX + 1u, 0xEEu);
    set_obj8(g, OBJ_DAMAGE, 6u);
    set_obj8(g, OBJ_HEALTH, 6u);
    start_anim(g, 0x0Cu);
    set_obj8(g, OBJ_STEP, 6u);
}

ROUTINE(godkarmachine_split_shot_fly) {
    move_object_y(g);
    collide_terrain(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x0Cu) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_DAMAGE, 0u);
        start_anim(g, 0x0Bu);
        set_obj8(g, OBJ_STEP, 8u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(godkarmachine_split_shot_end) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(godkarmachine_homing_shot_run) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: godkarmachine_homing_shot_wait(g); break;
    case 2u: godkarmachine_homing_shot_turn(g); break;
    case 4u: godkarmachine_homing_shot_fly_on(g); break;
    default: break;
    }
}

ROUTINE(godkarmachine_homing_shot_wait) {
    add_obj8(g, 0x38u, -1);
    if (obj8(g, 0x38u) == 0u) {
        set_obj8(g, 0x38u, 0x3Cu);
        set_obj8(g, 0x39u, 2u);
        set_obj8(g, OBJ_STEP, 2u);
    }
}

ROUTINE(godkarmachine_homing_shot_turn) {
    uint16_t second_2 = g->y;
    move_object(g);
    add_obj8(g, 0x38u, -1);
    if ((obj8(g, 0x38u) & 0x80u) != 0u) {
        set_obj8(g, OBJ_STEP, 4u);
        return;
    }
    add_obj8(g, 0x39u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x39u) != 0u) {
        index = second_2;
    } else {
        set_obj8(g, 0x39u, 2u);
        direction_to_player(g);
        uint16_t second = g->y;
        if ((uint8_t)g->a == obj8(g, 0x37u)) {
            godkarmachine_homing_shot_set_fast_speed(g);
            return;
        }
        set_ram8(g, 0u, (uint8_t)g->a);
        set_ram8(g, 2u, obj8(g, 0x37u));
        turn_toward_direction(g);
        set_obj8(g, 0x37u, (uint8_t)g->a);
        godkarmachine_homing_shot_set_slow_speed(g);
        index = second;
    }
    g->y = index;
}

ROUTINE(godkarmachine_homing_shot_fly_on) {
    godkarmachine_homing_shot_set_fast_speed(g);
    move_object(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_ram8(g, 0x1CD91u, ram8(g, 0x1CD91u) | obj8(g, 0x3Au));
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(godkarmachine_cannon_run) {
    set_obj8(g, OBJ_Y, near8(g, obj16(g, 0x3Eu) + OBJ_Y));
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_STEP)) {
    case 0u: godkarmachine_cannon_wait(g); break;
    case 2u: godkarmachine_cannon_recoil(g); break;
    case 4u: godkarmachine_cannon_put_away(g); break;
    default: break;
    }
}

ROUTINE(godkarmachine_cannon_wait) {
    uint8_t index = 0u;
    if (ram8(g, WRAM_SCENE_VARS + 3u) == 8u) {
        set_obj8(g, OBJ_STEP, 2u);
        start_anim(g, 9u);
        index = (uint8_t)g->y;
    } else {
        if (ram8(g, WRAM_SCENE_VARS + 3u) == 0x0Eu) {
            set_obj8(g, OBJ_STEP, 4u);
            start_anim(g, 8u);
            return;
        }
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(godkarmachine_cannon_recoil) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, OBJ_STEP, 0u);
    }
}

ROUTINE(godkarmachine_cannon_put_away) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(godkarmachine_shot_remove) {
    remove_enemy(g);
}

ROUTINE(godkarmachine_cannon_shot_spawn_half) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x1Du);
        set_near8(g, g->x + OBJ_WEAKNESS, obj8(g, OBJ_WEAKNESS));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_TILE_BASE, 0u);
        set_near8(g, g->x + OBJ_STATE, 2u);
        set_near8(g, g->x + OBJ_STEP, 4u);
        set_near8(g, g->x + OBJ_PARAM, 0u);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        set_near16(g, g->x + OBJ_X_SPEED, obj16(g, OBJ_X_SPEED));
        set_near16(g, g->x + OBJ_Y_SPEED, obj16(g, OBJ_Y_SPEED));
        set_near16(g, g->x + 0x3Eu, g->dp);
    }
    g->y = (uint8_t)second;
}

ROUTINE(godkarmachine_homing_shot_set_fast_speed) {
    set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)(obj8(g, 0x37u) << 2)) << 1);
    set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)(obj8(g, 0x37u) << 2)) << 1);
}

ROUTINE(godkarmachine_homing_shot_set_slow_speed) {
    set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)(obj8(g, 0x37u) << 2)));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)(obj8(g, 0x37u) << 2)));
}
