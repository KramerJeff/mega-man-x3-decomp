#include "helpers.h"

ROUTINE(init_buster_shot) {
    set_obj8(g, OBJ_STATE, 2u);
    uint8_t index = 0u;
    if (obj8(g, OBJ_TYPE) != 1u) {
        index = 4u;
    } else {
        index = 6u;
    }
    set_ram8(g, 0u, index);
    set_obj8(g, OBJ_ATTR, (ram8(g, WRAM_PLAYER_ATTR) & 0x70u) | ram8(g, 0u));
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    place_buster_shot_at_muzzle(g);
}

ROUTINE(place_buster_shot_at_muzzle) {
    set_ram8(g, 4u, 0u);
    if (obj8(g, OBJ_TYPE) == 1u) {
        add_ram8(g, 4u, -1);
    }
    place_shot_at_muzzle(g);
}

ROUTINE(place_shot_at_muzzle_long) {
    set_ram8(g, 4u, 0u);
    place_shot_at_muzzle(g);
}

ROUTINE(place_shot_at_muzzle) {
    uint16_t own_page = g->dp;
    uint16_t own_page_2 = g->dp;
    g->dp = 0u;
    if (ram8(g, WRAM_PLAYER_CHARACTER) == 0u) {
        set_ram16(g, 0x12u, 0x0039u);
        set_ram16(g, 0x16u, 0x0039u);
        set_ram16(g, 0x10u, (uint16_t)PLACE_SHOT_AT_MUZZLE_DATA);
        set_ram16(g, 0x14u, (uint16_t)PLACE_SHOT_AT_MUZZLE_DATA_2);
    } else {
        set_ram16(g, 0x12u, 0x0039u);
        set_ram16(g, 0x16u, 0x0039u);
        set_ram16(g, 0x10u, (uint16_t)PLACE_SHOT_AT_MUZZLE_DATA_3);
        set_ram16(g, 0x14u, (uint16_t)PLACE_SHOT_AT_MUZZLE_DATA_4);
    }
    uint16_t value_6 = mem16(g, ram24(g, 0x10u) + (ram8(g, WRAM_PLAYER_FRAME) & 0x7Fu));
    uint16_t index = 0u;
    uint16_t value_4 = 0u;
    if (mem8(g, ram24(g, 0x10u) + (ram8(g, WRAM_PLAYER_FRAME) & 0x7Fu)) != 0u) {
        uint16_t value = 0u;
        if ((mem8(g, ram24(g, 0x14u) + mem8(g, ram24(g, 0x10u) + (ram8(g, WRAM_PLAYER_FRAME) & 0x7Fu))) & 0x80u) == 0u) {
            value = mem8(g, ram24(g, 0x14u) + mem8(g, ram24(g, 0x10u) + (ram8(g, WRAM_PLAYER_FRAME) & 0x7Fu)));
        } else {
            value = mem8(g, ram24(g, 0x14u) + mem8(g, ram24(g, 0x10u) + (ram8(g, WRAM_PLAYER_FRAME) & 0x7Fu))) | 0xFF00u;
        }
        set_ram16(g, 2u, value);
        if ((ram16(g, 3u) & 0x8000u) == 0u) {
            set_near16(g, own_page + OBJ_Y, value + ram16(g, WRAM_PLAYER_Y));
        }
        uint16_t value_5 = (uint8_t)value_6 + 1u;
        uint16_t value_2 = 0u;
        if ((mem8(g, ram24(g, 0x14u) + value_5) & 0x80u) == 0u) {
            value_2 = mem8(g, ram24(g, 0x14u) + value_5);
        } else {
            value_2 = mem8(g, ram24(g, 0x14u) + value_5) | 0xFF00u;
        }
        uint16_t value_3 = 0u;
        if ((near16(g, own_page + OBJ_GROUP) & 0x4000u) == 0u) {
            value_3 = value_2;
        } else {
            value_3 = 0u - value_2;
        }
        set_near16(g, own_page + OBJ_X, value_3 + ram16(g, WRAM_PLAYER_X));
        value_4 = near16(g, own_page + OBJ_X);
        index = value_5;
    } else {
        value_4 = mem8(g, ram24(g, 0x10u) + (ram8(g, WRAM_PLAYER_FRAME) & 0x7Fu));
        index = mem8(g, ram24(g, 0x10u) + (ram8(g, WRAM_PLAYER_FRAME) & 0x7Fu));
    }
    g->dp = own_page_2;
    g->a = value_4;
    g->y = (uint8_t)index;
}

ROUTINE(face_and_place_shot_at_muzzle) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xBFu);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | (ram8(g, WRAM_PLAYER_ATTR) & 0x40u));
    place_shot_at_x_muzzle(g);
}

ROUTINE(place_shot_at_x_muzzle) {
    uint8_t value_9 = rom8(g, PLACE_SHOT_AT_MUZZLE_DATA + (ram8(g, WRAM_PLAYER_FRAME) & 0x7Fu));
    bool flag = false;
    uint16_t value_4 = 0u;
    if (value_9 != 0u) {
        uint16_t value = 0u;
        if ((rom8(g, PLACE_SHOT_AT_MUZZLE_DATA_2 + value_9) & 0x80u) == 0u) {
            value = rom8(g, PLACE_SHOT_AT_MUZZLE_DATA_2 + value_9);
        } else {
            value = rom8(g, PLACE_SHOT_AT_MUZZLE_DATA_2 + value_9) | 0xFF00u;
        }
        set_obj16(g, OBJ_Y, value + ram16(g, WRAM_PLAYER_Y));
        uint8_t value_7 = rom8(g, PLACE_SHOT_AT_X_MUZZLE_DATA + value_9);
        uint16_t value_2 = 0u;
        if ((value_7 & 0x80u) == 0u) {
            value_2 = value_7;
        } else {
            uint16_t value_5 = value_7 | 0xFF00u;
            value_2 = value_5;
        }
        uint16_t value_3 = 0u;
        if ((ram16(g, WRAM_PLAYER_FRAME_FLAGS + 1u) & 0x4000u) == 0u) {
            value_3 = value_2;
        } else {
            value_3 = 0u - value_2;
        }
        set_obj16(g, OBJ_X, value_3 + ram16(g, WRAM_PLAYER_X));
        value_4 = obj16(g, OBJ_X);
        flag = false;
    } else {
        value_4 = value_9;
        flag = true;
    }
    g->a = value_4;
    g->y = (uint8_t)g->y;
    g->c = flag;
}

ROUTINE(place_shot_above_player) {
    g->a = 2u;
    negate_if_mirrored(g);
    set_obj16(g, OBJ_X, g->a + ram16(g, WRAM_PLAYER_X));
    uint16_t value = 0u;
    if ((ram8(g, WRAM_ARMOUR) & 2u) != 0u) {
        value = 0xFFD4u;
    } else {
        value = 0xFFDCu;
    }
    set_obj16(g, OBJ_Y, value + ram16(g, WRAM_PLAYER_Y));
}

ROUTINE(negate_if_mirrored) {
    if ((obj16(g, OBJ_GROUP) & 0x4000u) == 0u) {
        return;
    }
    g->a = 0u - g->a;
}

ROUTINE(negate_if_upside_down) {
    if ((obj16(g, OBJ_GROUP) & 0x8000u) == 0u) {
        return;
    }
    g->a = 0u - g->a;
}
