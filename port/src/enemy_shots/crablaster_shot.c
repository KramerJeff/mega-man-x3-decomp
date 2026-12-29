#include "helpers.h"

ROUTINE(update_crablaster_shot) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: crablaster_shot_start(g); break;
    case 2u: crablaster_shot_run(g); break;
    case 4u: crablaster_shot_remove(g); break;
    case 6u: crablaster_shot_caught(g); break;
    case 8u: crablaster_shot_resume(g); break;
    case 0x0Au: crablaster_shot_stunned(g); break;
    default: break;
    }
}

ROUTINE(crablaster_shot_start) {
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    switch ((uint8_t)(obj8(g, OBJ_PARAM) << 1)) {
    case 0u: crablaster_ball_start(g); break;
    case 2u: crablaster_barrier_start(g); break;
    default: break;
    }
}

ROUTINE(crablaster_ball_start) {
    set_obj8(g, OBJ_DAMAGE, 3u);
    set_obj8(g, OBJ_HEALTH, 3u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_PROBE_X, 0u);
    set_obj8(g, OBJ_PROBE_Y, 0u);
    set_obj8(g, OBJ_WEAKNESS, 1u);
    set_obj8(g, 0x3Cu, 0x60u);
    set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)(rom8(g, CRABLASTER_BALL_START_DATA_2 + obj8(g, 0x38u)) << 2)));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)(rom8(g, CRABLASTER_BALL_START_DATA_2 + obj8(g, 0x38u)) << 2)));
    set_obj16(g, OBJ_HITBOX, (uint16_t)CRABLASTER_BALL_START_DATA);
    g->a = (high_byte((uint16_t)CRABLASTER_BALL_START_DATA) << 8) | 3u;
    set_anim(g);
}

ROUTINE(crablaster_barrier_start) {
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x40u);
    set_obj8(g, OBJ_DAMAGE, 3u);
    set_obj8(g, OBJ_HEALTH, 8u);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    set_obj16(g, OBJ_HITBOX, (uint16_t)CRABLASTER_BARRIER_START_DATA);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, 0x38u, 1u);
    set_obj8(g, 0x3Du, 1u);
    g->a = (high_byte((uint16_t)CRABLASTER_BARRIER_START_DATA) << 8) | 0x0Eu;
    set_anim(g);
}

ROUTINE(crablaster_shot_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            crablaster_shot_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(crablaster_shot_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    crablaster_shot_run(g);
}

ROUTINE(crablaster_shot_stunned) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    if (obj8(g, 0x3Du) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
    run_enemy_stun(g);
    if (obj8(g, OBJ_STATE) == 4u) {
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, 0x36u, 0x30u);
        set_obj8(g, 0x3Du, 0u);
    }
}

ROUTINE(crablaster_shot_run) {
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: crablaster_ball_fly(g); break;
    case 2u: crablaster_barrier_follow_owner(g); break;
    case 4u: crablaster_ball_blink_out(g); break;
    default: break;
    }
}

