#include "helpers.h"

ROUTINE(update_drimole) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: drimole_start(g); break;
    case 2u: drimole_run(g); break;
    case 4u: drimole_remove(g); break;
    case 6u: drimole_caught(g); break;
    case 8u: drimole_resume(g); break;
    case 0x0Au: drimole_stunned(g); break;
    default: break;
    }
}

ROUTINE(drimole_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_INVULNERABLE, 1u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    start_anim(g, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, 0x36u, 0u);
    set_obj8(g, 0x37u, 0u);
    set_obj8(g, 0x3Bu, 0u);
    drimole_check_shot_slots(g);
    if (!g->z) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        return;
    }
    drimole_spawn_body(g);
    add_obj16(g, OBJ_Y, 8);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)DRIMOLE_START_DATA);
}

ROUTINE(drimole_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            drimole_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(drimole_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    drimole_run(g);
}

ROUTINE(drimole_stunned) {
    run_enemy_stun(g);
}

ROUTINE(drimole_run) {
    draw_on_screen(g);
    take_shot_hits(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: drimole_begin(g); break;
    case 2u: drimole_watch_body(g); break;
    default: break;
    }
}

ROUTINE(drimole_remove) {
    drimole_blink_out(g);
    if (obj8(g, 0x36u) == 0u) {
        set_obj8(g, 0x3Bu, 2u);
        remove_and_respawn(g);
    }
}

ROUTINE(drimole_begin) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(drimole_watch_body) {
    set_obj8(g, OBJ_ATTR, near8(g, obj16(g, 0x3Eu) + OBJ_ATTR));
    if (near8(g, obj16(g, 0x3Eu) + OBJ_STATE) == 4u) {
        set_obj8(g, 0x36u, 0x60u);
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
    g->y = (uint8_t)g->y;
}

ROUTINE(drimole_spawn_body) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x14u);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_HEALTH, obj8(g, OBJ_HEALTH));
        set_near8(g, g->x + OBJ_DAMAGE, obj8(g, OBJ_DAMAGE));
        set_near8(g, g->x + OBJ_PARAM, 0u);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        set_near16(g, g->x + 0x3Eu, g->dp);
        set_near16(g, g->x + 0x3Cu, g->dp);
        set_obj16(g, 0x3Eu, g->x);
    }
    g->y = (uint8_t)second;
}

ROUTINE(drimole_blink_out) {
    set_obj8(g, 0x3Bu, 0u);
    if ((int8_t)(obj8(g, 0x36u) - 0x20u) < 0) {
        if ((int8_t)(obj8(g, 0x36u) - 0x10u) >= 0) {
            if ((obj8(g, 0x36u) & 3u) == 0u) {
                set_obj8(g, 0x3Bu, 1u);
                draw_on_screen(g);
            }
        } else if ((obj8(g, 0x36u) & 7u) == 0u) {
            set_obj8(g, 0x3Bu, 1u);
            draw_on_screen(g);
        }
        add_obj8(g, 0x36u, -1);
        return;
    }
    if ((obj8(g, 0x36u) & 1u) != 0u) {
        add_obj8(g, 0x36u, -1);
        return;
    }
    set_obj8(g, 0x3Bu, 1u);
    draw_on_screen(g);
    add_obj8(g, 0x36u, -1);
}

ROUTINE(drimole_check_shot_slots) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint16_t slot = g->x;
    if (!g->z) {
        set_obj8(g, 0x36u, 1u);
        g->y = (uint8_t)second;
        g->z = false;
        return;
    }
    add_obj8(g, 0x37u, 1);
    if (obj8(g, 0x37u) != 4u) {
        set_near8(g, slot, near8(g, slot) + 1u);
        drimole_check_shot_slots(g);
        set_near8(g, slot, 0u);
    }
    g->y = (uint8_t)second;
    g->z = obj8(g, 0x36u) == 0u;
}
