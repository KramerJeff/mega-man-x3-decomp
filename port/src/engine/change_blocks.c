#include "helpers.h"

#define AT_X 0x0000u
#define AT_Y 0x0002u
#define TILE_STEP 0x0008u
#define RUN_VRAM 0x000Cu
#define REST_VRAM 0x0012u
#define FIRST_LINE 0x0014u
#define SECOND_LINE 0x0018u
#define RUN_BLOCKS 0x001Cu
#define REST_BLOCKS 0x001Eu
#define VIEW_EDGE 0x0022u
#define BLOCK_NUMBERS 0x0024u
#define REST_COUNT 0x0026u
#define LAYER_OFFSET 0x0028u
#define RUN_COUNT WRAM_DRAW_X
#define RUN_STARTED WRAM_DRAW_Y
#define RUN_MODE WRAM_DRAW_LAST_X
#define RUN_AXIS WRAM_DRAW_LAST_Y
#define PATCH_BANK 0x050000u
#define RAM_BANK 0x7Eu
#define BACK_VRAM 0x5800u
#define END_OF_BACK_VRAM 0x6000u
#define LONG_QUEUE_MASK 0x07FFu
#define TILEMAP_ROW 0x001Fu
#define TILEMAP_COLUMN 0x03E0u

static uint16_t patch_word(Game *g, uint32_t at) {
    return mem16(g, PATCH_BANK | at);
}

ROUTINE(change_blocks) {
    set_ram8(g, 0x002Cu, 0u);
    set_ram8(g, 0x002Du, 0u);
    set_ram8(g, 0x002Eu, 0u);
    set_ram8(g, 0x002Fu, 0u);
    uint16_t own_page = g->dp;
    uint8_t own_bank = g->db;
    g->db = 5u;
    g->dp = 0u;
    set_ram16(g, 0x0020u, rom16(g, CHANGE_BLOCKS_AT_DATA + (uint16_t)((uint8_t)((uint8_t)g->a << 1) + rom16(g, CHANGE_BLOCKS_AT_DATA + (uint16_t)(ram8(g, WRAM_STAGE) << 1)))));
    set_ram16(g, WRAM_DRAW_VRAM, 0x5000u);
    set_ram16(g, WRAM_DRAW_BLOCKS, ram16(g, WRAM_BLOCKS_FRONT));
    uint16_t index_4 = 0u;
    if (mem16(g, 0x050000u + (uint32_t)ram16(g, 0x0020u)) != 0u) {
        uint16_t index = 0u;
        if ((mem8(g, 0x050000u + (uint32_t)ram16(g, 0x0020u)) & 1u) != 0u) {
            index = 0u;
        } else {
            set_ram16(g, WRAM_DRAW_VRAM, 0x5800u);
            set_ram16(g, WRAM_DRAW_BLOCKS, ram16(g, WRAM_BLOCKS_BACK));
            index = 0x7E00u;
        }
        set_ram16(g, 0x0028u, index);
        uint16_t index_2 = 1u;
        uint16_t index_3 = 0u;
        uint16_t value = 0u;
        for (;;) {
            set_ram16(g, WRAM_DRAW_Y, 0u);
            set_ram16(g, WRAM_DRAW_X, 0u);
            set_ram16(g, WRAM_DRAW_LAST_Y, 0u);
            uint8_t value_3 = mem8(g, 0x050000u + (uint32_t)ram16(g, 0x0020u) + index_2) & 0x7Fu;
            if (value_3 == 0u) {
                break;
            }
            uint16_t value_2 = value_3 >> 1;
            if ((mem8(g, 0x050000u + (uint32_t)ram16(g, 0x0020u) + index_2) & 1u) == 0u) {
                index_3 = 0x0020u;
            } else {
                add_ram16(g, WRAM_DRAW_LAST_Y, 1);
                add_ram16(g, WRAM_DRAW_LAST_Y, 1);
                index_3 = 1u;
            }
            set_ram16(g, 8u, index_3);
            set_ram16(g, 0x0Au, value_2);
            set_ram16(g, WRAM_DRAW_LAST_X, mem8(g, 0x050000u + (uint32_t)ram16(g, 0x0020u) + index_2) & 0x81u);
            set_ram16(g, 0u, mem16(g, 0x050000u + (uint32_t)ram16(g, 0x0020u) + (uint16_t)(index_2 + 1u)) + ram16(g, 0x002Cu));
            set_ram16(g, 2u, mem16(g, 0x050000u + (uint32_t)ram16(g, 0x0020u) + (uint16_t)(index_2 + 3u)) + ram16(g, 0x002Eu));
            set_ram16(g, 0x0024u, mem16(g, 0x050000u + (uint32_t)ram16(g, 0x0020u) + (uint16_t)(index_2 + 5u)) + ram16(g, 0x0020u));
            do {
                if (ram16(g, 0x0028u) != 0u) {
                    block_address_back_long(g);
                    value = g->a;
                } else {
                    block_address_front_long(g);
                    value = g->a;
                }
                set_ram16(g, WRAM_BLOCK_MAP + (uint16_t)(value + ram16(g, 0x0028u)), mem16(g, 0x050000u + (uint32_t)ram16(g, 0x0024u)));
                change_blocks_add_visible(g);
                add_ram16(g, 0x0024u, 1);
                add_ram16(g, 0x0024u, 1);
                set_near16(g, ram16(g, WRAM_DRAW_LAST_Y), near16(g, ram16(g, WRAM_DRAW_LAST_Y)) + 0x0010u);
                add_ram16(g, 0x0Au, -1);
            } while (ram16(g, 0x0Au) != 0u);
            if (ram16(g, WRAM_DRAW_X) != 0u) {
                change_blocks_upload_run(g);
            }
            index_2 = index_2 + 7u;
        }
        index_4 = index_2;
    } else {
        index_4 = (uint8_t)((uint8_t)g->a << 1);
    }
    g->db = own_bank;
    g->dp = own_page;
    g->y = index_4;
}

