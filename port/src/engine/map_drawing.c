#include "helpers.h"

#define AT_X 0x00u
#define AT_Y 0x02u
#define CELL_VRAM 0x10u
#define CELL_LAYOUT 0x14u
#define LAYOUT_FROM 0x10u
#define SCREENS_FROM 0x18u
#define BIG_BLOCKS_FROM 0x20u
#define LAYER 0xD6u
#define FRONT_VRAM 0x5000u
#define BACK_VRAM 0x5800u
#define BLOCK_PIXELS 0x10u
#define VIEW_WIDTH 0x100u
#define LAYOUT_WIDTH 0x20u
#define LAYOUT_BYTES 0x400u
#define END_OF_LAYOUT 0xFFu
#define SAME_VALUE 0x80u

typedef struct {
    uint16_t vram;
    uint32_t x;
    uint32_t y;
    uint32_t last_x;
    uint32_t last_y;
    uint32_t layout;
    uint32_t block_map;
    uint32_t blocks;
} Layer;

static const Layer FRONT = {
    FRONT_VRAM, WRAM_CAMERA_X, WRAM_CAMERA_Y, WRAM_CAMERA_LAST_X, WRAM_CAMERA_LAST_Y,
    WRAM_MAP_FRONT, WRAM_BLOCK_MAP, WRAM_BLOCKS_FRONT
};

static const Layer BACK = {
    BACK_VRAM, WRAM_BACK_LAYER_X, WRAM_BACK_LAYER_Y, WRAM_BACK_LAYER_LAST_X, WRAM_BACK_LAYER_LAST_Y,
    WRAM_MAP_BACK, WRAM_BLOCK_MAP + 0x7E00u, WRAM_BLOCKS_BACK
};

static void draw_screen(Game *g) {
    uint8_t bank = g->db;
    g->a = 0xF0u;
    for (;;) {
        for (uint32_t i = 0u; i < 2u; i++) {
            draw_screen_row(g);
            if (g->n) {
                g->db = bank;
                return;
            }
        }
        uint16_t row = g->a;
        task_yield(g);
        g->a = row;
    }
}

ROUTINE(draw_front_screen) {
    select_front_layer(g);
    draw_screen(g);
}

ROUTINE(draw_back_screen) {
    select_back_layer(g);
    draw_screen(g);
}

static void set_place(Game *g, uint16_t x, uint16_t y) {
    set_obj16(g, AT_X, x);
    set_obj16(g, AT_Y, y);
}

ROUTINE(draw_screen_row) {
    uint16_t row = g->a;
    set_place(g, ram16(g, WRAM_DRAW_X), (uint16_t)(row + ram16(g, WRAM_DRAW_Y)));
    draw_map_row(g);
    g->a = (uint16_t)(row - BLOCK_PIXELS);
    g->n = g->a >= 0x8000u;
}

ROUTINE(draw_back_row) {
    uint16_t own_page = g->dp;
    uint8_t own_bank = g->db;
    g->dp = 0u;
    select_back_layer(g);
    draw_map_row(g);
    g->dp = own_page;
    g->db = own_bank;
}

static void draw_edges(Game *g) {
    check_layer_moved_x(g);
    if (!g->z) {
        draw_edge_column(g);
    }
    check_layer_moved_y(g);
    if (!g->z) {
        draw_edge_row(g);
    }
}

ROUTINE(draw_front_edges) {
    uint16_t page = g->dp;
    uint8_t bank = g->db;
    g->dp = 0u;
    select_front_layer(g);
    draw_edges(g);
    g->db = bank;
    g->dp = page;
}

ROUTINE(draw_back_edges) {
    uint16_t page = g->dp;
    uint8_t bank = g->db;
    g->dp = 0u;
    select_back_layer(g);
    draw_edges(g);
    g->db = bank;
    g->dp = page;
}

static void compare_tiles(Game *g, uint32_t now, uint32_t last) {
    uint16_t moved = (uint16_t)((ram16(g, last) & 0xFFF8u) - (ram16(g, now) & 0xFFF8u));
    g->z = moved == 0u;
    g->n = moved >= 0x8000u;
}