ROUTINE(crablaster_ball_fly) {
    move_brake_both(g);
    probe_terrain_long(g);
    if (((uint8_t)g->a & 0x0Fu) != 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        return;
    }
    hurt_player_on_touch(g);
    step_anim(g);
    draw_on_screen(g);
    add_obj8(g, 0x3Cu, -1);
    if (obj8(g, 0x3Cu) != 0u) {
        return;
    }
    set_obj8(g, 0x3Cu, 0x30u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
}

ROUTINE(crablaster_barrier_follow_owner) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    if (near8(g, obj16(g, 0x3Eu)) != 0u && near8(g, obj16(g, 0x3Eu) + OBJ_STATE) != 4u) {
        if (near8(g, obj16(g, 0x3Eu) + 0x38u) != obj8(g, 0x38u)) {
            set_obj8(g, 0x38u, near8(g, obj16(g, 0x3Eu) + 0x38u));
        }
        set_obj16(g, OBJ_Y, near16(g, obj16(g, 0x3Eu) + OBJ_Y));
        set_obj16(g, OBJ_X, near16(g, obj16(g, 0x3Eu) + OBJ_X));
        g->y = (uint8_t)g->y;
        hurt_player_on_touch(g);
        take_shot_hits(g);
        if (!g->z) {
            if (g->n) {
                set_obj8(g, 0x36u, 0x30u);
                set_obj8(g, 0x3Du, 0u);
                set_obj8(g, OBJ_STATE, 4u);
                set_obj8(g, OBJ_SUB_STATE, 0u);
                return;
            }
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
        }
        step_anim(g);
        if ((ram8(g, WRAM_FRAME_COUNTER) & 3u) != 3u) {
            draw_on_screen(g);
            return;
        }
        uint8_t value = 0u;
        uint8_t value_2 = 0u;
        if (obj8(g, 0x38u) == 3u) {
            value = 0x0Fu;
            value_2 = obj8(g, 0x38u);
        } else {
            value = 0x0Eu;
            value_2 = 0x0Fu;
        }
        g->a = (value_2 << 8) | value;
        set_anim(g);
        return;
    }
    set_obj8(g, 0x3Du, 1u);
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(crablaster_ball_blink_out) {
    add_obj8(g, 0x3Cu, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x3Cu) == 0u) {
        index = (uint8_t)g->y;
    } else {
        move_brake_both(g);
        probe_terrain_long(g);
        if (((uint8_t)g->a & 0x0Fu) == 0u) {
            step_anim(g);
            if ((int8_t)(obj8(g, 0x3Cu) - 0x20u) < 0) {
                if ((int8_t)(obj8(g, 0x3Cu) - 0x10u) >= 0) {
                    if ((obj8(g, 0x3Cu) & 3u) == 0u) {
                        draw_on_screen(g);
                    }
                } else if ((obj8(g, 0x3Cu) & 7u) == 0u) {
                    draw_on_screen(g);
                }
                return;
            }
            if ((obj8(g, 0x3Cu) & 1u) != 0u) {
                set_obj8(g, OBJ_HEALTH, 0x10u);
                take_shot_hits(g);
                return;
            }
            draw_on_screen(g);
            return;
        }
        index = (uint8_t)g->y;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    g->y = index;
}

ROUTINE(crablaster_shot_remove) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_SUB_STATE) != 0u) {
        index = (uint8_t)g->y;
    } else {
        if (obj8(g, 0x3Du) == 0u) {
            set_obj8(g, OBJ_HEALTH, 0u);
            add_obj8(g, 0x36u, -1);
            if ((obj8(g, 0x36u) & 0x80u) == 0u) {
                set_obj16(g, OBJ_X, near16(g, obj16(g, 0x3Eu) + OBJ_X));
                g->y = (uint8_t)g->y;
                step_anim(g);
                if ((int8_t)(obj8(g, 0x36u) - 0x20u) < 0) {
                    if ((int8_t)(obj8(g, 0x36u) - 0x10u) >= 0) {
                        if ((obj8(g, 0x36u) & 3u) == 0u) {
                            draw_on_screen(g);
                        }
                    } else if ((obj8(g, 0x36u) & 7u) == 0u) {
                        draw_on_screen(g);
                    }
                    set_obj8(g, OBJ_HEALTH, 0x10u);
                    take_shot_hits(g);
                    return;
                }
                if ((obj8(g, 0x36u) & 1u) != 0u) {
                    set_obj8(g, OBJ_HEALTH, 0x10u);
                    take_shot_hits(g);
                    return;
                }
                draw_on_screen(g);
                set_obj8(g, OBJ_HEALTH, 0x10u);
                take_shot_hits(g);
                return;
            }
        }
        set_near8(g, obj16(g, 0x3Eu) + 0x38u, 0u);
        set_near8(g, obj16(g, 0x3Eu) + 0x36u, 1u);
        set_near8(g, obj16(g, 0x3Eu) + 0x39u, 6u);
        set_near8(g, obj16(g, 0x3Eu) + 0x3Bu, 0u);
        index = (uint8_t)g->y;
    }
    remove_enemy(g);
    g->y = index;
}
