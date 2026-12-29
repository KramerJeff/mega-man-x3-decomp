#include "helpers.h"

ROUTINE(update_holding_pod) {
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_STATE)) {
    case 0u: holding_pod_start(g); break;
    case 2u: holding_pod_run(g); break;
    case 4u: holding_pod_break(g); break;
    case 6u: holding_pod_ignore_catch(g); break;
    case 8u: holding_pod_resume(g); break;
    case 0x0Au: holding_pod_stunned(g); break;
    default: break;
    }
}

ROUTINE(holding_pod_start) {
    if (obj8(g, OBJ_PARAM) == 0u && (ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS) & 1u) != 0u) {
        remove_object(g);
        return;
    }
    init_object(g);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    if (obj8(g, OBJ_PARAM) != 0u) {
        set_obj8(g, OBJ_LAYER, 0u);
        set_obj8(g, 0x36u, obj8(g, OBJ_HEALTH));
    } else {
        set_obj8(g, OBJ_LAYER, 4u);
        add_ram8(g, WRAM_VEHICLE_ACTIVE, 1);
        set_ram8(g, WRAM_VEHICLE_TYPE, 0u);
        set_ram8(g, WRAM_VEHICLE_INVULNERABLE + 4u, 0u);
        set_ram8(g, WRAM_VEHICLE_STATE, 0u);
        set_ram8(g, WRAM_VEHICLE_SUB_STATE, 0x2Cu);
        set_ram8(g, WRAM_VEHICLE_STEP, 0u);
        set_ram16(g, WRAM_VEHICLE_Y, obj16(g, OBJ_Y) + 0x0020u);
        set_ram16(g, WRAM_VEHICLE_X, obj16(g, OBJ_X));
    }
    set_obj16(g, OBJ_HITBOX, (uint16_t)HOLDING_POD_START_DATA);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    g->a = (high_byte((uint16_t)HOLDING_POD_START_DATA) << 8) | 0u;
    set_anim(g);
}

ROUTINE(holding_pod_ignore_catch) {
    (void)g;
}

ROUTINE(holding_pod_resume) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    holding_pod_run(g);
}

ROUTINE(holding_pod_stunned) {
    run_enemy_stun(g);
}

ROUTINE(holding_pod_run) {
    uint16_t second = g->y;
    if (obj8(g, OBJ_PARAM) == 0u) {
        check_far_off_screen(g);
        if (g->c) {
            remove_and_respawn(g);
            return;
        }
    }
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    g->y = (uint8_t)second;
    take_shot_hits(g);
    if (!g->z) {
        if (g->n) {
            uint8_t index = 0u;
            if (obj8(g, OBJ_PARAM) == 0u) {
                index = (uint8_t)g->y;
            } else {
                if (obj16(g, OBJ_SPAWN_FLAG) != 0u && near8(g, obj16(g, OBJ_SPAWN_FLAG)) != 0u) {
                    set_obj8(g, OBJ_HEALTH, obj8(g, 0x36u));
                    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
                    draw_on_screen(g);
                    step_anim(g);
                    return;
                }
                set_a8(g, 0xF6u);
                g->y = 1u;
                sound_queue_long(g);
                set_a8(g, 0xF1u);
                sound_queue_long(g);
                index = 1u;
            }
            set_obj8(g, OBJ_STATE, 4u);
            g->y = index;
            return;
        }
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
    }
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(holding_pod_break) {
    set_ram8(g, WRAM_VEHICLE_STEP, 4u);
    set_ram8(g, 0u, 2u);
    set_ram8(g, 1u, 0u);
    set_a8(g, 1u);
    spawn_debris_piece(g);
    set_a8(g, 2u);
    spawn_debris_piece(g);
    set_a8(g, 3u);
    spawn_debris_piece(g);
    set_a8(g, 4u);
    spawn_debris_piece(g);
    spawn_explosion(g);
    remove_object(g);
}
