#include "helpers.h"

ROUTINE(update_seahorse_acid) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: seahorse_acid_start(g); break;
    case 2u: seahorse_acid_run(g); break;
    case 4u: seahorse_acid_remove(g); break;
    case 6u: seahorse_acid_caught(g); break;
    case 8u: seahorse_acid_resume(g); break;
    case 0x0Au: seahorse_acid_stunned(g); break;
    default: break;
    }
}

ROUTINE(seahorse_acid_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            seahorse_acid_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(seahorse_acid_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    seahorse_acid_run(g);
}

ROUTINE(seahorse_acid_stunned) {
    run_enemy_stun_undrawn(g);
    seahorse_acid_run(g);
}

ROUTINE(seahorse_acid_start) {
    switch (obj8(g, OBJ_PARAM)) {
    case 0u:
    case 6u: seahorse_acid_ball_start(g); break;
    case 2u: seahorse_acid_drop_start(g); break;
    case 4u: seahorse_acid_blob_start(g); break;
    default: break;
    }
}

ROUTINE(seahorse_acid_ball_start) {
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, OBJ_HEALTH, 0x10u);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_HITBOX, 0x50u);
    set_obj8(g, OBJ_HITBOX + 1u, 0xEFu);
    start_anim(g, 1u);
}

ROUTINE(seahorse_acid_drop_start) {
    set_obj8(g, OBJ_X_SPEED + 1u, rom8(g, SEAHORSE_ACID_DROP_START_DATA_2 + obj8(g, 0x36u)));
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_HEALTH, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    if ((obj8(g, OBJ_ATTR) & 0x40u) != 0u) {
        set_obj8(g, OBJ_X_SPEED + 1u, 0u - obj8(g, OBJ_X_SPEED + 1u));
    }
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
    set_obj8(g, OBJ_HITBOX, 0x5Au);
    set_obj8(g, OBJ_HITBOX + 1u, 0xEFu);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_STATE, 2u);
    start_anim(g, 0u);
}

ROUTINE(seahorse_acid_blob_start) {
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, OBJ_HEALTH, 0x10u);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    set_obj8(g, 0x35u, 6u);
    set_obj8(g, OBJ_HITBOX, 0x64u);
    set_obj8(g, OBJ_HITBOX + 1u, 0xEFu);
    set_obj8(g, OBJ_STATE, 2u);
    start_anim(g, 3u);
}

ROUTINE(seahorse_acid_run) {
    if (ram8(g, WRAM_SCENE_VARS + 1u) != 4u) {
        switch (obj8(g, OBJ_PARAM)) {
        case 0u:
        case 6u: seahorse_acid_ball_run(g); break;
        case 2u: seahorse_acid_drop_run(g); break;
        case 4u: seahorse_acid_blob_run(g); break;
        default: break;
        }
        return;
    }
    set_obj8(g, OBJ_STATE, ram8(g, WRAM_SCENE_VARS + 1u));
}

