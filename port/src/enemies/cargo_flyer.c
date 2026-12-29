#include "helpers.h"

ROUTINE(update_cargo_flyer) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: cargo_flyer_start(g); break;
    case 2u: cargo_flyer_run(g); break;
    case 4u: cargo_flyer_remove(g); break;
    case 6u: cargo_flyer_caught(g); break;
    case 8u: cargo_flyer_resume(g); break;
    case 0x0Au: cargo_flyer_stunned(g); break;
    default: break;
    }
}

ROUTINE(cargo_flyer_start) {
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: cargo_flyer_start_body(g); break;
    case 2u: cargo_flyer_start_claw(g); break;
    default: break;
    }
}

ROUTINE(cargo_flyer_start_body) {
    init_object(g);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x30u);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, 0x35u, 0u);
    start_anim(g, 1u);
    cargo_flyer_choose_path(g);
    set_obj16(g, OBJ_HITBOX, (uint16_t)CARGO_FLYER_START_BODY_DATA);
    find_enemy_slot(g);
    if (g->z) {
        set_obj16(g, 0x36u, g->x);
        set_near16(g, g->x + OBJ_WEAKNESS, obj8(g, OBJ_WEAKNESS));
        set_near16(g, g->x + OBJ_HEALTH, obj16(g, OBJ_HEALTH));
        set_near16(g, g->x + OBJ_DAMAGE, obj16(g, OBJ_DAMAGE));
        set_a8(g, obj8(g, OBJ_TYPE));
        cargo_flyer_set_up_part(g);
        find_effect_slot(g);
        if (g->z) {
            set_a8(g, 4u);
            cargo_flyer_set_up_part(g);
            find_enemy_shot_slot(g);
            uint16_t slot = g->x;
            if (g->z) {
                set_near8(g, slot + OBJ_HEALTH, obj8(g, OBJ_HEALTH));
                set_near8(g, slot + OBJ_DAMAGE, obj8(g, OBJ_DAMAGE));
                set_a8(g, 0x0Cu);
                cargo_flyer_set_up_part(g);
                set_obj16(g, 0x38u, slot);
                set_obj8(g, OBJ_SUB_STATE, obj8(g, OBJ_PARAM));
                set_obj8(g, OBJ_STEP, 0u);
                return;
            }
        }
    }
    set_obj8(g, OBJ_STATE, 4u);
    add_obj8(g, OBJ_SUB_STATE, 1);
}

ROUTINE(cargo_flyer_start_claw) {
    set_obj8(g, OBJ_WEAKNESS, 0u);
    start_anim(g, 8u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 2u);
    set_obj8(g, OBJ_SUB_STATE, obj8(g, OBJ_PARAM));
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(cargo_flyer_set_up_part) {
    set_near8(g, g->x + OBJ_TYPE, (uint8_t)g->a);
    set_near8(g, g->x + OBJ_PARAM, obj8(g, OBJ_PARAM) + 2u);
    set_near8(g, g->x, near8(g, g->x) + 1u);
    set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
    set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
    set_near8(g, g->x + OBJ_LAYER, obj8(g, OBJ_LAYER));
    set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
    set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    set_near16(g, g->x + OBJ_X_SPEED, g->dp);
}

ROUTINE(cargo_flyer_choose_path) {
    uint8_t value = 0u;
    if ((ram8(g, WRAM_SCENE_VARS + 1u) & 1u) == 0u) {
        value = 1u;
    } else {
        value = 2u;
    }
    set_obj8(g, OBJ_X_ACCEL, value);
    set_obj16(g, 0x3Au, rom16(g, CARGO_FLYER_CHOOSE_PATH_DATA + (value & 2u)));
    set_ram16(g, 4u, rom16(g, CARGO_FLYER_CHOOSE_PATH_DATA + (value & 2u)));
    set_obj16(g, 0x3Cu, 0x0546u);
    set_ram16(g, 6u, 0x0546u);
    random(g);
    set_obj16(g, OBJ_X, (uint8_t)g->a + ram16(g, WRAM_CAMERA_X));
    set_ram16(g, 0u, obj16(g, OBJ_X));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) - 0x0060u);
    set_ram16(g, 2u, obj16(g, OBJ_Y));
    direction_between(g);
    set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)(g->a << 2)));
    set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)(g->a << 2)));
    set_obj16(g, 0x3Eu, 0x0510u);
}