ROUTINE(check_layer_moved_x) {
    compare_tiles(g, WRAM_DRAW_X, WRAM_DRAW_LAST_X);
}

ROUTINE(check_layer_moved_y) {
    compare_tiles(g, WRAM_DRAW_Y, WRAM_DRAW_LAST_Y);
}

ROUTINE(draw_edge_column) {
    set_place(g, (uint16_t)(ram16(g, WRAM_DRAW_X) + (g->n ? VIEW_WIDTH : 0u)), ram16(g, WRAM_DRAW_Y));
    draw_map_column(g);
}

ROUTINE(draw_edge_row) {
    if (g->n) {
        set_ram16(g, 2u, ram16(g, WRAM_DRAW_Y) + 0x00E8u);
        set_ram16(g, 0u, ram16(g, WRAM_DRAW_X));
        draw_map_row(g);
        return;
    }
    set_ram16(g, 2u, ram16(g, WRAM_DRAW_Y));
    set_ram16(g, 0u, ram16(g, WRAM_DRAW_X));
    draw_map_row(g);
}

ROUTINE(draw_map_column) {
    queue_map_column(g);
}

ROUTINE(draw_map_row) {
    queue_map_row(g);
}

ROUTINE(queue_map_column) {
    uint16_t second = g->y;
    find_map_cell(g);
    set_ram8(g, 0xF001u + ram16(g, WRAM_VRAM_LONG_QUEUE_SIZE), ram8(g, 0x10u) & 0x1Fu);
    set_ram8(g, 0xF045u + ram16(g, WRAM_VRAM_LONG_QUEUE_SIZE), ram8(g, 0xF001u + ram16(g, WRAM_VRAM_LONG_QUEUE_SIZE)) + 1u);
    set_ram8(g, 0xF002u + ram16(g, WRAM_VRAM_LONG_QUEUE_SIZE), high_byte(ram16(g, 0x10u) & 0xFC1Fu));
    set_ram8(g, 0xF046u + ram16(g, WRAM_VRAM_LONG_QUEUE_SIZE), high_byte(ram16(g, 0x10u) & 0xFC1Fu));
    set_ram8(g, 0xF000u + ram16(g, WRAM_VRAM_LONG_QUEUE_SIZE), 0x81u);
    set_ram8(g, 0xF044u + ram16(g, WRAM_VRAM_LONG_QUEUE_SIZE), 0x81u);
    set_ram8(g, 0xF003u + ram16(g, WRAM_VRAM_LONG_QUEUE_SIZE), 0x40u);
    set_ram8(g, 0xF047u + ram16(g, WRAM_VRAM_LONG_QUEUE_SIZE), 0x40u);
    set_ram16(g, 0x0Eu, (ram8(g, 2u) & 0xF0u) >> 2);
    set_ram16(g, 4u, (ram8(g, 2u) & 0xF0u) >> 4);
    set_ram16(g, 6u, 0x0010u);
    set_ram16(g, 4u, 0x0010u - ram16(g, 4u));
    uint16_t index = (ram16(g, WRAM_VRAM_LONG_QUEUE_SIZE) + 4u) + ram16(g, 0x0Eu);
    bool leaving = false;
    uint16_t value = 0u;
    uint16_t value_2 = 0u;
    uint16_t value_3 = 0u;
    uint16_t value_4 = 0u;
    do {
        g->db = 0x7Eu;
        set_ram16(g, 0x0Eu, (((mem8(g, 0x7E0000u + (uint32_t)ram16(g, 0x14u)) << 8) | 0u) << 1) + ram16(g, WRAM_DRAW_BLOCK_MAP));
        set_ram16(g, 0x0Eu, ((ram8(g, 0u) & 0xF0u) >> 3) + ram16(g, 0x0Eu));
        set_ram16(g, 0x18u, ((ram8(g, 2u) & 0xF0u) << 1) + ram16(g, 0x0Eu));
        uint16_t index_2 = index;
        leaving = false;
        for (;;) {
            g->db = 0x7Eu;
            set_ram16(g, 0x1Cu, (mem16(g, 0x7E0000u + (uint32_t)ram16(g, 0x18u)) << 3) + ram16(g, WRAM_DRAW_BLOCKS));
            g->db = ram8(g, WRAM_DRAW_BLOCKS + 2u);
            value = mem16(g, ((uint32_t)g->db << 16) + (uint32_t)ram16(g, 0x1Cu));
            add_ram16(g, 0x1Cu, 1);
            add_ram16(g, 0x1Cu, 1);
            set_ram16(g, 0xF000u + index_2, value);
            value_2 = mem16(g, ((uint32_t)g->db << 16) + (uint32_t)ram16(g, 0x1Cu));
            add_ram16(g, 0x1Cu, 1);
            add_ram16(g, 0x1Cu, 1);
            set_ram16(g, 0xF044u + index_2, value_2);
            value_3 = mem16(g, ((uint32_t)g->db << 16) + (uint32_t)ram16(g, 0x1Cu));
            add_ram16(g, 0x1Cu, 1);
            add_ram16(g, 0x1Cu, 1);
            set_ram16(g, 0xF000u + (uint16_t)(index_2 + 2u), value_3);
            value_4 = mem16(g, ((uint32_t)g->db << 16) + (uint32_t)ram16(g, 0x1Cu));
            add_ram16(g, 0x1Cu, 1);
            add_ram16(g, 0x1Cu, 1);
            set_ram16(g, 0xF044u + (uint16_t)(index_2 + 2u), value_4);
            add_ram16(g, 0x18u, 32);
            add_ram16(g, 6u, -1);
            if (ram16(g, 6u) == 0u) {
                break;
            }
            add_ram16(g, 4u, -1);
            if (ram16(g, 4u) != 0u) {
                index_2 = index_2 + 4u;
                continue;
            }
            set_ram16(g, 0x14u, (((ram16(g, 0x14u) - ram16(g, WRAM_DRAW_LAYOUT)) + 0x0020u) & 0x03FFu) + ram16(g, WRAM_DRAW_LAYOUT));
            set_ram16(g, 2u, (ram16(g, 2u) & 0xFF00u) + 0x0100u);
            index = index_2 - 0x003Cu;
            leaving = true;
            break;
        }
    } while (leaving);
    add_ram16(g, WRAM_VRAM_LONG_QUEUE_SIZE, 136);
    g->y = second;
}

