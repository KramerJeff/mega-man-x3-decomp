#include "helpers.h"

ROUTINE(update_water_current) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: water_current_start(g); break;
    case 2u: water_current_run(g); break;
    case 4u: water_current_remove(g); break;
    default: break;
    }
}

ROUTINE(water_current_start) {
    list_same_small_objects(g);
    if ((uint8_t)g->y != 0u) {
        remove_and_respawn(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 2u);
}

ROUTINE(water_current_remove) {
    remove_and_respawn(g);
}

ROUTINE(water_current_run) {
    if (ram16(g, WRAM_PLAYER_X) < 0x0BC0u) {
        water_current_remove(g);
        return;
    }
    if (ram16(g, WRAM_PLAYER_X) >= 0x1100u) {
        water_current_remove(g);
        return;
    }
    if ((ram8(g, WRAM_STAGE_KEPT_FLAGS) & 3u) == 3u) {
        water_current_remove(g);
        return;
    }
    water_current_push_player(g);
    water_current_spawn_bubble(g);
}

ROUTINE(water_current_find_opening) {
    uint16_t index = 0u;
    if ((ram8(g, WRAM_STAGE_KEPT_FLAGS) & 1u) == 0u) {
        index = 0x0440u;
    } else {
        index = 0x0480u;
    }
    set_ram16(g, 0u, index);
    uint16_t index_2 = 0u;
    if (((ram16(g, WRAM_STAGE_KEPT_FLAGS) >> 1) & 1u) == 0u) {
        index_2 = 0x04C0u;
    } else {
        index_2 = 0x0480u;
    }
    set_ram16(g, 2u, index_2);
    g->y = index_2;
}

ROUTINE(water_current_push_player) {
    water_current_find_opening(g);
    if (ram16(g, WRAM_PLAYER_Y) >= ram16(g, 0u) && ram16(g, WRAM_PLAYER_Y) < ram16(g, 2u)) {
        g->a = ram16(g, WRAM_PLAYER_X);
        water_current_find_speed(g);
        if (!g->z) {
            push_player_x(g);
        }
    }
}

ROUTINE(water_current_find_speed) {
    uint8_t index = 0x28u;
    while (g->a < rom16(g, WATER_CURRENT_FIND_SPEED_DATA + index)) {
        index = index - 5u;
    }
    g->a = rom16(g, WATER_CURRENT_FIND_SPEED_DATA_2 + index);
    g->y = index;
    g->z = rom16(g, WATER_CURRENT_FIND_SPEED_DATA_2 + index) == 0u;
}

ROUTINE(water_current_spawn_bubble) {
    g->a = ram16(g, WRAM_CAMERA_X) + 0x0080u;
    water_current_find_speed(g);
    uint16_t second_2 = g->y;
    uint8_t index = 0u;
    if (g->z) {
        index = (uint8_t)g->y;
    } else {
        set_ram16(g, 2u, g->a);
        set_ram8(g, 4u, rom8(g, WATER_CURRENT_SPAWN_BUBBLE_DATA + second_2));
        random(g);
        if (((uint8_t)g->a & ram8(g, 4u)) != 0u) {
            index = second_2;
        } else {
            find_effect_slot(g);
            uint16_t slot = g->x;
            if (!g->z) {
                index = second_2;
            } else {
                set_near8(g, slot, near8(g, slot) + 1u);
                set_near8(g, slot + OBJ_STATE, 0u);
                set_near8(g, slot + OBJ_SUB_STATE, 8u);
                set_near8(g, slot + OBJ_STEP, 0xFFu);
                set_near8(g, slot + OBJ_TYPE, 0x10u);
                set_near8(g, slot + OBJ_PARAM, 0x10u);
                set_near8(g, slot + OBJ_ATTR, 0x30u);
                set_near8(g, slot + OBJ_X_ACCEL, 0u);
                set_near8(g, slot + OBJ_Y_ACCEL, 0u);
                uint16_t value = 0u;
                if ((uint16_t)(ram16(g, WRAM_CAMERA_X) + 0x0110u) < 0x0FBAu) {
                    value = ram16(g, WRAM_CAMERA_X) + 0x0110u;
                } else {
                    value = 0x0FBAu;
                }
                set_near16(g, slot + OBJ_X, value);
                set_near16(g, slot + OBJ_X_SPEED, ram16(g, 2u));
                set_near16(g, slot + OBJ_Y_SPEED, 0u);
                water_current_find_opening(g);
                uint16_t second = g->y;
                set_ram16(g, 2u, (ram16(g, 2u) - ram16(g, 0u)) - 1u);
                random(g);
                set_near16(g, slot + OBJ_Y, (g->a & ram16(g, 2u)) + ram16(g, 0u));
                index = second;
            }
        }
    }
    g->y = index;
}