ROUTINE(cargo_flyer_caught) {
    if (obj8(g, OBJ_PARAM) != 0u) {
        cargo_flyer_resume(g);
        return;
    }
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            cargo_flyer_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(cargo_flyer_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    cargo_flyer_run(g);
}

ROUTINE(cargo_flyer_stunned) {
    if (obj8(g, OBJ_PARAM) == 0u) {
        run_enemy_stun(g);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
    cargo_flyer_run(g);
}

ROUTINE(cargo_flyer_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: cargo_flyer_body(g); break;
    case 2u: cargo_flyer_claw(g); break;
    default: break;
    }
}

ROUTINE(cargo_flyer_body) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    switch (obj8(g, OBJ_STEP)) {
    case 0u: cargo_flyer_fly_in(g); break;
    case 2u: cargo_flyer_line_up(g); break;
    case 4u: cargo_flyer_lower(g); break;
    case 6u: cargo_flyer_release(g); break;
    case 8u: cargo_flyer_rise(g); break;
    case 0x0Au: cargo_flyer_leave(g); break;
    default: break;
    }
}

ROUTINE(cargo_flyer_fly_in) {
    move_object(g);
    step_anim(g);
    cargo_flyer_check_hits(g);
    if (g->c) {
        set_obj8(g, 0x35u, 0x80u);
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        return;
    }
    if (((uint16_t)(obj16(g, OBJ_Y) - obj16(g, 0x3Eu)) & 0x8000u) == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        add_obj8(g, OBJ_STEP, 1);
        set_obj8(g, 0x34u, 0x3Cu);
    }
    g->y = (uint8_t)g->y;
    draw_on_screen(g);
}

ROUTINE(cargo_flyer_line_up) {
    if (((uint16_t)(obj16(g, OBJ_X) - obj16(g, 0x3Au)) & 0x8000u) == 0u) {
        add_obj16(g, OBJ_X, -1);
    } else {
        add_obj16(g, OBJ_X, 1);
    }
    if (obj16(g, OBJ_X) == obj16(g, 0x3Au)) {
        add_obj8(g, OBJ_STEP, 1);
        add_obj8(g, OBJ_STEP, 1);
    }
    step_anim(g);
    g->y = (uint8_t)g->y;
    draw_on_screen(g);
}

ROUTINE(cargo_flyer_lower) {
    add_obj16(g, OBJ_Y, 1);
    if (obj16(g, OBJ_Y) == obj16(g, 0x3Cu)) {
        add_obj8(g, OBJ_STEP, 1);
        add_obj8(g, OBJ_STEP, 1);
    }
    step_anim(g);
    g->y = (uint8_t)g->y;
    draw_on_screen(g);
}

ROUTINE(cargo_flyer_release) {
    step_anim(g);
    cargo_flyer_check_hits(g);
    if (g->c) {
        set_obj8(g, 0x35u, 0x80u);
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        return;
    }
    add_obj8(g, 0x34u, -1);
    if (obj8(g, 0x34u) == 0u) {
        set_obj8(g, 0x35u, obj8(g, 0x35u) | 0x10u);
        set_obj8(g, 0x34u, 0x10u);
        add_obj8(g, OBJ_STEP, 1);
        add_obj8(g, OBJ_STEP, 1);
    }
    g->y = (uint8_t)g->y;
    draw_on_screen(g);
}

ROUTINE(cargo_flyer_rise) {
    add_obj16(g, OBJ_Y, -1);
    add_obj8(g, 0x34u, -1);
    if (obj8(g, 0x34u) == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        add_obj8(g, OBJ_STEP, 1);
        set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
        set_obj16(g, OBJ_Y_SPEED, 0u - obj16(g, OBJ_Y_SPEED));
    }
    step_anim(g);
    g->y = (uint8_t)g->y;
    draw_on_screen(g);
}