ROUTINE(seahorse_acid_ball_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: seahorse_acid_ball_wait_in_mouth(g); break;
    case 2u: seahorse_acid_ball_fly(g); break;
    default: break;
    }
    take_shot_hits(g);
    if (!g->n) {
        if (!g->z) {
            seahorse_acid_check_broken_by_shot(g);
            if (g->c) {
                set_obj8(g, OBJ_STEP, 0u);
                set_obj8(g, OBJ_STATE, 4u);
                return;
            }
        }
        hurt_player_on_touch(g);
        draw_on_screen(g);
        step_anim(g);
        return;
    }
    seahorse_acid_break_apart(g);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(seahorse_acid_ball_wait_in_mouth) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_STEP) != 0u) {
        if (ram8(g, WRAM_SCENE_VARS + 3u) != 6u && ram8(g, WRAM_SCENE_VARS + 2u) != 0x0Au) {
            index = (uint8_t)g->y;
        } else {
            uint8_t value = 0u;
            if ((obj8(g, OBJ_ATTR) & 0x40u) != 0u) {
                value = 8u;
            } else {
                value = 0x18u;
            }
            set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)(value << 2)));
            set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)(value << 2)));
            set_obj8(g, OBJ_SUB_STATE, 2u);
            g->a = (rom8(g, DIRECTION_Y_SPEEDS + 1u + (uint8_t)(value << 2)) << 8) | 3u;
            set_anim(g);
            index = (uint8_t)g->y;
        }
    } else {
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
            add_obj8(g, OBJ_STEP, 1);
            start_anim(g, 2u);
            return;
        }
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(seahorse_acid_ball_fly) {
    move_object(g);
    collide_terrain(g);
    uint8_t index = 0u;
    if (obj8(g, OBJ_TERRAIN_TOUCH) == 0u) {
        index = (uint8_t)g->y;
    } else {
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 8u) == 0u) {
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
            uint8_t index_2 = 0u;
            if ((obj8(g, OBJ_X_SPEED + 1u) & 0x80u) != 0u) {
                index_2 = 0x1Cu;
            } else {
                index_2 = 0x64u;
            }
            set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + index_2));
            set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + index_2));
            set_obj8(g, 0x36u, 0u);
            seahorse_acid_spawn_drop(g);
            seahorse_acid_spawn_drop(g);
            return;
        }
        set_obj8(g, 0x36u, 2u);
        seahorse_acid_spawn_drop(g);
        seahorse_acid_spawn_drop(g);
        seahorse_acid_spawn_drop(g);
        seahorse_acid_spawn_drop(g);
        set_obj8(g, 0x39u, 0x3Bu);
        seahorse_acid_spawn_splash(g);
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_STEP, 0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(seahorse_acid_unused_return) {
    (void)g;
}

ROUTINE(seahorse_acid_drop_run) {
    seahorse_acid_drop_fall(g);
    draw_on_screen(g);
    hurt_player_on_touch(g);
    step_anim(g);
}

ROUTINE(seahorse_acid_drop_fall) {
    move_brake_both(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    if (obj16(g, OBJ_X_SPEED) != 0u) {
        if ((obj16(g, OBJ_X_SPEED) & 0x8000u) == 0u) {
            add_obj16(g, OBJ_X_SPEED, -16);
        } else {
            add_obj16(g, OBJ_X_SPEED, 16);
        }
    }
}

ROUTINE(seahorse_acid_blob_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: seahorse_acid_blob_begin(g); break;
    case 2u: seahorse_acid_blob_first_flight(g); break;
    case 4u: seahorse_acid_blob_hop(g); break;
    default: break;
    }
    take_shot_hits(g);
    if (!g->n) {
        if (!g->z) {
            seahorse_acid_check_broken_by_shot(g);
            if (g->c) {
                set_obj8(g, OBJ_STEP, 0u);
                set_obj8(g, OBJ_STATE, 4u);
                return;
            }
        }
        hurt_player_on_touch(g);
        if (!g->z) {
            set_ram16(g, 0u, 0u);
            seahorse_acid_spawn_droplet(g);
            set_ram16(g, 0u, 4u);
            seahorse_acid_spawn_droplet(g);
            set_ram16(g, 0u, 0xFFFCu);
            seahorse_acid_spawn_droplet(g);
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_STEP, 0u);
        }
        draw_on_screen(g);
        step_anim(g);
        return;
    }
    seahorse_acid_break_apart(g);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(seahorse_acid_blob_begin) {
    set_obj8(g, OBJ_X_SPEED + 1u, 0xFCu);
    if ((obj8(g, OBJ_ATTR) & 0x40u) != 0u) {
        set_obj8(g, OBJ_X_SPEED + 1u, 0u - obj8(g, OBJ_X_SPEED + 1u));
    }
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_STEP, 0u);
    start_anim(g, 2u);
}

