#include "helpers.h"

#define WING_OWNER 0x3Eu

ROUTINE(update_tombort_shot) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: tombort_shot_start(g); break;
    case 2u: tombort_shot_run(g); break;
    case 4u: tombort_shot_remove(g); break;
    case 6u: tombort_shot_caught(g); break;
    case 8u: tombort_shot_resume(g); break;
    case 0x0Au: tombort_shot_stunned(g); break;
    default: break;
    }
}

ROUTINE(tombort_shot_start) {
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_HEALTH, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 2u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: tombort_bullet_start(g); break;
    case 2u: tombort_attached_wing_start(g); break;
    case 4u: tombort_wing_scrap_start(g); break;
    default: break;
    }
}

ROUTINE(tombort_bullet_start) {
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)(obj8(g, OBJ_PARAM) << 2)) << 1);
    set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)(obj8(g, OBJ_PARAM) << 2)) << 1);
    set_obj16(g, OBJ_HITBOX, (uint16_t)TOMBORT_BULLET_START_DATA);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    g->a = (high_byte((uint16_t)TOMBORT_BULLET_START_DATA) << 8) | 0x0Au;
    set_anim(g);
}

ROUTINE(tombort_attached_wing_start) {
    set_obj8(g, OBJ_LAYER, 0u);
    start_anim(g, 0u);
}

ROUTINE(tombort_wing_scrap_start) {
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)(obj8(g, OBJ_PARAM) << 2)) << 1);
    set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)(obj8(g, OBJ_PARAM) << 2)) << 1);
    g->a = (high_byte(obj16(g, OBJ_Y_SPEED)) << 8) | 2u;
    set_anim(g);
    set_obj8(g, 0x35u, 0x60u);
    random(g);
    set_obj8(g, 0x34u, ram8(g, WRAM_RANDOM_SEED) & 0x1Fu);
}

ROUTINE(tombort_shot_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            tombort_shot_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(tombort_shot_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    tombort_shot_run(g);
}

ROUTINE(tombort_shot_stunned) {
    run_enemy_stun(g);
}

ROUTINE(tombort_shot_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: tombort_bullet_fly(g); break;
    case 2u: tombort_attached_wing_follow(g); break;
    case 4u: tombort_wing_scrap_scatter(g); break;
    case 6u: tombort_wing_scrap_flutter(g); break;
    default: break;
    }
}

ROUTINE(tombort_shot_remove) {
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        spawn_explosion(g);
    }
    remove_enemy(g);
}

ROUTINE(tombort_bullet_fly) {
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 1u);
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    move_brake_both_signed(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x0Fu) == 0u) {
        hurt_player_on_touch(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(tombort_shot_end) {
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(tombort_attached_wing_follow) {
    draw_on_screen(g);
    step_anim(g);
    tombort_attached_wing_check_player_far(g);
    if (g->z) {
        uint16_t owner = obj16(g, WING_OWNER);
        set_obj16(g, OBJ_X, near16(g, owner + OBJ_X));
        set_obj16(g, OBJ_Y, near16(g, owner + OBJ_Y));
        set_obj8(g, OBJ_ATTR, near8(g, owner + OBJ_ATTR));
        if (near8(g, owner + OBJ_STATE) != 4u) {
            return;
        }
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
}

ROUTINE(tombort_wing_scrap_scatter) {
    draw_on_screen(g);
    move_brake_both_signed(g);
    add_obj8(g, 0x34u, -1);
    if (obj8(g, 0x34u) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj16(g, OBJ_Y_SPEED, 0xFF00u);
        set_obj8(g, OBJ_Y_ACCEL, 0xFBu);
        set_obj8(g, OBJ_X_ACCEL, 0x20u);
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xBFu);
        random(g);
        if ((ram8(g, WRAM_RANDOM_SEED) & 1u) == 0u) {
            set_obj8(g, OBJ_X_ACCEL, 0u - obj8(g, OBJ_X_ACCEL));
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x40u);
        }
    }
}

ROUTINE(tombort_wing_scrap_flutter) {
    move_brake_both_signed(g);
    tombort_wing_scrap_count_down(g);
    uint16_t value = 0u;
    if ((obj16(g, OBJ_X_SPEED) & 0x8000u) == 0u) {
        value = obj16(g, OBJ_X_SPEED);
    } else {
        value = 0u - obj16(g, OBJ_X_SPEED);
    }
    if ((int16_t)(value - 0x0400u) >= 0) {
        set_obj8(g, OBJ_X_ACCEL, obj8(g, OBJ_X_ACCEL) ^ 0xFFu);
    }
    uint16_t value_2 = 0u;
    if ((obj16(g, OBJ_X_SPEED) & 0x8000u) == 0u) {
        value_2 = obj16(g, OBJ_X_SPEED);
    } else {
        value_2 = 0u - obj16(g, OBJ_X_SPEED);
    }
    if ((int16_t)(value_2 - 0x0010u) < 0) {
        set_obj16(g, OBJ_Y_SPEED, 0xFF00u);
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
    }
    uint8_t value_3 = 0u;
    if ((int16_t)(obj16(g, OBJ_Y_SPEED) - 0xFFF0u) >= 0) {
        value_3 = 8u;
    } else if ((int16_t)(obj16(g, OBJ_Y_SPEED) - 0xFFB0u) >= 0) {
        value_3 = 3u;
    } else {
        value_3 = 2u;
    }
    g->a = (obj8(g, OBJ_Y_SPEED + 1u) << 8) | value_3;
    set_anim(g);
}

ROUTINE(tombort_wing_scrap_count_down) {
    add_obj8(g, 0x35u, -1);
    if (obj8(g, 0x35u) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        return;
    }
    if ((int8_t)(obj8(g, 0x35u) - 0x30u) < 0) {
        if ((int8_t)(obj8(g, 0x35u) - 0x20u) >= 0) {
            if ((obj8(g, 0x35u) & 1u) == 0u) {
                draw_on_screen(g);
            }
        } else {
            if (((uint8_t)(obj8(g, 0x35u) - obj8(g, OBJ_GROUP)) & 0x80u) == 0u) {
                if ((obj8(g, 0x35u) & 3u) != 0u) {
                    return;
                }
            } else if ((obj8(g, 0x35u) & 7u) != 0u) {
                return;
            }
            draw_on_screen(g);
        }
        return;
    }
    draw_on_screen(g);
}

ROUTINE(tombort_attached_wing_check_player_far) {
    uint16_t value = 0u;
    if (((uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X)) & 0x8000u) == 0u) {
        value = obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X);
    } else {
        value = 0u - (obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X));
    }
    if ((int16_t)(value - 0x0140u) < 0) {
        uint16_t value_2 = 0u;
        if (((uint16_t)(obj16(g, OBJ_Y) - ram16(g, WRAM_PLAYER_Y)) & 0x8000u) == 0u) {
            value_2 = obj16(g, OBJ_Y) - ram16(g, WRAM_PLAYER_Y);
        } else {
            value_2 = 0u - (obj16(g, OBJ_Y) - ram16(g, WRAM_PLAYER_Y));
        }
        if ((int16_t)(value_2 - 0x0140u) < 0) {
            g->z = true;
            return;
        }
    }
    g->z = false;
}