ROUTINE(cargo_flyer_leave) {
    move_object(g);
    check_far_off_screen(g);
    if (g->c) {
        set_obj8(g, 0x35u, obj8(g, 0x35u) | 1u);
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 1u);
        return;
    }
    step_anim(g);
    cargo_flyer_check_hits(g);
    if (!g->c) {
        g->y = (uint8_t)g->y;
        draw_on_screen(g);
        return;
    }
    set_obj8(g, 0x35u, 0x80u);
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(cargo_flyer_claw) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)CARGO_FLYER_CLAW_DATA);
    set_obj16(g, OBJ_X, near16(g, obj16(g, OBJ_X_SPEED) + OBJ_X));
    set_obj16(g, OBJ_Y, near16(g, obj16(g, OBJ_X_SPEED) + OBJ_Y) + 0x0018u);
    set_obj8(g, OBJ_ATTR, near8(g, obj16(g, OBJ_X_SPEED) + OBJ_ATTR));
    if (near8(g, obj16(g, OBJ_X_SPEED) + OBJ_STATE) == 4u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 1u);
        return;
    }
    if (near8(g, obj16(g, OBJ_X_SPEED) + OBJ_STATE) != 2u) {
        draw_on_screen(g);
        return;
    }
    g->a = (high_byte(obj16(g, OBJ_Y)) << 8) | near8(g, obj16(g, OBJ_X_SPEED) + OBJ_STATE);
    g->y = (uint8_t)g->y;
    g->c = near8(g, obj16(g, OBJ_X_SPEED) + OBJ_STATE) >= 2u;
    switch (obj8(g, OBJ_STEP)) {
    case 0u: cargo_flyer_claw_hold(g); break;
    case 2u: cargo_flyer_claw_open(g); break;
    case 4u: cargo_flyer_claw_empty(g); break;
    case 6u: cargo_flyer_claw_break(g); break;
    case 8u: cargo_flyer_claw_broken(g); break;
    default: break;
    }
}

ROUTINE(cargo_flyer_claw_hold) {
    cargo_flyer_check_hits(g);
    if (!g->c) {
        if ((near8(g, obj16(g, OBJ_X_SPEED) + 0x35u) & 0x10u) != 0u) {
            set_near8(g, obj16(g, OBJ_X_SPEED) + 0x35u, near8(g, obj16(g, OBJ_X_SPEED) + 0x35u) | 0x20u);
            add_obj8(g, OBJ_STEP, 1);
            add_obj8(g, OBJ_STEP, 1);
            step_anim(g);
        }
        cargo_flyer_place_cargo(g);
        draw_on_screen(g);
        return;
    }
    set_near8(g, obj16(g, OBJ_X_SPEED) + 0x35u, near8(g, obj16(g, OBJ_X_SPEED) + 0x35u) | 0x40u);
    set_obj8(g, OBJ_STEP, 6u);
    start_anim(g, 2u);
    g->a = 0x0FF0u;
    spawn_blast_at_offset(g);
    g->a = 0x1010u;
    spawn_blast_at_offset(g);
    cargo_flyer_spawn_claw_scraps(g);
}

ROUTINE(cargo_flyer_claw_open) {
    cargo_flyer_place_cargo(g);
    cargo_flyer_check_hits(g);
    if (!g->c) {
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
            step_anim(g);
            draw_on_screen(g);
            return;
        }
        add_obj8(g, OBJ_STEP, 1);
        add_obj8(g, OBJ_STEP, 1);
        draw_on_screen(g);
        return;
    }
    set_near8(g, obj16(g, OBJ_X_SPEED) + 0x35u, near8(g, obj16(g, OBJ_X_SPEED) + 0x35u) | 0x40u);
    set_obj8(g, OBJ_STEP, 6u);
    start_anim(g, 2u);
    g->a = 0x0FF0u;
    spawn_blast_at_offset(g);
    g->a = 0x1010u;
    spawn_blast_at_offset(g);
    cargo_flyer_spawn_claw_scraps(g);
}

