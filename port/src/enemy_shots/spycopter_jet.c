#include "helpers.h"

ROUTINE(update_spycopter_jet) {
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_STATE)) {
    case 0u: spycopter_jet_start(g); break;
    case 2u: spycopter_jet_run(g); break;
    case 4u: spycopter_jet_remove(g); break;
    case 6u: spycopter_jet_caught(g); break;
    case 8u: spycopter_jet_resume(g); break;
    case 0x0Au: spycopter_jet_stunned(g); break;
    default: break;
    }
}

ROUTINE(spycopter_jet_start) {
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_DAMAGE, 3u);
    set_obj8(g, OBJ_HEALTH, 1u);
    set_obj8(g, OBJ_INVULNERABLE, 1u);
    set_obj8(g, 0x3Au, 2u);
    start_anim(g, 3u);
    set_obj8(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_X_SPEED + 1u, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_PARAM) & 0x80u) != 0u) {
        spycopter_jet_start_lasting(g);
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x39u, 7u);
        set_obj16(g, OBJ_HITBOX, (uint16_t)SPYCOPTER_JET_START_DATA);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(spycopter_jet_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            spycopter_jet_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(spycopter_jet_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    spycopter_jet_run(g);
}

ROUTINE(spycopter_jet_stunned) {
    run_enemy_stun(g);
}

ROUTINE(spycopter_jet_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: spycopter_jet_short_burn(g); break;
    case 2u: spycopter_jet_lasting_burn(g); break;
    default: break;
    }
    uint16_t value = obj16(g, 0x3Eu);
    uint16_t second_3 = g->y;
    g->x = value;
    spycopter_jet_follow_owner(g);
    uint16_t index = 0u;
    uint16_t index_2 = 0u;
    if (near8(g, value + OBJ_STATE) == 4u) {
        index = second_3;
    } else if (near8(g, value + OBJ_VISIBLE) == 0u) {
        index = second_3;
    } else {
        step_anim(g);
        uint16_t second_2 = g->y;
        check_far_off_screen(g);
        if (!g->c) {
            hurt_player_on_touch(g);
            uint16_t second = g->y;
            draw_on_screen(g);
            index_2 = second;
            g->y = (uint8_t)index_2;
            return;
        }
        index = second_2;
    }
    set_obj8(g, OBJ_STATE, 4u);
    index_2 = index;
    g->y = (uint8_t)index_2;
}

ROUTINE(spycopter_jet_short_burn) {
    spycopter_jet_check_owner_falling(g);
    add_obj8(g, 0x39u, -1);
    if (obj8(g, 0x39u) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(spycopter_jet_lasting_burn) {
    uint8_t value = obj8(g, 0x38u);
    uint8_t attr = near8(g, obj16(g, 0x3Eu) + OBJ_ATTR);
    if (attr != value) {
        set_obj8(g, 0x38u, attr);
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
    }
    g->y = (uint8_t)g->y;
    spycopter_jet_flicker(g);
    g->c = attr >= value;
}

ROUTINE(spycopter_jet_remove) {
    remove_enemy(g);
}

ROUTINE(spycopter_jet_start_lasting) {
    set_obj8(g, 0x39u, 5u);
    if ((obj8(g, OBJ_PARAM) & 1u) != 0u) {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x80u);
    }
    set_obj8(g, 0x38u, near8(g, obj16(g, 0x3Eu) + OBJ_ATTR) ^ 0x40u);
    spycopter_jet_set_frame_box(g);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(spycopter_jet_check_owner_falling) {
    if (near8(g, obj16(g, 0x3Eu) + OBJ_SUB_STATE) >= 4u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(spycopter_jet_flicker) {
    add_obj8(g, 0x39u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x39u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x39u, 6u);
        if ((int8_t)(obj8(g, 0x3Au) - 3u) >= 0) {
            set_obj8(g, 0x3Au, 0u);
        } else {
            add_obj8(g, 0x3Au, 1);
        }
        spycopter_jet_set_frame_box(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(spycopter_jet_set_frame_box) {
    start_anim(g, rom8(g, SPYCOPTER_JET_SET_FRAME_BOX_DATA_2 + obj8(g, 0x3Au)));
    set_obj16(g, OBJ_HITBOX, rom16(g, SPYCOPTER_JET_SET_FRAME_BOX_DATA + (uint8_t)(obj8(g, OBJ_PARAM) << 1)));
}

ROUTINE(spycopter_jet_follow_owner) {
    uint16_t x_sub = near16(g, g->x + OBJ_X_SUB);
    set_obj16(g, OBJ_X_SUB, (x_sub + near16(g, g->x + OBJ_X_SPEED)) + (g->c ? 1u : 0u));
    uint8_t value = 0u;
    if ((near8(g, g->x + OBJ_X_SPEED + 1u) & 0x80u) == 0u) {
        value = 0u;
    } else {
        value = 0xFFu;
    }
    uint8_t value_3 = (value + near8(g, g->x + OBJ_X + 1u)) + (((uint32_t)x_sub + near16(g, g->x + OBJ_X_SPEED) + (g->c ? 1u : 0u) > 0xFFFFu) ? 1u : 0u);
    set_obj8(g, OBJ_X + 1u, value_3);
    uint16_t y_sub = near16(g, g->x + OBJ_Y_SUB);
    set_obj16(g, OBJ_Y_SUB, y_sub - near16(g, g->x + OBJ_Y_SPEED));
    set_ram8(g, 0u, 0u);
    if ((near8(g, g->x + OBJ_Y_SPEED + 1u) & 0x80u) != 0u) {
        add_ram8(g, 0u, -1);
    }
    uint8_t value_2 = (near8(g, g->x + OBJ_Y + 1u) - ram8(g, 0u)) - ((y_sub < near16(g, g->x + OBJ_Y_SPEED)) ? 1u : 0u);
    set_obj8(g, OBJ_Y + 1u, value_2);
}