ROUTINE(change_blocks_at) {
    uint16_t own_page = g->dp;
    uint8_t own_bank = g->db;
    g->db = 5u;
    g->dp = 0u;
    set_ram16(g, 0x0020u, rom16(g, CHANGE_BLOCKS_AT_DATA + (uint16_t)((uint8_t)((uint8_t)g->a << 1) + rom16(g, CHANGE_BLOCKS_AT_DATA + (uint16_t)(ram8(g, WRAM_STAGE) << 1)))));
    set_ram16(g, WRAM_DRAW_VRAM, 0x5000u);
    set_ram16(g, WRAM_DRAW_BLOCKS, ram16(g, WRAM_BLOCKS_FRONT));
    uint16_t index_4 = 0u;
    uint16_t index_5 = 0u;
    uint16_t value_2 = 0u;
    if (mem16(g, 0x050000u + (uint32_t)ram16(g, 0x0020u)) != 0u) {
        uint16_t index = 0u;
        if ((mem8(g, 0x050000u + (uint32_t)ram16(g, 0x0020u)) & 1u) != 0u) {
            index = 0u;
        } else {
            set_ram16(g, WRAM_DRAW_VRAM, 0x5800u);
            set_ram16(g, WRAM_DRAW_BLOCKS, ram16(g, WRAM_BLOCKS_BACK));
            index = 0x7E00u;
        }
        set_ram16(g, 0x0028u, index);
        uint16_t index_2 = 1u;
        uint16_t index_3 = 0u;
        uint16_t value = 0u;
        uint8_t value_4 = 0u;
        for (;;) {
            set_ram16(g, WRAM_DRAW_Y, 0u);
            set_ram16(g, WRAM_DRAW_X, 0u);
            set_ram16(g, WRAM_DRAW_LAST_Y, 0u);
            value_4 = mem8(g, 0x050000u + (uint32_t)ram16(g, 0x0020u) + index_2) & 0x7Fu;
            if (value_4 == 0u) {
                break;
            }
            uint16_t value_3 = value_4 >> 1;
            if ((mem8(g, 0x050000u + (uint32_t)ram16(g, 0x0020u) + index_2) & 1u) == 0u) {
                index_3 = 0x0020u;
            } else {
                add_ram16(g, WRAM_DRAW_LAST_Y, 1);
                add_ram16(g, WRAM_DRAW_LAST_Y, 1);
                index_3 = 1u;
            }
            set_ram16(g, 8u, index_3);
            set_ram16(g, 0x0Au, value_3);
            set_ram16(g, WRAM_DRAW_LAST_X, mem8(g, 0x050000u + (uint32_t)ram16(g, 0x0020u) + index_2) & 0x81u);
            set_ram16(g, 0u, mem16(g, 0x050000u + (uint32_t)ram16(g, 0x0020u) + (uint16_t)(index_2 + 1u)) + ram16(g, 0x002Cu));
            set_ram16(g, 2u, mem16(g, 0x050000u + (uint32_t)ram16(g, 0x0020u) + (uint16_t)(index_2 + 3u)) + ram16(g, 0x002Eu));
            set_ram16(g, 0x0024u, mem16(g, 0x050000u + (uint32_t)ram16(g, 0x0020u) + (uint16_t)(index_2 + 5u)) + ram16(g, 0x0020u));
            do {
                if (ram16(g, 0x0028u) != 0u) {
                    block_address_back_long(g);
                    value = g->a;
                } else {
                    block_address_front_long(g);
                    value = g->a;
                }
                set_ram16(g, WRAM_BLOCK_MAP + (uint16_t)(value + ram16(g, 0x0028u)), mem16(g, 0x050000u + (uint32_t)ram16(g, 0x0024u)));
                change_blocks_add_visible(g);
                add_ram16(g, 0x0024u, 1);
                add_ram16(g, 0x0024u, 1);
                set_near16(g, ram16(g, WRAM_DRAW_LAST_Y), near16(g, ram16(g, WRAM_DRAW_LAST_Y)) + 0x0010u);
                add_ram16(g, 0x0Au, -1);
            } while (ram16(g, 0x0Au) != 0u);
            if (ram16(g, WRAM_DRAW_X) != 0u) {
                change_blocks_upload_run(g);
            }
            index_2 = index_2 + 7u;
        }
        value_2 = value_4;
        index_4 = 0x0020u;
        index_5 = index_2;
    } else {
        value_2 = mem16(g, 0x050000u + (uint32_t)ram16(g, 0x0020u));
        index_4 = 0u;
        index_5 = (uint8_t)((uint8_t)g->a << 1);
    }
    g->db = own_bank;
    g->dp = own_page;
    g->a = value_2;
    g->x = index_4;
    g->y = index_5;
}

