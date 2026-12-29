#include "helpers.h"

ROUTINE(update_goliath_shot) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: goliath_shot_start(g); break;
    case 2u: goliath_shot_run(g); break;
    case 4u: goliath_shot_remove(g); break;
    case 6u: goliath_shot_caught(g); break;
    case 8u: goliath_shot_resume(g); break;
    case 0x0Au: goliath_shot_stunned(g); break;
    default: break;
    }
}

ROUTINE(goliath_shot_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            goliath_shot_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(goliath_shot_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    goliath_shot_run(g);
}

ROUTINE(goliath_shot_stunned) {
    run_enemy_stun_undrawn(g);
    goliath_shot_run(g);
}

ROUTINE(goliath_shot_start) {
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: goliath_lobbed_shot_start(g); break;
    case 2u: goliath_dash_hit_start(g); break;
    case 4u: goliath_beam_shot_start(g); break;
    default: break;
    }
}

ROUTINE(goliath_lobbed_shot_start) {
    set_obj8(g, OBJ_X_SPEED + 1u, rom8(g, GOLIATH_LOBBED_SHOT_START_DATA_2 + obj8(g, 0x37u)));
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_HEALTH, 0x10u);
    set_obj8(g, OBJ_DAMAGE, 0x10u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)GOLIATH_LOBBED_SHOT_START_DATA);
    set_obj16(g, OBJ_Y_SPEED, 0x0600u);
    uint16_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value = obj16(g, OBJ_ATTR);
    } else {
        set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
        value = obj16(g, OBJ_X_SPEED);
    }
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    g->a = (high_byte(value) << 8) | 0u;
    set_anim(g);
}

ROUTINE(goliath_dash_hit_start) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)GOLIATH_DASH_HIT_START_DATA);
    set_obj8(g, OBJ_HEALTH, 8u);
    set_obj8(g, OBJ_DAMAGE, 8u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    set_obj8(g, OBJ_STATE, 2u);
}

ROUTINE(goliath_beam_shot_start) {
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x40u);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    set_obj8(g, OBJ_HEALTH, rom8(g, GOLIATH_BEAM_SHOT_START_DATA_2 + obj8(g, 0x37u)));
    set_obj8(g, OBJ_DAMAGE, rom8(g, GOLIATH_BEAM_SHOT_START_DATA_2 + obj8(g, 0x37u)));
    set_obj16(g, OBJ_HITBOX, rom16(g, GOLIATH_BEAM_SHOT_START_DATA + (uint8_t)(obj8(g, 0x37u) << 1)));
    set_obj8(g, OBJ_STATE, 2u);
}

ROUTINE(goliath_shot_run) {
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: goliath_lobbed_shot_run(g); break;
    case 2u: goliath_dash_hit_run(g); break;
    case 4u: goliath_beam_shot_run(g); break;
    default: break;
    }
}

ROUTINE(goliath_lobbed_shot_run) {
    if (ram8(g, WRAM_SCENE_VARS + 1u) != 4u) {
        switch (obj8(g, OBJ_SUB_STATE)) {
        case 0u: goliath_lobbed_shot_fly(g); break;
        case 2u: goliath_lobbed_shot_unfold(g); break;
        case 4u: goliath_lobbed_shot_stand_as_wall(g); break;
        default: break;
        }
        return;
    }
    set_obj8(g, OBJ_STATE, ram8(g, WRAM_SCENE_VARS + 1u));
    spawn_explosion(g);
    if (obj8(g, OBJ_SUB_STATE) == 4u) {
        set_ram16(g, 0u, obj16(g, OBJ_X));
        set_ram16(g, 2u, obj16(g, OBJ_Y) + 0x0010u);
        set_ram16(g, 4u, 0x0508u);
        spawn_effect_at(g);
        add_ram16(g, 2u, 16);
        spawn_effect_at(g);
    }
}

