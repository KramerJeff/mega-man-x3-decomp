#include "helpers.h"

ROUTINE(update_ganseki_carrier_shot) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: ganseki_carrier_shot_start(g); break;
    case 2u: ganseki_carrier_shot_run(g); break;
    case 4u: ganseki_carrier_shot_remove(g); break;
    case 6u: ganseki_carrier_shot_caught(g); break;
    case 8u: ganseki_carrier_shot_resume(g); break;
    case 0x0Au: ganseki_carrier_shot_stunned(g); break;
    default: break;
    }
}

ROUTINE(ganseki_carrier_shot_start) {
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    switch ((uint8_t)(obj8(g, OBJ_PARAM) << 1)) {
    case 0u: ganseki_carrier_missile_start(g); break;
    case 2u: ganseki_carrier_claw_start(g); break;
    default: break;
    }
}

ROUTINE(ganseki_carrier_missile_start) {
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_HEALTH, 1u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_WEAKNESS, 3u);
    set_obj8(g, 0x36u, 0x3Cu);
    uint16_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value = 0xFD00u;
    } else {
        value = 0x0300u;
    }
    set_obj16(g, OBJ_X_SPEED, value);
    set_obj16(g, OBJ_HITBOX, (uint16_t)GANSEKI_CARRIER_MISSILE_START_DATA);
    g->a = (high_byte((uint16_t)GANSEKI_CARRIER_MISSILE_START_DATA) << 8) | 0x0Eu;
    set_anim(g);
}

ROUTINE(ganseki_carrier_claw_start) {
    set_obj8(g, OBJ_LAYER, 8u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 2u);
    set_obj8(g, 0x35u, 0u);
    set_obj8(g, OBJ_WEAKNESS, 3u);
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x40u);
    start_anim(g, obj8(g, 0x34u));
}

ROUTINE(ganseki_carrier_shot_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            ganseki_carrier_shot_run(g);
            return;
        }
    }
    check_far_off_screen(g);
    if (!g->c) {
        set_obj8(g, OBJ_VISIBLE, 1u);
    }
    run_gravity_well_catch(g);
}

ROUTINE(ganseki_carrier_shot_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    ganseki_carrier_shot_run(g);
}

ROUTINE(ganseki_carrier_shot_stunned) {
    run_enemy_stun(g);
}

ROUTINE(ganseki_carrier_shot_run) {
    draw_on_screen(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: ganseki_carrier_missile_fly(g); break;
    case 2u: ganseki_carrier_claw_run(g); break;
    default: break;
    }
    step_anim(g);
}

ROUTINE(ganseki_carrier_shot_end_quietly_unused) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(ganseki_carrier_shot_end_unused) {
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(ganseki_carrier_missile_fly) {
    add_obj8(g, 0x36u, -1);
    uint8_t index_2 = 0u;
    if (obj8(g, 0x36u) == 0u) {
        index_2 = (uint8_t)g->y;
    } else {
        move_object(g);
        collide_terrain(g);
        if (obj8(g, OBJ_TERRAIN_TOUCH) != 0u) {
            index_2 = (uint8_t)g->y;
        } else {
            hurt_player_on_touch(g);
            if (g->z) {
                uint8_t index = 0u;
                if ((ram8(g, WRAM_FRAME_COUNTER) & 7u) != 0u) {
                    index = (uint8_t)g->y;
                } else {
                    ganseki_carrier_missile_spawn_smoke(g);
                    index = (uint8_t)g->y;
                }
                g->y = index;
                return;
            }
            index_2 = (uint8_t)g->y;
        }
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    g->y = index_2;
}

ROUTINE(ganseki_carrier_claw_run) {
    if (near8(g, obj16(g, 0x3Eu)) != 0u && near8(g, obj16(g, 0x3Eu) + OBJ_STATE) != 4u) {
        g->y = (uint8_t)g->y;
        switch (obj8(g, OBJ_STEP)) {
        case 0u: ganseki_carrier_claw_wait_for_release(g); break;
        case 2u: ganseki_carrier_claw_open(g); break;
        case 4u: ganseki_carrier_claw_stay_open(g); break;
        default: break;
        }
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    g->y = (uint8_t)g->y;
}

ROUTINE(ganseki_carrier_claw_wait_for_release) {
    uint8_t index = 0u;
    if (obj8(g, 0x35u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, 0x34u, 2);
        start_anim(g, obj8(g, 0x34u));
        set_obj8(g, OBJ_STEP, 2u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(ganseki_carrier_claw_open) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        start_anim(g, 0x0Cu);
        set_obj8(g, OBJ_STEP, 4u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(ganseki_carrier_claw_stay_open) {
    (void)g;
}

ROUTINE(ganseki_carrier_shot_remove) {
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        spawn_explosion(g);
    }
    remove_enemy(g);
}

ROUTINE(ganseki_carrier_missile_spawn_smoke) {
    find_effect_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x10u);
        set_near8(g, g->x + OBJ_STATE, 1u);
        set_near8(g, g->x + OBJ_SUB_STATE, 0x10u);
        set_near8(g, g->x + OBJ_STEP, 0u);
        set_near8(g, g->x + OBJ_TILE_BASE, 0u);
        set_near8(g, g->x + OBJ_ATTR, 0x24u);
        set_near8(g, g->x + OBJ_SPRITE_SET, 0x17u);
        set_near8(g, g->x + OBJ_LAYER, 2u);
        uint16_t index = 0u;
        if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
            index = 0u;
        } else {
            index = 2u;
        }
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X) + rom16(g, GANSEKI_CARRIER_MISSILE_SPAWN_SMOKE_DATA + index));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        set_near16(g, g->x + OBJ_Y_SPEED, 0x0050u);
        set_near16(g, g->x + OBJ_X_SPEED, 0u);
        uint16_t own_page = g->dp;
        g->dp = g->x;
        g->a = (high_byte(g->x) << 8) | 0u;
        set_anim(g);
        g->dp = own_page;
    }
}