ROUTINE(queue_map_row) {
    find_map_cell(g);
    set_obj16(g, OBJ_X_SUB, (obj8(g, OBJ_ACTIVE) & 0xF0u) >> 4);
    set_obj16(g, OBJ_X_SUB, 0x0010u - obj16(g, OBJ_X_SUB));
    set_obj16(g, OBJ_X + 1u, 0x0012u - obj16(g, OBJ_X_SUB));
    set_obj16(g, OBJ_HITBOX, (ram16(g, WRAM_VRAM_LONG_QUEUE_SIZE) & 0x07FFu) + 0xF000u);
    set_obj16(g, OBJ_LAST_Y, ((((obj16(g, OBJ_X_SUB) << 2) + 4u) + (((obj16(g, OBJ_X_SUB) & 0x4000u) != 0u) ? 1u : 0u)) + obj16(g, OBJ_HITBOX)) + (((uint32_t)(uint16_t)(obj16(g, OBJ_X_SUB) << 2) + 4u + (((obj16(g, OBJ_X_SUB) & 0x4000u) != 0u) ? 1u : 0u) > 0xFFFFu) ? 1u : 0u));
    set_obj16(g, OBJ_LAST_X, 0x007Eu);
    set_obj16(g, OBJ_DAMAGE, 0x007Eu);
    uint8_t index = 0u;
    uint16_t value = 0u;
    uint16_t value_2 = 0u;
    uint16_t value_3 = 0u;
    uint16_t value_4 = 0u;
    uint16_t value_5 = 0u;
    for (;;) {
        set_mem8(g, obj24(g, OBJ_HITBOX) + 0u, 0x80u);
        set_mem8(g, obj24(g, OBJ_LAST_Y) + 0u, 0x80u);
        uint16_t group = obj16(g, OBJ_GROUP);
        set_mem16(g, obj24(g, OBJ_HITBOX) + 1u, group);
        uint16_t value_6 = group + 0x0020u;
        set_mem16(g, obj24(g, OBJ_LAST_Y) + 1u, value_6);
        uint8_t value_7 = obj8(g, OBJ_X_SUB) << 2;
        set_mem8(g, obj24(g, OBJ_HITBOX) + 3u, value_7);
        set_mem8(g, obj24(g, OBJ_LAST_Y) + 3u, value_7);
        g->db = 0x7Eu;
        set_obj16(g, OBJ_VISIBLE, (((mem8(g, 0x7E0000u + (uint32_t)obj16(g, OBJ_ANIM_STEP)) << 8) | 0u) << 1) + ram16(g, WRAM_DRAW_BLOCK_MAP));
        set_obj16(g, OBJ_VISIBLE, ((obj8(g, OBJ_ACTIVE) & 0xF0u) >> 3) + obj16(g, OBJ_VISIBLE));
        set_obj16(g, OBJ_TILE_BASE, ((obj8(g, OBJ_SUB_STATE) & 0xF0u) << 1) + obj16(g, OBJ_VISIBLE));
        index = 4u;
        do {
            g->db = 0x7Eu;
            set_obj16(g, OBJ_Y_SPEED, (mem16(g, 0x7E0000u + (uint32_t)obj16(g, OBJ_TILE_BASE)) << 3) + ram16(g, WRAM_DRAW_BLOCKS));
            g->db = ram8(g, WRAM_DRAW_BLOCKS + 2u);
            value_2 = mem16(g, ((uint32_t)g->db << 16) + (uint32_t)obj16(g, OBJ_Y_SPEED));
            add_obj16(g, OBJ_Y_SPEED, 1);
            add_obj16(g, OBJ_Y_SPEED, 1);
            set_mem16(g, obj24(g, OBJ_HITBOX) + index, value_2);
            value_3 = mem16(g, ((uint32_t)g->db << 16) + (uint32_t)obj16(g, OBJ_Y_SPEED));
            add_obj16(g, OBJ_Y_SPEED, 1);
            add_obj16(g, OBJ_Y_SPEED, 1);
            set_mem16(g, obj24(g, OBJ_HITBOX) + (uint8_t)(index + 2u), value_3);
            value_4 = mem16(g, ((uint32_t)g->db << 16) + (uint32_t)obj16(g, OBJ_Y_SPEED));
            add_obj16(g, OBJ_Y_SPEED, 1);
            add_obj16(g, OBJ_Y_SPEED, 1);
            set_mem16(g, obj24(g, OBJ_LAST_Y) + index, value_4);
            value_5 = mem16(g, ((uint32_t)g->db << 16) + (uint32_t)obj16(g, OBJ_Y_SPEED));
            add_obj16(g, OBJ_Y_SPEED, 1);
            add_obj16(g, OBJ_Y_SPEED, 1);
            set_mem16(g, obj24(g, OBJ_LAST_Y) + (uint8_t)(index + 2u), value_5);
            add_obj16(g, OBJ_TILE_BASE, 1);
            add_obj16(g, OBJ_TILE_BASE, 1);
            add_obj16(g, OBJ_X_SUB, -1);
            index = index + 4u;
        } while (obj16(g, OBJ_X_SUB) != 0u);
        if (obj16(g, OBJ_X + 1u) == 0u) {
            break;
        }
        set_obj16(g, OBJ_HITBOX, index + obj16(g, OBJ_LAST_Y));
        if (obj16(g, OBJ_X + 1u) < 0x0010u) {
            set_obj16(g, OBJ_X_SUB, obj16(g, OBJ_X + 1u));
            set_obj16(g, OBJ_X + 1u, 0u);
            value = obj16(g, OBJ_X_SUB);
        } else {
            add_obj16(g, OBJ_X + 1u, -16);
            set_obj16(g, OBJ_X_SUB, 0x0010u);
            value = 0x0010u;
        }
        set_obj16(g, OBJ_LAST_Y, (((value << 2) + 4u) + obj16(g, OBJ_HITBOX)) + (((uint16_t)(value << 2) >= 0xFFFCu) ? 1u : 0u));
        set_obj16(g, OBJ_VISIBLE, (obj16(g, OBJ_ANIM_STEP) + 1u) & 0x1Fu);
        set_obj16(g, OBJ_ANIM_STEP, (obj16(g, OBJ_ANIM_STEP) & 0xFFE0u) | obj16(g, OBJ_VISIBLE));
        set_obj16(g, OBJ_ACTIVE, (obj16(g, OBJ_ACTIVE) | 0x00FFu) + 1u);
        set_obj16(g, OBJ_GROUP, (obj16(g, OBJ_GROUP) ^ 0x0400u) & 0xFFE0u);
    }
    set_ram16(g, WRAM_VRAM_LONG_QUEUE_SIZE, (index + obj16(g, OBJ_LAST_Y)) - 0xF000u);
    g->y = index;
}