ROUTINE(goliath_lobbed_shot_fly) {
    move_brake_both(g);
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) != 0u) {
        spawn_explosion(g);
    } else {
        draw_on_screen(g);
        bool carry = g->c;
        if (obj8(g, OBJ_VISIBLE) != 0u) {
            step_anim(g);
            uint8_t value = (ram8(g, WRAM_CAMERA_Y) - 0x60u) + (carry ? 1u : 0u);
            uint8_t index = 0u;
            if (((uint8_t)(value - obj8(g, OBJ_Y)) & 0x80u) == 0u) {
                index = (uint8_t)g->y;
            } else {
                set_obj8(g, OBJ_Y, value);
                set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x40u);
                start_anim(g, 1u);
                set_obj8(g, OBJ_SUB_STATE, 2u);
                index = (uint8_t)g->y;
            }
            g->y = index;
            return;
        }
    }
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(goliath_lobbed_shot_unfold) {
    uint16_t second = g->y;
    draw_on_screen(g);
    uint8_t index = 0u;
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        index = second;
    } else {
        hurt_player_on_touch(g);
        step_anim(g);
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
            set_obj16(g, OBJ_HITBOX, (uint16_t)GOLIATH_LOBBED_SHOT_UNFOLD_DATA);
            set_obj8(g, OBJ_SUB_STATE, 4u);
            return;
        }
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(goliath_lobbed_shot_stand_as_wall) {
    uint16_t second = g->y;
    draw_on_screen(g);
    uint8_t index = 0u;
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        index = second;
    } else {
        uint16_t value_3 = near16(g, obj16(g, 0x38u) + OBJ_X) - obj16(g, OBJ_X);
        uint16_t value = 0u;
        if ((value_3 & 0x8000u) == 0u) {
            value = value_3;
        } else {
            uint16_t value_2 = 0u - value_3;
            value = value_2;
        }
        if ((int16_t)(value - 0x0028u) >= 0) {
            set_obj8(g, OBJ_CONTACT, 0x80u);
            g->y = (uint8_t)second;
            platform_push_player(g);
            touch_player(g);
            return;
        }
        index = second;
    }
    set_obj8(g, OBJ_STATE, 4u);
    spawn_explosion(g);
    if (obj8(g, OBJ_SUB_STATE) == 4u) {
        set_ram16(g, 0u, obj16(g, OBJ_X));
        set_ram16(g, 2u, obj16(g, OBJ_Y) + 0x0010u);
        set_ram16(g, 4u, 0x0508u);
        spawn_effect_at(g);
        add_ram16(g, 2u, 16);
        spawn_effect_at(g);
    }
    g->y = index;
}

ROUTINE(goliath_dash_hit_run) {
    set_obj16(g, OBJ_X, near16(g, obj16(g, 0x38u) + OBJ_X));
    set_obj16(g, OBJ_Y, near16(g, obj16(g, 0x38u) + OBJ_Y));
    uint8_t index_2 = 0u;
    if (ram8(g, WRAM_SCENE_VARS + 2u) == 2u || ram8(g, WRAM_SCENE_VARS + 2u) == 4u) {
        set_obj8(g, OBJ_VISIBLE, 0x81u);
        uint8_t index = 0u;
        if (ram8(g, WRAM_PLAYER_BLINK_TIMER) != 0u) {
            index = (uint8_t)g->y;
        } else {
            g->y = (uint8_t)g->y;
            hurt_player_on_touch(g);
            if (g->z) {
                index = (uint8_t)g->y;
            } else {
                if (!g->n) {
                    index_2 = (uint8_t)g->y;
                    set_obj8(g, OBJ_VISIBLE, 0u);
                    g->y = index_2;
                    remove_enemy(g);
                    return;
                }
                index = (uint8_t)g->y;
            }
        }
        set_obj8(g, OBJ_VISIBLE, 0u);
        g->y = index;
        return;
    }
    index_2 = (uint8_t)g->y;
    set_obj8(g, OBJ_VISIBLE, 0u);
    g->y = index_2;
    remove_enemy(g);
}

ROUTINE(goliath_beam_shot_run) {
    if (ram8(g, WRAM_SCENE_VARS + 1u) == 4u) {
        set_obj8(g, OBJ_STATE, ram8(g, WRAM_SCENE_VARS + 1u));
        return;
    }
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: goliath_beam_shot_begin(g); break;
    case 2u: goliath_beam_shot_fly(g); break;
    default: break;
    }
    uint16_t second = g->y;
    if ((int8_t)(obj8(g, 0x37u) - 2u) < 0) {
        hurt_player_on_touch(g);
        draw_on_screen(g);
        step_anim(g);
        return;
    }
    set_obj8(g, OBJ_VISIBLE, 0u);
    check_far_off_screen(g);
    uint8_t index = 0u;
    if (g->c) {
        index = second;
    } else {
        set_obj8(g, OBJ_VISIBLE, 0x81u);
        hurt_player_on_touch(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(goliath_beam_shot_begin) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    start_anim(g, obj8(g, 0x37u) + 6u);
    set_ram8(g, 0u, 0u);
    goliath_beam_shot_spawn_spark(g);
    set_ram8(g, 0u, 1u);
    goliath_beam_shot_spawn_spark(g);
}

ROUTINE(goliath_beam_shot_fly) {
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
    uint16_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value = 0xFFFCu;
    } else {
        value = 4u;
    }
    set_obj16(g, OBJ_X, value + obj16(g, OBJ_X));
}

ROUTINE(goliath_shot_remove) {
    remove_enemy(g);
}

ROUTINE(goliath_beam_shot_spawn_spark) {
    uint16_t second = g->y;
    find_effect_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x2Eu);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_STEP, (obj8(g, 0x37u) << 1) + ram8(g, 0u));
        set_near8(g, g->x + OBJ_PARAM, 0u);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        set_near16(g, g->x + OBJ_Y_ACCEL, g->dp);
    }
    g->y = (uint8_t)second;
}