ROUTINE(change_blocks_add_visible) {
    change_blocks_check_near_screen(g);
    if (!g->z && g->c) {
        return;
    }
    add_ram16(g, RUN_COUNT, 1);
    if (ram16(g, RUN_STARTED) == 0u) {
        set_ram16(g, RUN_STARTED, 1u);
        set_ram16(g, RUN_BLOCKS, ram16(g, BLOCK_NUMBERS));
        change_blocks_vram_address(g);
    }
}

static bool is_near(Game *g, uint32_t place, uint32_t layer_place, uint16_t half_view, uint16_t reach) {
    uint16_t middle = (uint16_t)(ram16(g, layer_place) + half_view);
    uint16_t distance = (uint16_t)((ram16(g, place) & 0xFFF0u) + 8u - middle + reach);
    uint16_t limit = (uint16_t)(reach * 2u);
    set_ram16(g, VIEW_EDGE, middle);
    g->c = distance >= limit;
    g->z = distance == limit;
    return !g->c;
}

ROUTINE(change_blocks_check_near_screen) {
    bool is_front = ram16(g, LAYER_OFFSET) == 0u;
    if (is_near(g, AT_X, is_front ? WRAM_CAMERA_X : WRAM_BACK_LAYER_X, 0x80u, 0x98u)) {
        is_near(g, AT_Y, is_front ? WRAM_CAMERA_Y : WRAM_BACK_LAYER_Y, 0x70u, 0x78u);
    }
}