ROUTINE(redraw_front_block_long) {
    redraw_front_block(g);
}

ROUTINE(redraw_front_block) {
    uint16_t own_page = g->dp;
    uint8_t own_bank = g->db;
    g->dp = 0u;
    select_front_layer(g);
    uint16_t value_3 = (ram16(g, 0u) - ram16(g, WRAM_DRAW_X)) + 0x0010u;
    uint16_t value = 0u;
    if ((value_3 & 0x8000u) == 0u) {
        if (((uint16_t)((ram16(g, 0u) - ram16(g, WRAM_DRAW_X)) - 0x0110u) & 0x8000u) != 0u) {
            uint16_t value_2 = (ram16(g, 2u) - ram16(g, WRAM_DRAW_Y)) + 0x0010u;
            if ((value_2 & 0x8000u) == 0u) {
                if (((uint16_t)((ram16(g, 2u) - ram16(g, WRAM_DRAW_Y)) - 0x00F0u) & 0x8000u) != 0u) {
                    find_map_cell(g);
                    set_ram8(g, 0xF000u + ram16(g, WRAM_VRAM_LONG_QUEUE_SIZE), 0x80u);
                    set_ram8(g, 0xF008u + ram16(g, WRAM_VRAM_LONG_QUEUE_SIZE), 0x80u);
                    set_ram16(g, 0xF000u + (uint16_t)(ram16(g, WRAM_VRAM_LONG_QUEUE_SIZE) + 1u), ram16(g, 0x10u));
                    set_ram16(g, 0xF008u + (uint16_t)(ram16(g, WRAM_VRAM_LONG_QUEUE_SIZE) + 1u), ram16(g, 0x10u) + 0x0020u);
                    set_ram8(g, 0xF000u + (uint16_t)(ram16(g, WRAM_VRAM_LONG_QUEUE_SIZE) + 3u), 4u);
                    set_ram8(g, 0xF008u + (uint16_t)(ram16(g, WRAM_VRAM_LONG_QUEUE_SIZE) + 3u), 4u);
                    g->db = 0x7Eu;
                    set_ram16(g, 0x0Eu, (((mem8(g, 0x7E0000u + (uint32_t)ram16(g, 0x14u)) << 8) | 0u) << 1) + ram16(g, WRAM_DRAW_BLOCK_MAP));
                    set_ram16(g, 0x0Eu, ((ram8(g, 0u) & 0xF0u) >> 3) + ram16(g, 0x0Eu));
                    set_ram16(g, 0x18u, ((ram8(g, 2u) & 0xF0u) << 1) + ram16(g, 0x0Eu));
                    g->db = 0x7Eu;
                    set_ram16(g, 0x1Cu, (mem16(g, 0x7E0000u + (uint32_t)ram16(g, 0x18u)) << 3) + ram16(g, WRAM_DRAW_BLOCKS));
                    g->db = ram8(g, WRAM_DRAW_BLOCKS + 2u);
                    uint16_t value_4 = mem16(g, ((uint32_t)g->db << 16) + (uint32_t)ram16(g, 0x1Cu));
                    add_ram16(g, 0x1Cu, 1);
                    add_ram16(g, 0x1Cu, 1);
                    set_ram16(g, 0xF000u + (uint16_t)(ram16(g, WRAM_VRAM_LONG_QUEUE_SIZE) + 4u), value_4);
                    uint16_t value_5 = mem16(g, ((uint32_t)g->db << 16) + (uint32_t)ram16(g, 0x1Cu));
                    add_ram16(g, 0x1Cu, 1);
                    add_ram16(g, 0x1Cu, 1);
                    set_ram16(g, 0xF002u + (uint16_t)(ram16(g, WRAM_VRAM_LONG_QUEUE_SIZE) + 4u), value_5);
                    uint16_t value_6 = mem16(g, ((uint32_t)g->db << 16) + (uint32_t)ram16(g, 0x1Cu));
                    add_ram16(g, 0x1Cu, 1);
                    add_ram16(g, 0x1Cu, 1);
                    set_ram16(g, 0xF008u + (uint16_t)(ram16(g, WRAM_VRAM_LONG_QUEUE_SIZE) + 4u), value_6);
                    uint16_t value_7 = mem16(g, ((uint32_t)g->db << 16) + (uint32_t)ram16(g, 0x1Cu));
                    add_ram16(g, 0x1Cu, 1);
                    add_ram16(g, 0x1Cu, 1);
                    set_ram16(g, 0xF00Au + (uint16_t)(ram16(g, WRAM_VRAM_LONG_QUEUE_SIZE) + 4u), value_7);
                    add_ram16(g, WRAM_VRAM_LONG_QUEUE_SIZE, 16);
                    value = ram16(g, WRAM_VRAM_LONG_QUEUE_SIZE);
                } else {
                    value = value_2;
                }
            } else {
                value = value_2;
            }
        } else {
            value = value_3;
        }
    } else {
        value = value_3;
    }
    g->dp = own_page;
    g->db = own_bank;
    set_a8(g, value);
}

