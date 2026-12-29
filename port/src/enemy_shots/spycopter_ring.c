#include "helpers.h"

ROUTINE(update_spycopter_ring) {
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_STATE)) {
    case 0u: spycopter_ring_start(g); break;
    case 2u: spycopter_ring_run(g); break;
    case 4u: spycopter_ring_remove(g); break;
    case 6u: spycopter_ring_caught(g); break;
    case 8u: spycopter_ring_resume(g); break;
    case 0x0Au: spycopter_ring_stunned(g); break;
    default: break;
    }
}

ROUTINE(spycopter_ring_start) {
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_HEALTH, 0x0Cu);
    set_obj8(g, OBJ_DAMAGE, 0u);
    set_obj8(g, OBJ_WEAKNESS, 3u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    start_anim(g, 1u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_ACCEL, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SPYCOPTER_RING_START_DATA);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(spycopter_ring_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            spycopter_ring_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(spycopter_ring_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    spycopter_ring_run(g);
}

ROUTINE(spycopter_ring_stunned) {
    if (near8(g, obj16(g, 0x3Eu) + OBJ_STATE) != 4u) {
        g->y = (uint8_t)g->y;
        run_enemy_stun(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    g->y = (uint8_t)g->y;
}

ROUTINE(spycopter_ring_run) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_GROUP));
    step_anim(g);
    uint16_t second = g->y;
    check_far_off_screen(g);
    uint8_t index = 0u;
    if (g->c) {
        index = second;
    } else if (near8(g, obj16(g, 0x3Eu) + OBJ_STATE) == 4u) {
        index = second;
    } else {
        g->y = (uint8_t)second;
        take_shot_hits(g);
        uint16_t second_2 = g->y;
        if (!g->z) {
            if (g->n) {
                set_obj8(g, OBJ_STATE, 4u);
                set_obj8(g, OBJ_SUB_STATE, 0u);
                return;
            }
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
        }
        draw_on_screen(g);
        if (obj8(g, OBJ_VISIBLE) != 0u) {
            return;
        }
        index = second_2;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    g->y = index;
}

ROUTINE(spycopter_ring_remove) {
    if (obj8(g, OBJ_SUB_STATE) != 0u) {
        remove_enemy(g);
    } else {
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_ram8(g, 0u, 2u);
        set_ram8(g, 1u, 0x2Bu);
        set_a8(g, 8u);
        spawn_debris_piece(g);
        set_a8(g, 9u);
        spawn_debris_piece(g);
        spawn_explosion(g);
    }
}

ROUTINE(copy_parent_position_unused) {
    set_obj16(g, OBJ_Y, near16(g, obj16(g, 0x3Eu) + OBJ_Y));
    set_obj16(g, OBJ_X, near16(g, obj16(g, 0x3Eu) + OBJ_X));
}
