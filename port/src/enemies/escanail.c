#include "helpers.h"

ROUTINE(update_escanail) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: escanail_start(g); break;
    case 2u: escanail_run(g); break;
    case 4u: escanail_remove(g); break;
    case 6u: escanail_caught(g); break;
    case 8u: escanail_resume(g); break;
    case 0x0Au: escanail_stunned(g); break;
    default: break;
    }
}

ROUTINE(escanail_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    set_obj8(g, OBJ_ATTR, (obj8(g, OBJ_PARAM) & 0xF0u) | obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    set_obj16(g, OBJ_HITBOX, (uint16_t)ESCANAIL_START_DATA);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, 0x34u, 0x78u);
    set_obj8(g, 0x35u, 0u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    g->a = (high_byte((uint16_t)ESCANAIL_START_DATA) << 8) | 4u;
    set_anim(g);
}

ROUTINE(escanail_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            escanail_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(escanail_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    escanail_run(g);
}

ROUTINE(escanail_stunned) {
    run_enemy_stun(g);
    if (obj8(g, OBJ_STATE) == 4u) {
        set_obj8(g, OBJ_STATE, 2u);
        set_obj8(g, OBJ_HEALTH, 1u);
    }
    uint8_t index = 0u;
    if (obj8(g, 0x35u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_CONTACT, 0x80u);
        set_a8(g, 0x80u);
        push_player_out(g);
        uint16_t second = g->y;
        if ((obj8(g, OBJ_CONTACT) & 1u) == 0u) {
            index = (uint8_t)g->y;
        } else {
            carry_player(g);
            index = second;
        }
    }
    g->y = index;
}

ROUTINE(escanail_run) {
    uint16_t second = g->y;
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    draw_on_screen(g);
    check_far_off_screen(g);
    uint8_t index_4 = 0u;
    if (!g->c) {
        uint8_t index = 0u;
        if (obj8(g, 0x35u) == 0u) {
            index = second;
        } else {
            set_obj8(g, OBJ_CONTACT, 0x80u);
            set_a8(g, 0x80u);
            push_player_out(g);
            index = (uint8_t)g->y;
        }
        g->y = index;
        switch (obj8(g, OBJ_SUB_STATE)) {
        case 0u: escanail_wait_high(g); break;
        case 2u: escanail_slide_down(g); break;
        case 4u: escanail_wait_low(g); break;
        case 6u: escanail_climb(g); break;
        case 8u: escanail_nothing(g); break;
        default: break;
        }
        uint16_t second_2 = g->y;
        if ((obj8(g, OBJ_CONTACT) & 0x7Fu) != 0u) {
            carry_player(g);
        }
        uint8_t index_2 = 0u;
        if (obj8(g, 0x35u) != 0u) {
            index_2 = second_2;
        } else {
            hurt_player_on_touch(g);
            index_2 = (uint8_t)g->y;
        }
        g->y = index_2;
        take_shot_hits(g);
        uint8_t index_3 = 0u;
        if (g->z) {
            index_3 = (uint8_t)g->y;
        } else {
            if (g->n) {
                index_4 = (uint8_t)g->y;
                set_obj8(g, OBJ_STATE, 4u);
                g->y = index_4;
                return;
            }
            escanail_check_shell(g);
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
            index_3 = (uint8_t)g->y;
        }
        g->y = index_3;
        step_anim(g);
        return;
    }
    index_4 = second;
    set_obj8(g, OBJ_STATE, 4u);
    g->y = index_4;
}

ROUTINE(escanail_remove) {
    remove_and_respawn(g);
}

ROUTINE(escanail_wait_high) {
    add_obj8(g, 0x34u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x34u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        escanail_set_move_anim(g);
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj16(g, OBJ_Y_SPEED, 0xFF00u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(escanail_slide_down) {
    move_object(g);
    escanail_check_path_end(g);
    uint8_t index = 0u;
    if (g->z) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_Y_ACCEL, 0u);
        escanail_set_move_anim(g);
        set_obj8(g, 0x34u, 0x78u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(escanail_wait_low) {
    add_obj8(g, 0x34u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x34u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        escanail_set_move_anim(g);
        set_obj8(g, OBJ_SUB_STATE, 6u);
        set_obj16(g, OBJ_Y_SPEED, 0x0040u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(escanail_climb) {
    move_object(g);
    escanail_check_path_end(g);
    uint8_t index = 0u;
    if (g->z) {
        index = (uint8_t)g->y;
    } else {
        set_obj16(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, 0x34u, 0x78u);
        escanail_set_move_anim(g);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(escanail_unused_return) {
    (void)g;
}

ROUTINE(escanail_nothing) {
    (void)g;
}

ROUTINE(escanail_set_move_anim) {
    uint8_t value = 0u;
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        value = 5u;
    } else if (obj8(g, OBJ_SUB_STATE) == 2u) {
        value = 0u;
    } else if (obj8(g, OBJ_SUB_STATE) == 4u) {
        value = 1u;
    } else {
        value = 4u;
    }
    uint8_t value_2 = 0u;
    if (obj8(g, 0x35u) == 0u) {
        value_2 = value;
    } else {
        value_2 = value + 2u;
    }
    start_anim(g, value_2);
}

ROUTINE(escanail_check_path_end) {
    escanail_probe_ahead(g);
    uint8_t index = 0u;
    if (((uint8_t)g->a & 0x7Fu) != 0u) {
        index = (uint8_t)g->y;
    } else {
        escanail_probe_wall(g);
        if (((uint8_t)g->a & 0x7Fu) != 0u) {
            g->z = true;
            return;
        }
        index = (uint8_t)g->y;
    }
    g->y = index;
    g->z = false;
}

ROUTINE(escanail_probe_ahead) {
    uint8_t value = 0u;
    if (obj8(g, OBJ_SUB_STATE) != 2u) {
        value = 0xD7u;
    } else {
        value = 0x1Au;
    }
    set_obj8(g, OBJ_PROBE_Y, value);
    uint8_t value_2 = 0u;
    if ((obj8(g, OBJ_PARAM) & 0xF0u) != 0u) {
        value_2 = 8u;
    } else {
        value_2 = 0xF8u;
    }
    set_obj8(g, OBJ_PROBE_X, value_2);
    probe_terrain_long(g);
}

ROUTINE(escanail_probe_wall) {
    uint8_t value = 0u;
    if (obj8(g, OBJ_SUB_STATE) != 2u) {
        value = 0xD7u;
    } else {
        value = 0x1Au;
    }
    set_obj8(g, OBJ_PROBE_Y, value);
    uint8_t value_2 = 0u;
    if ((obj8(g, OBJ_PARAM) & 0xF0u) != 0u) {
        value_2 = 0xFBu;
    } else {
        value_2 = 5u;
    }
    set_obj8(g, OBJ_PROBE_X, value_2);
    probe_terrain_long(g);
}

ROUTINE(escanail_check_shell) {
    uint8_t index = 0u;
    if ((int8_t)(obj8(g, OBJ_HEALTH) - 0x38u) < 0) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x35u, 1u);
        escanail_spawn_shell_scraps(g);
        escanail_set_bare_anim(g);
        set_obj16(g, OBJ_HITBOX, (uint16_t)ESCANAIL_CHECK_SHELL_DATA);
        set_obj8(g, OBJ_INVULNERABLE, 1u);
        set_obj8(g, OBJ_WEAKNESS, 1u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(escanail_spawn_shell_scraps) {
    set_ram8(g, 0u, 2u);
    set_ram8(g, 1u, 0x2Bu);
    set_a8(g, 0x0Au);
    spawn_debris_piece(g);
    set_a8(g, 0x0Bu);
    spawn_debris_piece(g);
}

ROUTINE(escanail_set_bare_anim) {
    uint8_t value = 0u;
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        value = 6u;
    } else if (obj8(g, OBJ_SUB_STATE) == 2u) {
        value = 7u;
    } else if (obj8(g, OBJ_SUB_STATE) == 4u) {
        value = 2u;
    } else if (obj8(g, OBJ_SUB_STATE) == 6u) {
        value = 3u;
    } else {
        value = 2u;
    }
    start_anim(g, value);
}

ROUTINE(escanail_unused_return_2) {
    (void)g;
}

ROUTINE(escanail_unused_return_3) {
    (void)g;
}