ROUTINE(seahorse_acid_blob_first_flight) {
    seahorse_acid_blob_first_flight_move(g);
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(seahorse_acid_blob_first_flight_move) {
    move_brake_both(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) == 0u) {
            if (obj16(g, OBJ_X_SPEED) != 0u) {
                if ((obj16(g, OBJ_X_SPEED) & 0x8000u) == 0u) {
                    add_obj16(g, OBJ_X_SPEED, -16);
                } else {
                    add_obj16(g, OBJ_X_SPEED, 16);
                }
            }
            return;
        }
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x40u);
        set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
        set_ram16(g, 0u, 0u);
        seahorse_acid_spawn_droplet(g);
        set_ram16(g, 0u, 4u);
        seahorse_acid_spawn_droplet(g);
        set_ram16(g, 0u, 0xFFFCu);
        seahorse_acid_spawn_droplet(g);
        return;
    }
    set_ram16(g, 0u, 0u);
    seahorse_acid_spawn_droplet(g);
    set_ram16(g, 0u, 4u);
    seahorse_acid_spawn_droplet(g);
    set_ram16(g, 0u, 0xFFFCu);
    seahorse_acid_spawn_droplet(g);
    add_obj16(g, OBJ_Y, 9);
    set_obj8(g, 0x39u, 0xBBu);
    seahorse_acid_spawn_splash(g);
    add_obj16(g, OBJ_Y, -9);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    if (obj8(g, 0x36u) == 0u) {
        set_obj16(g, OBJ_Y_SPEED, 0x0480u);
        set_obj16(g, OBJ_X_SPEED, 0x0150u);
        if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
            set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
        }
    }
}

ROUTINE(seahorse_acid_blob_hop) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: seahorse_acid_blob_hop_begin(g); break;
    case 2u: seahorse_acid_blob_hop_fly(g); break;
    case 4u: seahorse_acid_blob_hop_land(g); break;
    default: break;
    }
}

ROUTINE(seahorse_acid_blob_hop_begin) {
    if (obj8(g, 0x36u) != 0u) {
        if (((uint16_t)(ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X)) & 0x8000u) != 0u) {
            set_obj16(g, OBJ_X_SPEED, 0xFE80u);
        } else {
            set_obj16(g, OBJ_X_SPEED, 0x0180u);
        }
    }
    set_obj16(g, OBJ_Y_SPEED, 0x0480u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_STEP, 2u);
}

ROUTINE(seahorse_acid_blob_hop_fly) {
    move_brake_both(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
        set_ram16(g, 0u, 0u);
        seahorse_acid_spawn_droplet(g);
        set_ram16(g, 0u, 4u);
        seahorse_acid_spawn_droplet(g);
        set_ram16(g, 0u, 0xFFFCu);
        seahorse_acid_spawn_droplet(g);
        add_obj16(g, OBJ_Y, 9);
        set_obj8(g, 0x39u, 0xBBu);
        seahorse_acid_spawn_splash(g);
        add_obj16(g, OBJ_Y, -9);
        set_obj8(g, OBJ_STEP, 4u);
        return;
    }
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) != 0u) {
        if (obj8(g, 0x36u) != 0u) {
            set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
            set_ram16(g, 0u, 0u);
            seahorse_acid_spawn_droplet(g);
            set_ram16(g, 0u, 4u);
            seahorse_acid_spawn_droplet(g);
            set_ram16(g, 0u, 0xFFFCu);
            seahorse_acid_spawn_droplet(g);
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
            return;
        }
        set_ram16(g, 0u, 0u);
        seahorse_acid_spawn_droplet(g);
        set_ram16(g, 0u, 4u);
        seahorse_acid_spawn_droplet(g);
        set_ram16(g, 0u, 0xFFFCu);
        seahorse_acid_spawn_droplet(g);
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_STEP, 0u);
    }
}

