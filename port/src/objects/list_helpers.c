#include "helpers.h"

#define SAME_LIST 0x00u
#define SAME_LIST_SELF 0x2Cu

static void list_same(Game *g, uint16_t first, uint16_t end, uint16_t size) {
    uint8_t type = obj8(g, OBJ_TYPE);
    uint16_t found = 0u;
    for (uint16_t slot = first; slot < end; slot = (uint16_t)(slot + size)) {
        if (ram16(g, slot + OBJ_ACTIVE) != 0u && ram8(g, slot + OBJ_TYPE) == type) {
            set_ram16(g, SAME_LIST + found, slot);
            set_ram16(g, SAME_LIST_SELF, g->dp);
            if (slot != ram16(g, SAME_LIST_SELF)) {
                found = (uint16_t)(found + 2u);
            }
        }
    }
    g->a = end;
    g->y = found & 0xFFu;
    g->x &= 0xFFu;
}

ROUTINE(clear_enemies) {
    uint16_t index = 0x0D18u;
    do {
        set_near16(g, index, 0u);
        set_near16(g, index + OBJ_SUB_STATE, 0u);
        set_near16(g, index + OBJ_HEALTH, 0u);
        set_near16(g, index + OBJ_VISIBLE, 0u);
        index = index + 0x0040u;
    } while (index < 0x10D8u);
    g->y = (uint8_t)g->y;
}

ROUTINE(list_same_enemies) {
    list_same(g, 0x0D18u, 0x10D8u, 0x40u);
}

ROUTINE(list_same_small_objects) {
    uint16_t index = 0x1D18u;
    uint16_t index_2 = 0u;
    uint16_t index_3 = 0u;
    for (;;) {
        if (near16(g, index) == 0u) {
            index_3 = index_2;
        } else if (near8(g, index + OBJ_TYPE) != obj8(g, OBJ_TYPE)) {
            index_3 = index_2;
        } else {
            set_near16(g, index_2, index);
            set_ram16(g, 0x002Cu, g->dp);
            if (index == ram16(g, 0x002Cu)) {
                index_3 = index_2;
            } else {
                index_3 = index_2 + 2u;
            }
        }
        index = index + 0x0010u;
        if (index >= 0x1E18u) {
            break;
        }
        index_2 = index_3;
    }
    g->y = (uint8_t)index_3;
}

ROUTINE(list_same_items) {
    list_same(g, 0x1518u, 0x1818u, 0x30u);
}

ROUTINE(list_same_effects) {
    list_same(g, 0x1818u, 0x1D18u, 0x20u);
}

ROUTINE(clear_items) {
    uint16_t index = 0x1518u;
    do {
        set_near16(g, index, 0u);
        set_near16(g, index + OBJ_SUB_STATE, 0u);
        set_near16(g, index + OBJ_VISIBLE, 0u);
        index = index + 0x0030u;
    } while (index < 0x1818u);
}

ROUTINE(clear_enemy_shots) {
    uint16_t index = 0x1318u;
    do {
        set_near16(g, index, 0u);
        set_near16(g, index + OBJ_SUB_STATE, 0u);
        set_near16(g, index + OBJ_VISIBLE, 0u);
        index = index + 0x0040u;
    } while (index < 0x1518u);
    g->y = (uint8_t)g->y;
}