ROUTINE(change_blocks_upload_run) {
    uint16_t place = g->y;
    if ((ram16(g, TILE_STEP) & 1u) != 0u) {
        change_blocks_split_column(g);
    } else {
        change_blocks_split_row(g);
    }
    if (!g->c) {
        change_blocks_queue_tiles(g);
        set_ram16(g, RUN_VRAM, ram16(g, REST_VRAM));
        set_ram16(g, RUN_BLOCKS, ram16(g, REST_BLOCKS));
        set_ram16(g, RUN_COUNT, ram16(g, REST_COUNT));
    }
    change_blocks_queue_tiles(g);
    g->y = place;
}

static void split_run(Game *g, uint16_t first_count) {
    set_ram16(g, REST_VRAM, ram16(g, RUN_VRAM));
    set_ram16(g, REST_BLOCKS, ram16(g, RUN_BLOCKS));
    set_ram16(g, REST_COUNT, first_count);
    add_ram16(g, RUN_COUNT, -(int)first_count);
    add_ram16(g, RUN_BLOCKS, first_count * 2);
}

ROUTINE(change_blocks_split_row) {
    uint16_t vram = ram16(g, RUN_VRAM);
    uint16_t line_end = vram | TILEMAP_ROW;
    uint16_t end = (uint16_t)(ram16(g, RUN_COUNT) * 2u - 1u + vram);
    uint16_t next = (uint16_t)((vram & ~TILEMAP_ROW) + 0x400u);
    uint16_t layer_end = ram16(g, LAYER_OFFSET) == 0u ? BACK_VRAM : END_OF_BACK_VRAM;
    set_ram16(g, VIEW_EDGE, end);
    g->c = line_end >= end;
    if (g->c) {
        return;
    }
    split_run(g, (uint16_t)(line_end + 1u - vram) >> 1);
    set_ram16(g, VIEW_EDGE, layer_end);
    set_ram16(g, RUN_VRAM, next < layer_end ? next : (uint16_t)(next - 0x800u));
}

ROUTINE(change_blocks_split_column) {
    uint16_t vram = ram16(g, RUN_VRAM);
    uint16_t column_end = vram | TILEMAP_COLUMN;
    uint16_t end = (uint16_t)((ram16(g, RUN_COUNT) - 1u) * 0x40u + vram);
    set_ram16(g, VIEW_EDGE, end);
    g->c = column_end >= end;
    if (g->c) {
        return;
    }
    split_run(g, (uint16_t)(column_end + 0x20u - vram) >> 6);
    set_ram16(g, RUN_VRAM, vram & (uint16_t)~TILEMAP_COLUMN);
}

static void start_line(Game *g, uint32_t line, uint16_t at, uint16_t vram) {
    uint32_t to = at;
    set_ram16(g, line, at);
    set_ram16(g, line + 2u, RAM_BANK);
    set_ram8(g, to, ram8(g, RUN_MODE));
    set_ram16(g, to + 1u, vram);
    set_ram8(g, to + 3u, (uint8_t)(ram16(g, RUN_COUNT) * 4u));
}

ROUTINE(change_blocks_queue_tiles) {
    uint16_t first = (uint16_t)((ram16(g, WRAM_VRAM_LONG_QUEUE_SIZE) & LONG_QUEUE_MASK) + (uint16_t)WRAM_VRAM_LONG_QUEUE);
    uint16_t second = (uint16_t)(ram16(g, RUN_COUNT) * 4u + 4u + first);
    uint16_t vram = ram16(g, RUN_VRAM);
    uint32_t bank_place = ram16(g, LAYER_OFFSET) == 0u ? WRAM_BLOCKS_FRONT : WRAM_BLOCKS_BACK;
    uint8_t bank = g->db;
    start_line(g, FIRST_LINE, first, vram);
    start_line(g, SECOND_LINE, second, (uint16_t)(vram + ram16(g, TILE_STEP)));
    g->y = 4u;
    do {
        uint16_t number = patch_word(g, ram16(g, RUN_BLOCKS));
        set_ram16(g, BLOCK_NUMBERS, (uint16_t)(number * 8u + ram16(g, WRAM_DRAW_BLOCKS)));
        g->db = ram8(g, bank_place + 2u);
        if (ram16(g, RUN_AXIS) != 0u) {
            change_blocks_copy_down(g);
        } else {
            change_blocks_copy_across(g);
        }
        add_ram16(g, RUN_BLOCKS, 2);
        add_ram16(g, RUN_COUNT, -1);
    } while (ram16(g, RUN_COUNT) != 0u);
    g->db = bank;
    set_ram16(g, WRAM_VRAM_LONG_QUEUE_SIZE, (uint16_t)(g->y + second - (uint16_t)WRAM_VRAM_LONG_QUEUE));
}