ROUTINE(seahorse_acid_blob_hop_land) {
    set_obj8(g, OBJ_STEP, 0u);
    object_face_player(g);
    if (obj8(g, 0x36u) != 0u) {
        add_obj8(g, 0x35u, -1);
        if (obj8(g, 0x35u) == 0u) {
            set_obj8(g, OBJ_STATE, 4u);
        }
    }
}

ROUTINE(seahorse_acid_remove) {
    if (obj8(g, OBJ_STEP) != 0u) {
        spawn_explosion(g);
    }
    set_obj8(g, OBJ_STEP, 0u);
    remove_enemy(g);
}

ROUTINE(seahorse_acid_check_broken_by_shot) {
    uint16_t second = g->y;
    if (ram8(g, WRAM_HIT_SHOT_TYPE) != 0x0Du && ram8(g, WRAM_HIT_SHOT_TYPE) != 0x16u && ram8(g, WRAM_HIT_SHOT_TYPE) != 0x21u) {
        if (ram8(g, WRAM_HIT_SHOT_TYPE) == 4u) {
            seahorse_acid_break_apart(g);
            return;
        }
        if (ram8(g, WRAM_HIT_SHOT_TYPE) == 5u) {
            seahorse_acid_break_apart(g);
            return;
        }
        g->c = false;
        return;
    }
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
    set_obj8(g, 0x35u, 3u);
    do {
        set_ram8(g, 0u, 2u);
        set_a8(g, 0u);
        spawn_debris_piece(g);
        add_obj8(g, 0x35u, -1);
    } while ((obj8(g, 0x35u) & 0x80u) == 0u);
    g->y = second;
    g->c = true;
}

ROUTINE(seahorse_acid_break_apart) {
    uint16_t second = g->y;
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x2Bu);
    set_obj8(g, 0x35u, 3u);
    do {
        set_ram8(g, 0u, 2u);
        set_a8(g, 0u);
        spawn_debris_piece(g);
        add_obj8(g, 0x35u, -1);
    } while ((obj8(g, 0x35u) & 0x80u) == 0u);
    g->y = second;
    g->c = true;
}

ROUTINE(seahorse_acid_spawn_splash) {
    find_effect_slot(g);
    if (g->z) {
        set_near8(g, g->x, 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x10u);
        set_near8(g, g->x + OBJ_STATE, 1u);
        set_near8(g, g->x + OBJ_SUB_STATE, 0u);
        set_near8(g, g->x + OBJ_TILE_BASE, 0u);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, 0x39u));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_LAYER, 2u);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) - 4u);
        uint16_t own_page = g->dp;
        g->dp = g->x;
        g->a = (high_byte(g->x) << 8) | 4u;
        set_anim(g);
        g->dp = own_page;
    }
}

ROUTINE(seahorse_acid_spawn_drop) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x23u);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_PARAM, 2u);
        set_near8(g, g->x + 0x36u, obj8(g, 0x36u));
        add_obj8(g, 0x36u, 1);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        set_near16(g, g->x + OBJ_X_SPEED, obj16(g, OBJ_X_SPEED));
    }
    g->y = (uint8_t)second;
}

ROUTINE(seahorse_acid_spawn_droplet) {
    find_effect_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        set_near8(g, slot, 1u);
        set_near8(g, slot + OBJ_TYPE, 0x10u);
        set_near8(g, slot + OBJ_PARAM, 0x0Du);
        set_near8(g, slot + OBJ_SUB_STATE, 0x10u);
        set_near8(g, slot + OBJ_ATTR, obj8(g, OBJ_ATTR) & 0x70u);
        set_near16(g, slot + OBJ_X, ram16(g, 0u) + obj16(g, OBJ_X));
        set_near16(g, slot + OBJ_Y, ram16(g, 2u) + obj16(g, OBJ_Y));
        set_near16(g, slot + OBJ_X_SPEED, 0u);
        random(g);
        set_near16(g, slot + OBJ_Y_SPEED, (uint8_t)g->a + 0x0100u);
    }
}