ROUTINE(clear_shots_keep_switch_lock) {
    set_ram16(g, 0u, 1u);
    uint16_t index = 0x10D8u;
    do {
        set_near16(g, index, 0u);
        set_near16(g, index + OBJ_SUB_STATE, 0u);
        set_near16(g, index + OBJ_VISIBLE, 0u);
        index = index + 0x0040u;
    } while (index < 0x1318u);
    uint16_t index_2 = 0x0B48u;
    do {
        if (near8(g, index_2 + OBJ_TYPE) != 1u && near8(g, index_2 + OBJ_TYPE) != 7u && near8(g, index_2 + OBJ_TYPE) != 4u) {
            set_near16(g, index_2, 0u);
            set_near16(g, index_2 + OBJ_SUB_STATE, 0u);
            set_near16(g, index_2 + OBJ_VISIBLE, 0u);
        }
        index_2 = index_2 + 0x0020u;
    } while (index_2 < 0x0CC8u);
    uint16_t index_3 = 0x1818u;
    do {
        if (near8(g, index_3) == 0x88u) {
            set_near16(g, index_3, 0u);
            set_near16(g, index_3 + OBJ_SUB_STATE, 0u);
            set_near16(g, index_3 + OBJ_VISIBLE, 0u);
            set_near16(g, index_3 + OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x0180u);
        }
        index_3 = index_3 + 0x0020u;
    } while (index_3 < 0x1D18u);
    set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) | 0x40u);
    uint16_t own_page = g->dp;
    g->dp = 0x09D8u;
    set_obj8(g, PLAYER_SHOT_LIMIT, rom8(g, APPLY_MENU_WEAPON_PLAYER_SHOT_LIMIT + (obj8(g, PLAYER_WEAPON) >> 1)));
    set_obj8(g, PLAYER_DASH_SHOT_COUNT, 0u);
    set_obj8(g, PLAYER_SHOT_COUNT, 0u);
    set_obj8(g, PLAYER_BIG_SHOT_COUNT, 0u);
    set_obj8(g, PLAYER_COMBO_BUSY_UNUSED, 0u);
    set_obj8(g, PLAYER_SHOT_TRAIL_COUNT, 0u);
    set_obj8(g, PLAYER_POD_COUNT, 0u);
    set_obj8(g, PLAYER_DRILL_COUNT, 0u);
    if (ram8(g, 0u) == 0u) {
        set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 0u);
    }
    set_ram8(g, WRAM_SLOW_TIME, 0u);
    set_ram8(g, WRAM_SHOT_BUFFERS_USED, 0u);
    set_ram8(g, WRAM_SHOTS_AFTER_ENEMIES, 0u);
    set_obj8(g, PLAYER_SCENE_FLAGS, obj8(g, PLAYER_SCENE_FLAGS) & 0xFBu);
    g->dp = own_page;
    g->a = (high_byte(index_3) << 8) | 4u;
    g->y = (uint8_t)g->y;
}

ROUTINE(clear_shots) {
    set_ram16(g, 0u, 0u);
    uint16_t index = 0x10D8u;
    do {
        set_near16(g, index, 0u);
        set_near16(g, index + OBJ_SUB_STATE, 0u);
        set_near16(g, index + OBJ_VISIBLE, 0u);
        index = index + 0x0040u;
    } while (index < 0x1318u);
    uint16_t index_2 = 0x0B48u;
    do {
        if (near8(g, index_2 + OBJ_TYPE) != 1u && near8(g, index_2 + OBJ_TYPE) != 7u && near8(g, index_2 + OBJ_TYPE) != 4u) {
            set_near16(g, index_2, 0u);
            set_near16(g, index_2 + OBJ_SUB_STATE, 0u);
            set_near16(g, index_2 + OBJ_VISIBLE, 0u);
        }
        index_2 = index_2 + 0x0020u;
    } while (index_2 < 0x0CC8u);
    uint16_t index_3 = 0x1818u;
    do {
        if (near8(g, index_3) == 0x88u) {
            set_near16(g, index_3, 0u);
            set_near16(g, index_3 + OBJ_SUB_STATE, 0u);
            set_near16(g, index_3 + OBJ_VISIBLE, 0u);
            set_near16(g, index_3 + OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x0180u);
        }
        index_3 = index_3 + 0x0020u;
    } while (index_3 < 0x1D18u);
    set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) | 0x40u);
    uint16_t own_page = g->dp;
    g->dp = 0x09D8u;
    set_obj8(g, PLAYER_SHOT_LIMIT, rom8(g, APPLY_MENU_WEAPON_PLAYER_SHOT_LIMIT + (obj8(g, PLAYER_WEAPON) >> 1)));
    set_obj8(g, PLAYER_DASH_SHOT_COUNT, 0u);
    set_obj8(g, PLAYER_SHOT_COUNT, 0u);
    set_obj8(g, PLAYER_BIG_SHOT_COUNT, 0u);
    set_obj8(g, PLAYER_COMBO_BUSY_UNUSED, 0u);
    set_obj8(g, PLAYER_SHOT_TRAIL_COUNT, 0u);
    set_obj8(g, PLAYER_POD_COUNT, 0u);
    set_obj8(g, PLAYER_DRILL_COUNT, 0u);
    if (ram8(g, 0u) == 0u) {
        set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 0u);
    }
    set_ram8(g, WRAM_SLOW_TIME, 0u);
    set_ram8(g, WRAM_SHOT_BUFFERS_USED, 0u);
    set_ram8(g, WRAM_SHOTS_AFTER_ENEMIES, 0u);
    set_obj8(g, PLAYER_SCENE_FLAGS, obj8(g, PLAYER_SCENE_FLAGS) & 0xFBu);
    g->dp = own_page;
    g->a = (high_byte(index_3) << 8) | 4u;
    g->y = (uint8_t)g->y;
}
