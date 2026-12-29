#include "helpers.h"

ROUTINE(update_quake_wall) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: quake_wall_start(g); break;
    case 2u: quake_wall_run(g); break;
    case 4u: quake_wall_remove(g); break;
    case 6u: quake_wall_caught(g); break;
    case 8u: quake_wall_resume(g); break;
    case 0x0Au: quake_wall_stunned(g); break;
    default: break;
    }
}

ROUTINE(quake_wall_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 0x0Cu);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)QUAKE_WALL_START_DATA);
}

ROUTINE(quake_wall_caught) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    quake_wall_run(g);
}

ROUTINE(quake_wall_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    quake_wall_run(g);
}

ROUTINE(quake_wall_stunned) {
    set_obj8(g, OBJ_STATE, 2u);
    quake_wall_run(g);
}

ROUTINE(quake_wall_unused_return) {
    (void)g;
}

ROUTINE(quake_wall_run) {
    draw_on_screen(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: quake_wall_wait_for_quake(g); break;
    case 2u: quake_wall_explode(g); break;
    default: break;
    }
}

ROUTINE(quake_wall_remove) {
    remove_object(g);
}

ROUTINE(quake_wall_wait_for_quake) {
    take_shot_hits(g);
    if (!g->z && ram8(g, WRAM_HIT_SHOT_TYPE) == 0x12u) {
        set_obj8(g, 0x34u, 0xB4u);
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
}

ROUTINE(quake_wall_explode) {
    add_obj8(g, 0x34u, -1);
    if (obj8(g, 0x34u) == 0u) {
        quake_wall_clear_blocks(g);
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    uint8_t index = 0u;
    if ((obj8(g, 0x34u) & 0x0Fu) != 0u) {
        index = (uint8_t)g->y;
    } else {
        quake_wall_spawn_blasts(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(quake_wall_clear_blocks) {
    set_ram16(g, 0x002Cu, obj16(g, OBJ_X) - 0x0010u);
    set_ram16(g, 0x002Eu, obj16(g, OBJ_Y) - 8u);
    set_a8(g, 5u);
    change_blocks_at(g);
}

ROUTINE(quake_wall_spawn_blasts) {
    g->a = (rom8(g, QUAKE_WALL_SPAWN_BLASTS_DATA + 0u) << 8) | 0xF0u;
    spawn_blast_at_offset(g);
    g->a = (rom8(g, QUAKE_WALL_SPAWN_BLASTS_DATA + 0u) << 8) | 0u;
    spawn_blast_at_offset(g);
    g->a = (rom8(g, QUAKE_WALL_SPAWN_BLASTS_DATA + 0u) << 8) | 0x10u;
    spawn_blast_at_offset(g);
    g->a = (rom8(g, QUAKE_WALL_SPAWN_BLASTS_DATA + 1u) << 8) | 0xF0u;
    spawn_blast_at_offset(g);
    g->a = (rom8(g, QUAKE_WALL_SPAWN_BLASTS_DATA + 1u) << 8) | 0u;
    spawn_blast_at_offset(g);
    g->a = (rom8(g, QUAKE_WALL_SPAWN_BLASTS_DATA + 1u) << 8) | 0x10u;
    spawn_blast_at_offset(g);
    g->y = 1u;
}