ROUTINE(find_map_cell) {
    uint16_t x = obj16(g, AT_X);
    uint16_t y = obj16(g, AT_Y);
    set_obj16(g, CELL_VRAM, (uint16_t)(ram16(g, WRAM_DRAW_VRAM) + ((x & 0x100u) << 2) + ((x & 0xF0u) >> 3) + ((y & 0xF0u) << 2)));
    set_obj16(g, CELL_LAYOUT, (uint16_t)(ram16(g, WRAM_DRAW_LAYOUT) + ((x >> 8) & 0x1Fu) + ((y & 0x1F00u) >> 3)));
}

static void select_layer(Game *g, const Layer *layer) {
    set_ram16(g, WRAM_DRAW_VRAM, layer->vram);
    set_ram16(g, WRAM_DRAW_X, ram16(g, layer->x));
    set_ram16(g, WRAM_DRAW_Y, ram16(g, layer->y));
    set_ram16(g, WRAM_DRAW_LAST_X, ram16(g, layer->last_x));
    set_ram16(g, WRAM_DRAW_LAST_Y, ram16(g, layer->last_y));
    set_ram16(g, WRAM_DRAW_LAYOUT, (uint16_t)layer->layout);
    set_ram16(g, WRAM_DRAW_BLOCK_MAP, (uint16_t)layer->block_map);
    set_ram16(g, WRAM_DRAW_BLOCKS, ram16(g, layer->blocks));
    set_ram8(g, WRAM_DRAW_BLOCKS + 2u, ram8(g, layer->blocks + 2u));
}

