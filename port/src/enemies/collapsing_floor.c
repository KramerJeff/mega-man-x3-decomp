#include "helpers.h"

ROUTINE(update_collapsing_floor) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: collapsing_floor_start(g); break;
    case 2u: collapsing_floor_run(g); break;
    case 4u: collapsing_floor_remove(g); break;
    case 6u: collapsing_floor_ignore_catch(g); break;
    case 8u: collapsing_floor_resume(g); break;
    case 0x0Au: collapsing_floor_stunned(g); break;
    default: break;
    }
}

ROUTINE(collapsing_floor_start) {
    init_object(g);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, 0x36u, obj8(g, OBJ_PARAM));
    set_obj16(g, 0x34u, 0u);
    set_obj16(g, 0x3Eu, 0u);
    collapsing_floor_spawn_piece(g);
    if (g->z) {
        set_obj8(g, OBJ_STATE, 2u);
    }
}

ROUTINE(collapsing_floor_ignore_catch) {
    set_obj8(g, OBJ_STATE, 2u);
    collapsing_floor_run(g);
}

ROUTINE(collapsing_floor_caught_unused) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            collapsing_floor_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(collapsing_floor_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    collapsing_floor_run(g);
}

ROUTINE(collapsing_floor_stunned) {
    run_enemy_stun(g);
}

ROUTINE(collapsing_floor_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: collapsing_floor_wait_for_piece(g); break;
    case 2u: collapsing_floor_next(g); break;
    default: break;
    }
}

ROUTINE(collapsing_floor_remove) {
    remove_object(g);
}

ROUTINE(collapsing_floor_wait_for_piece) {
    (void)g;
}

ROUTINE(collapsing_floor_next) {
    if (obj8(g, 0x36u) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    collapsing_floor_spawn_piece(g);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(collapsing_floor_spawn_piece) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    bool flag = false;
    uint8_t index = 0u;
    if (!g->z) {
        index = second;
        flag = g->z;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x10u);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_PARAM, obj8(g, OBJ_PARAM));
        set_near8(g, g->x + 0x36u, obj8(g, 0x36u));
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X) + obj16(g, 0x34u));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) - 1u);
        set_near16(g, g->x + 0x3Eu, g->dp);
        add_obj16(g, 0x34u, 32);
        add_obj8(g, 0x36u, -1);
        index = second;
        flag = true;
    }
    g->y = index;
    g->z = flag;
}
