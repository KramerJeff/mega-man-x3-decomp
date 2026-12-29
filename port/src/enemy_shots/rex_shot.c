#include "helpers.h"

ROUTINE(update_rex_shot) {
    switch (obj8(g, 0x3Au)) {
    case 0u: rex_mouth_fire(g); break;
    case 2u: rex_missile(g); break;
    default: break;
    }
}

ROUTINE(rex_mouth_fire) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: rex_mouth_fire_start(g); break;
    case 2u: rex_mouth_fire_run(g); break;
    case 4u: rex_mouth_fire_remove(g); break;
    case 6u: rex_shot_caught(g); break;
    case 8u: rex_shot_resume(g); break;
    case 0x0Au: rex_shot_stunned(g); break;
    default: break;
    }
}

ROUTINE(rex_shot_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            switch (obj8(g, OBJ_PARAM)) {
            case 0u: rex_mouth_fire_run(g); break;
            case 2u: rex_missile_run(g); break;
            default: break;
            }
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(rex_shot_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: rex_mouth_fire_run(g); break;
    case 2u: rex_missile_run(g); break;
    default: break;
    }
}

ROUTINE(rex_shot_stunned) {
    run_enemy_stun(g);
}

ROUTINE(rex_mouth_fire_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_HEALTH, 2u);
    set_obj16(g, OBJ_X, near16(g, obj16(g, 0x36u) + OBJ_X) - 0x0010u);
    set_obj16(g, OBJ_Y, near16(g, obj16(g, 0x36u) + OBJ_Y) + 6u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)REX_MOUTH_FIRE_START_DATA);
    set_obj16(g, OBJ_X_SPEED, 0xF800u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    g->a = 0xF804u;
    set_anim(g);
    rex_mouth_fire_run(g);
}

ROUTINE(rex_mouth_fire_run) {
    move_object(g);
    hurt_player_on_touch(g);
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
    step_anim(g);
}

ROUTINE(rex_mouth_fire_remove) {
    remove_enemy(g);
}

ROUTINE(rex_mouth_fire_unused_return) {
    (void)g;
}

ROUTINE(rex_missile) {
    if (ram8(g, WRAM_SCENE_VARS + 1u) != 4u) {
        switch (obj8(g, OBJ_STATE)) {
        case 0u: rex_missile_start(g); break;
        case 2u: rex_missile_run(g); break;
        case 4u: rex_missile_remove(g); break;
        case 6u: rex_shot_caught(g); break;
        case 8u: rex_shot_resume(g); break;
        case 0x0Au: rex_shot_stunned(g); break;
        default: break;
        }
        return;
    }
    spawn_explosion(g);
    rex_missile_remove(g);
}

ROUTINE(rex_missile_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    set_obj8(g, 0x3Bu, 4u);
    set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + 0x0010u));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + 0x0010u));
    set_obj16(g, OBJ_X, near16(g, obj16(g, 0x36u) + OBJ_X) + 0x0020u);
    set_obj16(g, OBJ_Y, near16(g, obj16(g, 0x36u) + OBJ_Y) - 0x0028u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)REX_MISSILE_START_DATA);
    set_obj8(g, 0x38u, 0x1Eu);
    set_obj8(g, 0x39u, 0x3Cu);
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, OBJ_HEALTH, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    g->a = (high_byte((uint16_t)REX_MISSILE_START_DATA) << 8) | (uint8_t)((obj8(g, 0x3Bu) >> 1) + 6u);
    set_anim(g);
    add_to_draw_list(g);
    step_anim(g);
}

ROUTINE(rex_missile_run) {
    uint16_t second = g->y;
    move_object(g);
    uint8_t index = 0u;
    if ((ram8(g, WRAM_FRAME_COUNTER) & 7u) != 0u) {
        index = second;
    } else {
        set_ram8(g, 1u, 0u);
        set_ram8(g, 3u, 0u);
        set_ram8(g, 0u, rom8(g, REX_MISSILE_RUN_DATA + (obj8(g, 0x3Bu) & 0x1Eu)));
        if ((rom8(g, REX_MISSILE_RUN_DATA + (obj8(g, 0x3Bu) & 0x1Eu)) & 0x80u) != 0u) {
            set_ram8(g, 1u, 0xFFu);
        }
        set_ram8(g, 2u, rom8(g, REX_MISSILE_RUN_DATA_2 + (obj8(g, 0x3Bu) & 0x1Eu)));
        if ((rom8(g, REX_MISSILE_RUN_DATA_2 + (obj8(g, 0x3Bu) & 0x1Eu)) & 0x80u) != 0u) {
            set_ram8(g, 3u, 0xFFu);
        }
        spawn_rex_missile_smoke(g);
        index = (uint8_t)g->y;
    }
    uint8_t index_3 = 0u;
    if (obj8(g, 0x39u) == 0u) {
        g->y = index;
        hurt_player_on_touch(g);
        if (!g->z) {
            index_3 = (uint8_t)g->y;
        } else {
            take_shot_hits(g);
            if (g->z) {
                draw_on_screen(g);
                if (obj8(g, OBJ_VISIBLE) == 0u) {
                    rex_missile_remove(g);
                    return;
                }
                step_anim(g);
                return;
            }
            index_3 = (uint8_t)g->y;
        }
    } else {
        add_obj8(g, 0x38u, -1);
        uint8_t index_2 = 0u;
        if (obj8(g, 0x38u) != 0u) {
            index_2 = index;
        } else {
            add_obj8(g, 0x39u, -1);
            set_obj8(g, 0x38u, 4u);
            direction_to_player(g);
            if ((uint8_t)g->a != obj8(g, 0x3Bu)) {
                set_ram8(g, 0u, (uint8_t)g->a);
                set_ram8(g, 2u, obj8(g, 0x3Bu));
                turn_toward_direction(g);
                set_obj8(g, 0x3Bu, (uint8_t)g->a);
                set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)((uint8_t)g->a << 2)));
                set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)((uint8_t)g->a << 2)));
                g->a = (rom8(g, DIRECTION_Y_SPEEDS + 1u + (uint8_t)((uint8_t)g->a << 2)) << 8) | (uint8_t)((obj8(g, 0x3Bu) >> 1) + 6u);
                set_anim(g);
                index_2 = (uint8_t)g->y;
            } else {
                set_obj8(g, 0x38u, 0x10u);
                index_2 = (uint8_t)g->y;
            }
        }
        g->y = index_2;
        hurt_player_on_touch(g);
        if (!g->z) {
            index_3 = (uint8_t)g->y;
        } else {
            take_shot_hits(g);
            if (g->z) {
                add_to_draw_list(g);
                step_anim(g);
                return;
            }
            index_3 = (uint8_t)g->y;
        }
    }
    spawn_explosion(g);
    g->y = index_3;
    rex_missile_remove(g);
}

ROUTINE(rex_missile_remove) {
    remove_enemy(g);
}

ROUTINE(rex_missile_unused_return) {
    (void)g;
}
