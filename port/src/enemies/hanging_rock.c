#include "helpers.h"

ROUTINE(update_hanging_rock) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: hanging_rock_start(g); break;
    case 2u: hanging_rock_run(g); break;
    case 4u: hanging_rock_remove(g); break;
    case 6u: hanging_rock_caught(g); break;
    case 8u: hanging_rock_resume(g); break;
    case 0x0Au: hanging_rock_stunned(g); break;
    default: break;
    }
}

ROUTINE(hanging_rock_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 0x0Cu);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, 0x35u, 0u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, 0x36u, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)HANGING_ROCK_START_DATA);
    g->a = (high_byte((uint16_t)HANGING_ROCK_START_DATA) << 8) | 0u;
    set_anim(g);
}

ROUTINE(hanging_rock_caught) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    hanging_rock_run(g);
}

ROUTINE(hanging_rock_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    hanging_rock_run(g);
}

ROUTINE(hanging_rock_stunned) {
    run_enemy_stun(g);
}

ROUTINE(hanging_rock_run) {
    draw_on_screen(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: hanging_rock_wait_for_quake(g); break;
    case 2u: hanging_rock_break_loose(g); break;
    default: break;
    }
}

ROUTINE(hanging_rock_remove) {
    remove_object(g);
}

ROUTINE(hanging_rock_wait_for_quake) {
    take_shot_hits(g);
    if (!g->z && ram8(g, WRAM_HIT_SHOT_TYPE) == 0x12u) {
        set_obj8(g, 0x34u, 0x40u);
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
}

ROUTINE(hanging_rock_break_loose) {
    uint16_t second = g->y;
    if (obj8(g, 0x34u) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    if (obj8(g, 0x34u) == 0x3Au) {
        hanging_rock_spawn_falling_rock(g);
    }
    uint8_t index = 0u;
    if ((obj8(g, 0x34u) & 7u) != 0u) {
        index = second;
    } else {
        hanging_rock_spawn_blasts(g);
        index = (uint8_t)g->y;
    }
    uint8_t index_2 = 0u;
    if ((obj8(g, 0x34u) & 0x0Fu) != 0u) {
        index_2 = index;
    } else {
        hanging_rock_clear_next_row(g);
        index_2 = (uint8_t)g->y;
    }
    add_obj8(g, 0x34u, -1);
    g->y = index_2;
}

ROUTINE(hanging_rock_spawn_falling_rock) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x17u);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_PARAM, obj8(g, OBJ_PARAM));
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    }
    g->y = (uint8_t)second;
}

ROUTINE(hanging_rock_clear_next_row) {
    set_ram16(g, 0x002Cu, obj16(g, OBJ_X) - 0x0010u);
    set_ram16(g, 0x002Eu, (obj8(g, OBJ_Y + 1u) << 8) | (uint8_t)(obj8(g, OBJ_Y) + rom8(g, HANGING_ROCK_CLEAR_NEXT_ROW_DATA + obj8(g, 0x35u))));
    set_a8(g, rom8(g, HANGING_ROCK_CLEAR_NEXT_ROW_DATA_2 + (uint8_t)((obj8(g, OBJ_PARAM) << 2) + obj8(g, 0x35u))) + 1u);
    change_blocks_at(g);
    add_obj8(g, 0x35u, 1);
}

ROUTINE(hanging_rock_spawn_blasts) {
    uint8_t value = obj8(g, 0x35u);
    g->a = (rom8(g, HANGING_ROCK_CLEAR_NEXT_ROW_DATA + value) << 8) | 0xF0u;
    spawn_blast_at_offset(g);
    g->a = (rom8(g, HANGING_ROCK_CLEAR_NEXT_ROW_DATA + value) << 8) | 0u;
    spawn_blast_at_offset(g);
    g->a = (rom8(g, HANGING_ROCK_CLEAR_NEXT_ROW_DATA + value) << 8) | 0x10u;
    spawn_blast_at_offset(g);
    g->y = value;
}