ROUTINE(select_front_layer) {
    select_layer(g, &FRONT);
}

ROUTINE(select_back_layer) {
    select_layer(g, &BACK);
}

ROUTINE(load_stage_maps) {
    clear_layer_layouts(g);
    pick_stage_map(g);
    set_obj16(g, 0xD6u, 0u);
    set_obj16(g, OBJ_GROUP, rom16(g, LOAD_STAGE_MAPS_DATA + g->x));
    set_obj16(g, OBJ_LAYER, rom16(g, LOAD_STAGE_MAPS_DATA + 2u + g->x));
    set_obj16(g, OBJ_TILE_BASE, rom16(g, LOAD_STAGE_MAPS_DATA_2 + g->x));
    set_obj16(g, OBJ_X_SPEED, rom16(g, LOAD_STAGE_MAPS_DATA_2 + 2u + g->x));
    set_obj16(g, OBJ_HITBOX, rom16(g, LOAD_STAGE_MAPS_DATA_3 + g->x));
    set_obj16(g, OBJ_LAST_X, rom16(g, LOAD_STAGE_MAPS_DATA_3 + 2u + g->x));
    set_ram16(g, WRAM_BLOCKS_FRONT, rom16(g, LOAD_STAGE_MAPS_BLOCKS_FRONT + g->x));
    set_ram16(g, WRAM_COLLISION_TABLE, rom16(g, LOAD_STAGE_MAPS_COLLISION_TABLE + g->x));
    set_ram8(g, WRAM_BLOCKS_FRONT + 2u, rom8(g, LOAD_STAGE_MAPS_BLOCKS_FRONT + 2u + g->x));
    set_ram8(g, WRAM_COLLISION_TABLE + 2u, rom8(g, LOAD_STAGE_MAPS_COLLISION_TABLE + 2u + g->x));
    unpack_layer_map(g);
    pick_stage_map(g);
    add_obj16(g, 0xD6u, 1);
    add_obj16(g, 0xD6u, 1);
    set_obj16(g, OBJ_GROUP, rom16(g, LOAD_STAGE_MAPS_DATA_4 + g->x));
    set_obj16(g, OBJ_LAYER, rom16(g, LOAD_STAGE_MAPS_DATA_4 + 2u + g->x));
    set_obj16(g, OBJ_TILE_BASE, rom16(g, LOAD_STAGE_MAPS_DATA_5 + g->x));
    set_obj16(g, OBJ_X_SPEED, rom16(g, LOAD_STAGE_MAPS_DATA_5 + 2u + g->x));
    set_obj16(g, OBJ_HITBOX, rom16(g, LOAD_STAGE_MAPS_DATA_6 + g->x));
    set_obj16(g, OBJ_LAST_X, rom16(g, LOAD_STAGE_MAPS_DATA_6 + 2u + g->x));
    set_ram16(g, WRAM_BLOCKS_BACK, rom16(g, LOAD_STAGE_MAPS_BLOCKS_BACK + g->x));
    set_ram8(g, WRAM_BLOCKS_BACK + 2u, rom8(g, LOAD_STAGE_MAPS_BLOCKS_BACK + 2u + g->x));
    unpack_layer_map(g);
}

