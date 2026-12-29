#include "helpers.h"

ROUTINE(update_gravity_well_lift) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: gravity_well_lift_start(g); break;
    case 2u: gravity_well_lift_run(g); break;
    case 4u: gravity_well_lift_remove(g); break;
    case 6u: gravity_well_lift_rise_while_caught(g); break;
    case 8u: gravity_well_lift_wait_at_top(g); break;
    case 0x0Au: gravity_well_lift_stunned(g); break;
    default: break;
    }
}

ROUTINE(gravity_well_lift_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, 0x36u, obj16(g, OBJ_Y));
    set_obj16(g, OBJ_HITBOX, (uint16_t)GRAVITY_WELL_LIFT_START_DATA);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, 0x35u, 0u);
    g->a = (high_byte((uint16_t)GRAVITY_WELL_LIFT_START_DATA) << 8) | 0u;
    set_anim(g);
}

ROUTINE(gravity_well_lift_rise_while_caught) {
    draw_on_screen(g);
    step_anim(g);
    run_gravity_well_catch(g);
    if (obj8(g, 0x35u) == 0u) {
        start_anim(g, 1u);
        set_obj16(g, OBJ_Y_SPEED, 0x00C0u);
        add_obj8(g, 0x35u, 1);
        set_obj8(g, 0x34u, 0x3Cu);
        return;
    }
    gravity_well_lift_push_player(g);
    if ((obj8(g, OBJ_CONTACT) & 1u) != 0u) {
        carry_player(g);
    }
    gravity_well_lift_check_top(g);
    if (g->z) {
        move_object(g);
    }
}

ROUTINE(gravity_well_lift_wait_at_top) {
    draw_on_screen(g);
    step_anim(g);
    gravity_well_lift_push_player(g);
    uint16_t second = g->y;
    if ((obj8(g, OBJ_CONTACT) & 1u) != 0u) {
        carry_player(g);
    }
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    add_obj8(g, 0x34u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x34u) != 0u) {
        index = second;
    } else {
        start_anim(g, 0u);
        set_obj8(g, OBJ_STATE, 2u);
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj16(g, OBJ_Y_SPEED, 0xFF20u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(gravity_well_lift_stunned) {
    run_enemy_stun(g);
}

ROUTINE(gravity_well_lift_run) {
    draw_on_screen(g);
    step_anim(g);
    set_obj8(g, 0x35u, 0u);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: gravity_well_lift_rest(g); break;
    case 2u: gravity_well_lift_sink(g); break;
    default: break;
    }
}

ROUTINE(gravity_well_lift_remove) {
    remove_and_respawn(g);
}

ROUTINE(gravity_well_lift_rest) {
    gravity_well_lift_push_player(g);
    if ((obj8(g, OBJ_CONTACT) & 1u) != 0u) {
        carry_player(g);
    }
}

ROUTINE(gravity_well_lift_sink) {
    gravity_well_lift_push_player(g);
    move_object(g);
    if ((obj8(g, OBJ_CONTACT) & 1u) != 0u) {
        carry_player(g);
    }
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 0u);
    }
}

ROUTINE(gravity_well_lift_check_top) {
    if ((int16_t)((obj16(g, 0x36u) - obj16(g, OBJ_Y)) - 0x00C0u) >= 0) {
        set_obj8(g, 0x33u, obj8(g, 0x33u) & 0xBFu);
        g->z = false;
        return;
    }
    set_obj8(g, 0x33u, obj8(g, 0x33u) | 0x40u);
    g->z = true;
}

ROUTINE(gravity_well_lift_push_player) {
    set_obj8(g, OBJ_CONTACT, 0x80u);
    set_a8(g, 0x80u);
    push_player_out(g);
}
