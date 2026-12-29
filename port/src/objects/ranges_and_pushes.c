#include "engine/hardware.h"

#define BIG_SPRITE_LIST 0x1E28u
#define BIG_SPRITE_BYTES 8u
#define BIG_SPRITES_END 0x1F69u
#define BIG_SPRITE_TARGET 0x6295u
#define BIG_SPRITE_PROGRAM 8u
#define OBJECT_PROGRAM 2u
#define POINT_A 0x0000u
#define POINT_B 0x0002u

static void draw_big_sprite(Game *g, uint8_t at) {
    uint32_t sprite = BIG_SPRITE_LIST + at;
    reg_write16(g, CX4_REGISTERS, rom16(g, CX4_DRAW_BIG_SPRITES_DATA + ram8(g, sprite)));
    reg_write16(g, CX4_REGISTERS + 2u, 0x08u);
    reg_write16(g, BIG_SPRITE_TARGET, ram16(g, sprite + 7u));
    reg_write8(g, CX4_REGISTERS + 0x06u, ram8(g, sprite + 1u));
    reg_write8(g, CX4_REGISTERS + 0x07u, ram8(g, sprite + 2u));
    reg_write8(g, CX4_REGISTERS + 0x08u, ram8(g, sprite + 3u));
    reg_write8(g, CX4_REGISTERS + 0x0Fu, 0u);
    reg_write8(g, CX4_REGISTERS + 0x10u, ram8(g, sprite + 4u));
    reg_write8(g, CX4_REGISTERS + 0x11u, ram8(g, sprite + 5u));
    reg_write8(g, CX4_REGISTERS + 0x24u, 0u);
    reg_write8(g, CX4_REGISTERS + 0x25u, ram8(g, sprite + 6u));
    reg_write8(g, CX4_REGISTERS + 0x26u, 0u);
    set_a8(g, BIG_SPRITE_PROGRAM);
    g->x = 1u;
    g->y = at == 0u ? 1u : 0u;
    cx4_load_and_run(g);
}

ROUTINE(cx4_draw_big_sprites) {
    uint8_t at = 0u;
    if (ram8(g, BIG_SPRITES_END) == 0u) {
        return;
    }
    reg_write8(g, CX4_LOCK_PAGES, 0u);
    do {
        draw_big_sprite(g, at);
        at = (uint8_t)(at + BIG_SPRITE_BYTES);
    } while (at != ram8(g, BIG_SPRITES_END));
    g->y = at;
    set_a8(g, OBJECT_PROGRAM);
    g->x = 0u;
    cx4_load_page(g);
    reg_write8(g, CX4_LOCK_PAGES, 1u);
    set_ram8(g, BIG_SPRITES_END, 0u);
    add_ram8(g, WRAM_BIG_UPLOAD, 1);
}

static void check_range(Game *g, uint16_t a, uint16_t b, uint32_t ranges) {
    uint32_t between = (uint32_t)a + (uint16_t)~b + (g->c ? 1u : 0u);
    uint16_t from_edge = (uint16_t)(between + rom16(g, ranges + (uint8_t)g->x) + (between >> 16));
    g->c = from_edge >= rom16(g, ranges + 2u + (uint8_t)g->x);
}

static void check_box(Game *g, uint16_t x, uint16_t y) {
    g->c = true;
    check_range(g, x, obj16(g, OBJ_X), POINT_IN_BOX_DATA);
    if (!g->c) {
        g->c = true;
        check_range(g, y, obj16(g, OBJ_Y), POINT_IN_BOX_DATA_3);
    }
}

ROUTINE(point_in_box) {
    check_box(g, ram16(g, POINT_A), ram16(g, POINT_B));
}

ROUTINE(point_in_range) {
    check_range(g, ram16(g, POINT_A), ram16(g, POINT_B), POINT_IN_RANGE_DATA);
}

ROUTINE(player_in_x_range) {
    g->c = true;
    check_range(g, obj16(g, OBJ_X), ram16(g, WRAM_PLAYER_X), POINT_IN_RANGE_DATA);
}

ROUTINE(player_in_y_range) {
    g->c = true;
    check_range(g, ram16(g, WRAM_PLAYER_Y), obj16(g, OBJ_X), PLAYER_IN_Y_RANGE_DATA);
}

ROUTINE(player_in_box) {
    check_box(g, ram16(g, WRAM_PLAYER_X), ram16(g, WRAM_PLAYER_Y));
}