ROUTINE(change_blocks_copy_across) {
    uint16_t value = mem16(g, ((uint32_t)g->db << 16) + (uint32_t)ram16(g, 0x0024u));
    add_ram16(g, 0x0024u, 1);
    add_ram16(g, 0x0024u, 1);
    set_mem16(g, ram24(g, 0x14u) + g->y, value);
    uint16_t value_2 = mem16(g, ((uint32_t)g->db << 16) + (uint32_t)ram16(g, 0x0024u));
    add_ram16(g, 0x0024u, 1);
    add_ram16(g, 0x0024u, 1);
    set_mem16(g, ram24(g, 0x14u) + (uint16_t)(g->y + 2u), value_2);
    uint16_t value_3 = mem16(g, ((uint32_t)g->db << 16) + (uint32_t)ram16(g, 0x0024u));
    add_ram16(g, 0x0024u, 1);
    add_ram16(g, 0x0024u, 1);
    set_mem16(g, ram24(g, 0x18u) + g->y, value_3);
    uint16_t value_4 = mem16(g, ((uint32_t)g->db << 16) + (uint32_t)ram16(g, 0x0024u));
    add_ram16(g, 0x0024u, 1);
    add_ram16(g, 0x0024u, 1);
    set_mem16(g, ram24(g, 0x18u) + (uint16_t)(g->y + 2u), value_4);
    g->y = g->y + 4u;
}

ROUTINE(change_blocks_copy_down) {
    uint16_t value = mem16(g, ((uint32_t)g->db << 16) + (uint32_t)ram16(g, 0x0024u));
    add_ram16(g, 0x0024u, 1);
    add_ram16(g, 0x0024u, 1);
    set_mem16(g, ram24(g, 0x14u) + g->y, value);
    uint16_t value_2 = mem16(g, ((uint32_t)g->db << 16) + (uint32_t)ram16(g, 0x0024u));
    add_ram16(g, 0x0024u, 1);
    add_ram16(g, 0x0024u, 1);
    set_mem16(g, ram24(g, 0x18u) + g->y, value_2);
    uint16_t value_3 = mem16(g, ((uint32_t)g->db << 16) + (uint32_t)ram16(g, 0x0024u));
    add_ram16(g, 0x0024u, 1);
    add_ram16(g, 0x0024u, 1);
    set_mem16(g, ram24(g, 0x14u) + (uint16_t)(g->y + 2u), value_3);
    uint16_t value_4 = mem16(g, ((uint32_t)g->db << 16) + (uint32_t)ram16(g, 0x0024u));
    add_ram16(g, 0x0024u, 1);
    add_ram16(g, 0x0024u, 1);
    set_mem16(g, ram24(g, 0x18u) + (uint16_t)(g->y + 2u), value_4);
    g->y = g->y + 4u;
}

ROUTINE(change_blocks_vram_address) {
    uint16_t x = ram16(g, AT_X);
    uint16_t y = ram16(g, AT_Y);
    set_ram16(g, RUN_VRAM, (uint16_t)(ram16(g, WRAM_DRAW_VRAM) + ((x & 0x100u) << 2) + ((x & 0xF0u) >> 3) + ((y & 0xF0u) << 2)));
}