static uint32_t pointer(const Game *g, uint32_t at) {
    return obj16(g, at) | ((uint32_t)obj8(g, at + 2u) << 16);
}

static void unpack_big_block(Game *g, uint32_t to, uint16_t number) {
    uint32_t from = pointer(g, BIG_BLOCKS_FROM) + (uint16_t)(number * 8u);
    set_ram16(g, to, mem16(g, from));
    set_ram16(g, to + 2u, mem16(g, from + 2u));
    set_ram16(g, to + 0x20u, mem16(g, from + 4u));
    set_ram16(g, to + 0x22u, mem16(g, from + 6u));
}

static void unpack_screen(Game *g, uint32_t to, uint32_t from) {
    for (uint32_t row = 0u; row < 8u; row++) {
        for (uint32_t column = 0u; column < 8u; column++) {
            unpack_big_block(g, to + row * 0x40u + column * 4u, mem16(g, from + row * 0x10u + column * 2u));
        }
    }
}

static void unpack_screen_numbers(Game *g, uint32_t from, uint16_t to) {
    uint8_t width = mem8(g, from);
    uint8_t rows = mem8(g, from + 1u);
    from += 3u;
    do {
        uint8_t left = width;
        uint16_t at = to;
        do {
            set_ram8(g, WRAM_MAP_FRONT + at++, mem8(g, from++));
        } while (--left != 0u);
        to = (uint16_t)(to + LAYOUT_WIDTH);
    } while (--rows != 0u);
}