ROUTINE(push_player_x) {
    set_ram16(g, 0u, g->a);
    check_player_pushable(g);
    if (g->z || (ram16(g, WRAM_PLAYER_X_SPEED) | ram16(g, WRAM_PLAYER_Y_SPEED)) == 0u) {
        return;
    }
    uint16_t player_x_sub = ram16(g, WRAM_PLAYER_X_SUB);
    set_ram16(g, WRAM_PLAYER_X_SUB, player_x_sub + ram16(g, 0u));
    uint8_t value = 0u;
    if ((ram8(g, 1u) & 0x80u) == 0u) {
        value = 0u;
    } else {
        value = 0xFFu;
    }
    uint8_t value_2 = (value + ram8(g, WRAM_PLAYER_X + 1u)) + (((uint32_t)player_x_sub + ram16(g, 0u) > 0xFFFFu) ? 1u : 0u);
    set_ram8(g, WRAM_PLAYER_X + 1u, value_2);
}

ROUTINE(set_max_health) {
    uint8_t tanks = 0u;
    for (uint8_t found = ram8(g, WRAM_HEART_TANKS); found != 0u; found >>= 1) {
        tanks += found & 1u;
    }
    set_a8(g, tanks * 2u + 0x10u);
    set_ram8(g, WRAM_MAX_HEALTH, (uint8_t)g->a);
    g->x = 0u;
}

ROUTINE(lift_player_in_air) {
    if ((ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) & 4u) != 0u) {
        return;
    }
    set_ram16(g, 0u, 0xFFE0u);
    check_player_pushable(g);
    if (!g->z) {
        if ((ram16(g, 0u) & 0x8000u) == 0u) {
            if ((ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) & 4u) != 0u) {
                return;
            }
        } else if ((ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) & 8u) != 0u) {
            return;
        }
        uint16_t player_y_sub = ram16(g, WRAM_PLAYER_Y_SUB);
        set_ram16(g, WRAM_PLAYER_Y_SUB, player_y_sub + ram16(g, 0u));
        uint8_t value = 0u;
        if ((ram8(g, 1u) & 0x80u) == 0u) {
            value = 0u;
        } else {
            value = 0xFFu;
        }
        uint8_t value_2 = (value + ram8(g, WRAM_PLAYER_Y + 1u)) + (((uint32_t)player_y_sub + ram16(g, 0u) > 0xFFFFu) ? 1u : 0u);
        set_ram8(g, WRAM_PLAYER_Y + 1u, value_2);
    }
}

ROUTINE(push_player_y) {
    set_ram16(g, 0u, 0u - g->a);
    check_player_pushable(g);
    if (!g->z) {
        if ((ram16(g, 0u) & 0x8000u) == 0u) {
            if ((ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) & 4u) != 0u) {
                return;
            }
        } else if ((ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) & 8u) != 0u) {
            return;
        }
        uint16_t player_y_sub = ram16(g, WRAM_PLAYER_Y_SUB);
        set_ram16(g, WRAM_PLAYER_Y_SUB, player_y_sub + ram16(g, 0u));
        uint8_t value = 0u;
        if ((ram8(g, 1u) & 0x80u) == 0u) {
            value = 0u;
        } else {
            value = 0xFFu;
        }
        uint8_t value_2 = (value + ram8(g, WRAM_PLAYER_Y + 1u)) + (((uint32_t)player_y_sub + ram16(g, 0u) > 0xFFFFu) ? 1u : 0u);
        set_ram8(g, WRAM_PLAYER_Y + 1u, value_2);
    }
}

ROUTINE(check_player_pushable) {
    bool flag = false;
    if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
        flag = (ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u;
    } else if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x10u) {
        flag = ram8(g, WRAM_PLAYER_SUB_STATE) == 0x10u;
    } else if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x12u) {
        flag = ram8(g, WRAM_PLAYER_SUB_STATE) == 0x12u;
    } else if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x4Au) {
        flag = ram8(g, WRAM_PLAYER_SUB_STATE) == 0x4Au;
    } else if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x4Cu) {
        flag = ram8(g, WRAM_PLAYER_SUB_STATE) == 0x4Cu;
    } else {
        flag = ram8(g, WRAM_PLAYER_SUB_STATE) == 0x2Cu;
    }
    g->z = flag;
}
