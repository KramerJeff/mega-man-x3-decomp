#include "helpers.h"

ROUTINE(update_worm_seeker_claw) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: worm_seeker_claw_start(g); break;
    case 2u: worm_seeker_claw_run(g); break;
    case 4u: worm_seeker_claw_remove(g); break;
    case 6u: worm_seeker_claw_caught(g); break;
    case 8u: worm_seeker_claw_resume(g); break;
    case 0x0Au: worm_seeker_claw_stunned(g); break;
    default: break;
    }
}

ROUTINE(worm_seeker_claw_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    set_obj8(g, OBJ_HEALTH, 0x0Au);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    uint16_t value = 0u;
    if ((obj8(g, OBJ_STEP) & 1u) != 0u) {
        value = 0x00E0u;
    } else {
        value = 0xFF20u;
    }
    set_obj16(g, OBJ_X_SPEED, value);
    set_obj16(g, OBJ_Y_SPEED, 0x0080u);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)WORM_SEEKER_FRAME_TILES);
    set_obj16(g, OBJ_HITBOX, (uint16_t)WORM_SEEKER_CLAW_START_DATA);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, 0x36u, 8u);
    g->a = (high_byte((uint16_t)WORM_SEEKER_CLAW_START_DATA) << 8) | 1u;
    set_anim(g);
    load_frame_tiles(g);
}

ROUTINE(worm_seeker_claw_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            worm_seeker_claw_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(worm_seeker_claw_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    worm_seeker_claw_run(g);
}

ROUTINE(worm_seeker_claw_stunned) {
    run_enemy_stun(g);
}

ROUTINE(worm_seeker_claw_remove) {
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        spawn_explosion(g);
    }
    remove_enemy(g);
}

ROUTINE(worm_seeker_claw_run) {
    uint16_t second = g->y;
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    draw_on_screen(g);
    move_brake_both_signed(g);
    uint16_t index = 0u;
    uint8_t index_2 = 0u;
    if (near8(g, obj16(g, 0x3Eu)) == 0u) {
        index = second;
    } else if (near8(g, obj16(g, 0x3Eu) + OBJ_STATE) == 4u) {
        index = second;
    } else {
        g->y = (uint8_t)second;
        hurt_player_on_touch(g);
        if (!g->z) {
            index = g->y;
        } else {
            take_shot_hits(g);
            if (g->n) {
                index = g->y;
            } else {
                if (!g->z) {
                    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
                }
                collide_terrain_walls(g);
                if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) != 0u) {
                    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
                        set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
                        add_obj8(g, 0x36u, -1);
                        if (obj8(g, 0x36u) == 0u) {
                            index = g->y;
                            set_obj8(g, OBJ_STATE, 4u);
                            set_obj8(g, OBJ_SUB_STATE, 0u);
                            index_2 = index;
                        } else {
                            index_2 = (uint8_t)g->y;
                        }
                        g->y = index_2;
                        return;
                    }
                } else if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
                    index_2 = (uint8_t)g->y;
                    g->y = index_2;
                    return;
                }
                set_obj16(g, OBJ_Y_SPEED, 0u - obj16(g, OBJ_Y_SPEED));
                if (obj8(g, 0x36u) == 8u) {
                    if (obj16(g, OBJ_PARAM) == 0u) {
                        set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
                    } else {
                        set_ram16(g, 0u, obj16(g, OBJ_Y_SPEED) >> 1);
                        set_obj16(g, OBJ_Y_SPEED, (obj16(g, OBJ_Y_SPEED) >> 2) + ram16(g, 0u));
                    }
                }
                add_obj8(g, 0x36u, -1);
                if (obj8(g, 0x36u) != 0u) {
                    index_2 = (uint8_t)g->y;
                    g->y = index_2;
                    return;
                }
                index = g->y;
            }
        }
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    index_2 = index;
    g->y = index_2;
}