ROUTINE(unpack_layer_map) {
    uint8_t layer = obj8(g, LAYER);
    uint8_t screens;
    uint32_t to;
    uint32_t from = pointer(g, SCREENS_FROM);
    unpack_layout(g);
    unpack_screen_numbers(g, pointer(g, LAYOUT_FROM), rom16(g, UNPACK_LAYER_MAP_DATA + layer));
    screens = mem8(g, pointer(g, LAYOUT_FROM) + 2u);
    to = WRAM_BLOCK_MAP + rom16(g, UNPACK_LAYER_MAP_DATA_3 + layer);
    for (uint32_t i = 0u; i < screens; i++) {
        unpack_screen(g, to + i * 0x200u, from + i * 0x80u);
    }
}

ROUTINE(unpack_layout) {
    uint32_t from = pointer(g, LAYOUT_FROM);
    uint32_t to = WRAM_VRAM_LONG_QUEUE;
    uint8_t head;
    for (uint32_t i = 0u; i < 3u; i++) {
        set_ram8(g, to++, mem8(g, from++));
    }
    while ((head = mem8(g, from)) != END_OF_LAYOUT) {
        uint8_t value = mem8(g, from + 1u);
        uint8_t left = head & 0x7Fu;
        from += 2u;
        do {
            set_ram8(g, to++, value);
            value = (uint8_t)(value + ((head & SAME_VALUE) != 0u ? 0u : 1u));
        } while (--left != 0u);
    }
    set_obj16(g, LAYOUT_FROM, (uint16_t)WRAM_VRAM_LONG_QUEUE);
    set_obj8(g, LAYOUT_FROM + 2u, 0x7Eu);
}

ROUTINE(clear_layer_layouts) {
    for (uint32_t i = 0u; i < LAYOUT_BYTES; i += 2u) {
        set_ram16(g, WRAM_MAP_FRONT + i, 0u);
        set_ram16(g, WRAM_MAP_BACK + i, 0u);
    }
}

ROUTINE(pick_stage_map) {
    uint8_t value = 0u;
    if (ram8(g, WRAM_STAGE) != 3u) {
        if (ram8(g, WRAM_STAGE) == 0x0Eu) {
            value = 0x10u;
        } else if (ram8(g, WRAM_STAGE) != 2u) {
            value = ram8(g, WRAM_STAGE);
        } else if ((ram8(g, WRAM_WEAPON_ENERGY + 4u) & 0x40u) == 0u) {
            value = ram8(g, WRAM_STAGE);
        } else {
            value = 0x0Eu;
        }
        set_ram8(g, 0u, value);
        g->x = (uint8_t)((value << 1) + ram8(g, 0u));
        return;
    }
    if ((ram8(g, WRAM_WEAPON_ENERGY + 2u) & 0x40u) != 0u) {
        value = 0x0Fu;
        set_ram8(g, 0u, value);
        g->x = (uint8_t)((value << 1) + ram8(g, 0u));
        return;
    }
    value = ram8(g, WRAM_STAGE);
    set_ram8(g, 0u, value);
    g->x = (uint8_t)((value << 1) + ram8(g, 0u));
}

ROUTINE(pick_stage_map_stage_3) {
    set_ram8(g, 0u, ram8(g, WRAM_STAGE));
}

ROUTINE(pick_stage_map_plain) {
    set_ram8(g, 0u, ram8(g, WRAM_STAGE));
}
