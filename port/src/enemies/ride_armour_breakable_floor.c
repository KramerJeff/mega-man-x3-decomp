#include "helpers.h"

ROUTINE(update_ride_armour_breakable_floor) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: ride_armour_breakable_floor_start(g); break;
    case 2u: ride_armour_breakable_floor_run(g); break;
    case 4u: ride_armour_breakable_floor_remove(g); break;
    case 6u: ride_armour_breakable_floor_caught(g); break;
    case 8u: ride_armour_breakable_floor_resume(g); break;
    case 0x0Au: ride_armour_breakable_floor_stunned(g); break;
    default: break;
    }
}

ROUTINE(ride_armour_breakable_floor_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 0x0Cu);
    set_obj8(g, OBJ_INVULNERABLE, 1u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)RIDE_ARMOUR_BREAKABLE_FLOOR_START_DATA);
}

ROUTINE(ride_armour_breakable_floor_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            ride_armour_breakable_floor_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(ride_armour_breakable_floor_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    ride_armour_breakable_floor_run(g);
}

ROUTINE(ride_armour_breakable_floor_stunned) {
    run_enemy_stun(g);
}

ROUTINE(ride_armour_breakable_floor_run) {
    draw_on_screen(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: ride_armour_breakable_floor_wait(g); break;
    case 2u: ride_armour_breakable_floor_break(g); break;
    default: break;
    }
}

ROUTINE(ride_armour_breakable_floor_remove) {
    remove_object(g);
}

ROUTINE(ride_armour_breakable_floor_wait) {
    set_obj8(g, OBJ_CONTACT, 0x80u);
    push_vehicle_out(g);
    if ((obj8(g, OBJ_CONTACT) & 1u) != 0u) {
        set_obj8(g, 0x35u, 0u);
        set_obj8(g, 0x34u, 0x20u);
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
}

ROUTINE(ride_armour_breakable_floor_break) {
    uint8_t index_2 = 0u;
    if (obj8(g, 0x34u) != 0u) {
        uint8_t index = 0u;
        if ((obj8(g, 0x34u) & 0x0Fu) != 0u) {
            index = (uint8_t)g->y;
        } else {
            ride_armour_breakable_floor_spawn_blasts(g);
            ride_armour_breakable_floor_clear_block(g);
            add_obj8(g, 0x35u, 1);
            ride_armour_breakable_floor_spawn_blasts(g);
            ride_armour_breakable_floor_clear_block(g);
            add_obj8(g, 0x35u, 1);
            if (obj8(g, 0x35u) == 4u) {
                index_2 = (uint8_t)g->y;
                set_obj8(g, OBJ_STATE, 4u);
                g->y = index_2;
                return;
            }
            index = (uint8_t)g->y;
        }
        add_obj8(g, 0x34u, -1);
        g->y = index;
        return;
    }
    index_2 = (uint8_t)g->y;
    set_obj8(g, OBJ_STATE, 4u);
    g->y = index_2;
}

ROUTINE(ride_armour_breakable_floor_clear_block) {
    set_ram16(g, 0x002Cu, (obj8(g, OBJ_X + 1u) << 8) | (uint8_t)(obj8(g, OBJ_X) + rom8(g, RIDE_ARMOUR_BREAKABLE_FLOOR_CLEAR_BLOCK_DATA + obj8(g, 0x35u))));
    set_ram16(g, 0x002Eu, obj16(g, OBJ_Y) - 8u);
    set_a8(g, 0u);
    change_blocks_at(g);
}

ROUTINE(ride_armour_breakable_floor_spawn_blasts) {
    uint8_t value = obj8(g, 0x35u);
    g->a = rom8(g, RIDE_ARMOUR_BREAKABLE_FLOOR_CLEAR_BLOCK_DATA + value);
    spawn_blast_at_offset(g);
    g->a = (0x10u << 8) | rom8(g, RIDE_ARMOUR_BREAKABLE_FLOOR_CLEAR_BLOCK_DATA + value);
    spawn_blast_at_offset(g);
}