ROUTINE(cargo_flyer_claw_empty) {
    cargo_flyer_check_hits(g);
    if (!g->c) {
        draw_on_screen(g);
        return;
    }
    set_near8(g, obj16(g, OBJ_X_SPEED) + 0x35u, near8(g, obj16(g, OBJ_X_SPEED) + 0x35u) | 0x40u);
    set_obj8(g, OBJ_STEP, 6u);
    start_anim(g, 2u);
    g->a = 0x0FF0u;
    spawn_blast_at_offset(g);
    g->a = 0x1010u;
    spawn_blast_at_offset(g);
    cargo_flyer_spawn_claw_scraps(g);
}

ROUTINE(cargo_flyer_claw_break) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u && obj8(g, OBJ_ANIM_TIMER) == 1u) {
        set_obj8(g, OBJ_FRAME, 0x0Eu);
        add_obj8(g, OBJ_STEP, 1);
        add_obj8(g, OBJ_STEP, 1);
        index = (uint8_t)g->y;
    } else {
        step_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(cargo_flyer_claw_broken) {
    draw_on_screen(g);
}

ROUTINE(cargo_flyer_check_hits) {
    hurt_player_on_touch(g);
    take_shot_hits(g);
    if (!g->z && !g->v) {
        if (g->n) {
            g->c = true;
            return;
        }
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
    }
    g->c = false;
}

ROUTINE(cargo_flyer_place_cargo) {
    bool flag = false;
    uint16_t index = 0u;
    uint16_t value = 0u;
    uint16_t y = 0u;
    if ((near8(g, obj16(g, OBJ_X_SPEED) + 0x35u) & 0x28u) != 0u) {
        value = (high_byte(g->a) << 8) | near8(g, obj16(g, OBJ_X_SPEED) + 0x35u);
        flag = g->c;
        index = g->y;
    } else {
        set_near16(g, near16(g, obj16(g, OBJ_X_SPEED) + 0x38u) + OBJ_X, obj16(g, OBJ_X));
        y = obj16(g, OBJ_Y);
        set_near16(g, near16(g, obj16(g, OBJ_X_SPEED) + 0x38u) + OBJ_Y, y + 0x002Au);
        value = near16(g, near16(g, obj16(g, OBJ_X_SPEED) + 0x38u) + OBJ_Y);
        flag = y >= 0xFFD6u;
        index = near16(g, obj16(g, OBJ_X_SPEED) + 0x38u);
    }
    g->a = value;
    g->y = (uint8_t)index;
    g->c = flag;
}

ROUTINE(cargo_flyer_spawn_body_scraps) {
    set_ram8(g, 0u, obj8(g, OBJ_LAYER));
    set_ram8(g, 1u, 0x2Bu);
    set_a8(g, 3u);
    spawn_debris_piece(g);
    spawn_debris_piece(g);
    set_a8(g, 4u);
    spawn_debris_piece(g);
    spawn_debris_piece(g);
    spawn_debris_piece(g);
}

ROUTINE(cargo_flyer_spawn_claw_scraps) {
    set_ram8(g, 0u, obj8(g, OBJ_LAYER));
    set_ram8(g, 1u, 0x2Bu);
    set_a8(g, 6u);
    spawn_debris_piece(g);
    spawn_debris_piece(g);
    spawn_debris_piece(g);
    spawn_debris_piece(g);
}

ROUTINE(cargo_flyer_explode) {
    uint16_t second = g->y;
    set_a8(g, 2u);
    drop_random_item(g);
    spawn_explosion(g);
    play_sound_here(g, 0x23u);
    g->y = (uint8_t)second;
}

ROUTINE(cargo_flyer_remove) {
    if (obj8(g, OBJ_SUB_STATE) != 0u) {
        if ((uint8_t)(obj8(g, OBJ_SUB_STATE) - 1u) != 0u) {
            remove_object(g);
            return;
        }
        add_obj8(g, OBJ_SUB_STATE, 1);
        return;
    }
    if (obj8(g, OBJ_PARAM) == 0u) {
        cargo_flyer_explode(g);
        cargo_flyer_spawn_body_scraps(g);
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
}
