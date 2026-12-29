#include "helpers.h"

ROUTINE(update_breakable_wall_set) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: breakable_wall_set_start(g); break;
    case 2u: breakable_wall_set_wait(g); break;
    case 4u: breakable_wall_set_clear(g); break;
    default: break;
    }
}

ROUTINE(breakable_wall_set_start) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: breakable_wall_set_begin(g); break;
    case 2u: breakable_wall_set_spawn_all(g); break;
    default: break;
    }
}

ROUTINE(breakable_wall_set_begin) {
    list_same_small_objects(g);
    if ((uint8_t)g->y != 0u) {
        remove_and_respawn(g);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_VISIBLE, rom8(g, BREAKABLE_WALL_SET_BEGIN_DATA + obj8(g, OBJ_PARAM)));
    breakable_wall_set_spawn_all(g);
}

ROUTINE(breakable_wall_set_spawn_all) {
    add_obj8(g, OBJ_VISIBLE, -1);
    breakable_wall_set_spawn_one(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 2u);
    }
}

ROUTINE(breakable_wall_set_clear) {
    set_obj8(g, OBJ_TYPE, rom8(g, BREAKABLE_WALL_SET_CLEAR_DATA + obj8(g, OBJ_PARAM)));
    list_same_enemies(g);
    set_obj8(g, OBJ_TYPE, 0x0Cu);
    set_ram8(g, 0x002Cu, (uint8_t)g->y);
    set_ram8(g, 0x002Du, 0u);
    uint16_t index = ram16(g, 0x002Cu);
    while (((uint16_t)(index - 2u) & 0x8000u) == 0u) {
        uint16_t active = near16(g, (uint16_t)(index - 2u));
        set_near16(g, active, 0u);
        set_near16(g, active + OBJ_SUB_STATE, 0u);
        set_near16(g, active + OBJ_VISIBLE, 0u);
        index = index - 2u;
    }
    g->y = (uint8_t)(index - 2u);
    remove_and_respawn(g);
}

ROUTINE(breakable_wall_set_wait) {
    if (ram16(g, WRAM_CAMERA_X) < rom16(g, BREAKABLE_WALL_SET_WAIT_DATA + (uint8_t)(obj8(g, OBJ_PARAM) << 2)) || ram16(g, WRAM_CAMERA_X) >= rom16(g, BREAKABLE_WALL_SET_WAIT_DATA_2 + (uint8_t)(obj8(g, OBJ_PARAM) << 2))) {
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(breakable_wall_set_spawn_one) {
    uint16_t second = g->y;
    find_enemy_slot(g);
    uint16_t index = 0u;
    if (!g->z) {
        index = second;
    } else {
        uint16_t param = obj16(g, OBJ_PARAM);
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_STATE, 0u);
        set_near8(g, g->x + OBJ_TYPE, rom8(g, BREAKABLE_WALL_SET_SPAWN_ONE_TYPE + obj8(g, OBJ_PARAM)));
        set_near8(g, g->x + OBJ_PARAM, rom8(g, BREAKABLE_WALL_SET_SPAWN_ONE_DATA + obj8(g, OBJ_PARAM)) + obj8(g, OBJ_VISIBLE));
        index = (uint8_t)param;
    }
    g->y = (uint8_t)index;
}
