#include "engine/hardware.h"

#define TASK_SLOT_6 0x60u
#define PALETTE_BANK 0x0C0000u
#define PALETTE_LIST_END 0xFFFFu
#define SECTION_PALETTE_RECORD 3u
#define LINE_COLOURS 16u
#define PALETTE_OFFSET 0x02u
#define CHANGED_OFFSET 0x0Au
#define STAGE_4_CHANGED (WRAM_WEAPON_ENERGY + 0x0Eu)
#define STAGE_6_CHANGED (WRAM_WEAPON_ENERGY + 0x08u)
#define WEAPON_OWNED 0x40u
#define UNPACK_FILL_TASK 0xB3E6u
#define SHEET_VRAM 0x0048u
#define SHEET_VRAM_HIGH 0x0049u
#define SHEET_ATTR 0x004Au
#define PACKED_NUMBER 0x0098u
#define SHEET_ADDRESS 0x00EEu
#define SHEET_OFFSET 0x00F0u
#define GRAPHICS_SET_LIST 0x00F3u
#define UNPACK_BUSY 0x00F5u
#define UNPACK_TO 0x00F9u
#define TABLE_BANK 0x06u
#define UNPACK_RAM_BANK 0x7Fu
#define QUEUE_ENTRY 8u
#define QUEUE_ACROSS 0x80u
#define QUEUE_FULL 0x40u
#define NO_SHEET 0x8000u
#define LIST_END 0xFFu
#define PAUSE_MARK 0xFFu
#define LAST_PIECE 0x80u
#define LAST_PIECE_WORD 0x8000u
#define SHEET_DONE 0x02u
#define PIECE_VRAM 0x04u
#define SHEET_FROM 0x06u
#define PIECE_SIZE 0x08u
#define SET_POINTER 0x10u

static void start_task(Game *g, uint8_t slot, uint16_t task) {
    uint16_t page = g->dp;
    uint16_t x = g->x;
    g->dp = 0u;
    g->x = slot;
    g->a = task;
    task_start(g);
    g->x = x;
    g->dp = page;
}

ROUTINE(start_load_section_sprites_long) {
    start_load_section_sprites(g);
}

ROUTINE(start_load_section_sprites) {
    uint16_t slot = g->x;
    uint16_t second = g->y;
    uint16_t own_page = g->dp;
    g->dp = 0u;
    set_ram8(g, WRAM_GAME_SUB_STEP + 6u, 0x10u);
    g->a = 0xB1FCu;
    g->x = 0x0010u;
    task_start(g);
    g->dp = own_page;
    g->x = (uint8_t)slot;
    g->y = (uint8_t)second;
}

ROUTINE(task_load_section_sprites) {
    g->dp = 0u;
    g->db = 8u;
    set_ram16(g, 0x00F9u, 0u);
    set_ram16(g, WRAM_GAME_SUB_STEP + 14u, 0u);
    set_ram16(g, WRAM_GAME_SUB_STEP + 15u, 0u);
    set_ram16(g, 0u, ram8(g, WRAM_SECTION_DATA) << 1);
    uint16_t index = rom16(g, TASK_LOAD_SECTION_SPRITES_DATA - 1u + (uint16_t)(rom16(g, TASK_LOAD_SECTION_SPRITES_DATA - 1u + (uint16_t)(ram8(g, WRAM_STAGE) << 1)) + ram16(g, 0u)));
    while (rom8(g, TASK_LOAD_SECTION_SPRITES_DATA - 1u + index) != 0xFFu) {
        set_ram8(g, 0x0098u, rom8(g, TASK_LOAD_SECTION_SPRITES_DATA - 1u + index));
        start_unpack_graphics(g);
        do {
            yield_to_other_tasks(g);
        } while (ram8(g, WRAM_DRAW_COUNTS + 13u) != 0u);
        set_ram8(g, WRAM_GAME_SUB_STEP + 14u, rom8(g, TASK_LOAD_SECTION_SPRITES_DATA + index));
        set_ram8(g, WRAM_GAME_SUB_STEP + 15u, rom8(g, TASK_LOAD_SECTION_SPRITES_DATA_2 + index));
        upload_sprite_tiles(g);
        set_ram8(g, 0x004Au, ram8(g, 0x004Au) | (rom8(g, TASK_LOAD_SECTION_SPRITES_DATA_5 + index) >> 3));
        uint8_t own_bank = g->db;
        g->db = 6u;
        g->x = (rom8(g, TASK_LOAD_SECTION_SPRITES_DATA_4 + index) << 8) | rom8(g, TASK_LOAD_SECTION_SPRITES_DATA_5 + index);
        g->y = (rom8(g, TASK_LOAD_SECTION_SPRITES_DATA_4 + index) << 8) | rom8(g, TASK_LOAD_SECTION_SPRITES_DATA_3 + index);
        load_palette_set_at(g);
        g->db = own_bank;
        set_ram8(g, 0x18300u + ram8(g, 0x0098u), ram8(g, 0x004Au) | 0x20u);
        yield_to_other_tasks(g);
        index = index + 6u;
    }
    set_ram8(g, 0x1830Au, 4u);
    set_ram8(g, WRAM_GAME_SUB_STEP + 6u, 0u);
    g->db = 6u;
    task_end(g);
}

ROUTINE(yield_to_other_tasks) {
    uint8_t bank = g->db;
    g->db = TABLE_BANK;
    task_yield(g);
    g->db = bank;
}

static void clear_table(Game *g, uint32_t table, uint32_t size) {
    for (uint32_t i = 0u; i < size; i++) {
        set_ram8(g, table + i, 0u);
    }
}

ROUTINE(clear_tile_tables) {
    clear_table(g, WRAM_SLOT_TILE_ADDRESS, 0x400u);
}

ROUTINE(clear_sprite_set_tiles) {
    clear_table(g, WRAM_SPRITE_SET_TILE, 0x100u);
}

ROUTINE(clear_sprite_set_attrs) {
    clear_table(g, WRAM_SPRITE_SET_ATTR, 0x100u);
}

ROUTINE(clear_slot_tile_addresses) {
    clear_table(g, WRAM_SLOT_TILE_ADDRESS, 0x200u);
}

ROUTINE(upload_sprite_tiles_long) {
    upload_sprite_tiles(g);
}

static bool is_queue_full(const Game *g) {
    return ram8(g, WRAM_VRAM_QUEUE_LOAD) >= QUEUE_FULL;
}

static void queue_sheet_piece(Game *g, uint32_t entry, uint8_t tiles, uint8_t place) {
    uint16_t size = (uint16_t)(tiles * 16u);
    set_ram8(g, entry, QUEUE_ACROSS);
    add_ram8(g, WRAM_VRAM_QUEUE_LOAD, tiles >> 1);
    set_ram16(g, entry + 3u, size);
    set_ram16(g, entry + 5u, (uint16_t)(ram16(g, SHEET_ADDRESS) + ram16(g, SHEET_OFFSET)));
    add_ram16(g, SHEET_OFFSET, size);
    set_ram8(g, entry + 7u, UNPACK_RAM_BANK);
    set_ram8(g, entry + 1u, ram8(g, SHEET_VRAM));
    set_ram8(g, entry + 2u, (uint8_t)((place & 0x7Fu) + ram8(g, SHEET_VRAM_HIGH)));
}

static void upload_sheet_pieces(Game *g, uint32_t piece) {
    uint16_t at = ram8(g, WRAM_VRAM_QUEUE_SIZE);
    uint8_t place;
    set_ram16(g, SHEET_OFFSET, 0u);
    if (mem8(g, piece) == 0u) {
        return;
    }
    do {
        while (is_queue_full(g)) {
            yield_to_other_tasks(g);
            at = ram8(g, WRAM_VRAM_QUEUE_SIZE);
        }
        if (mem8(g, piece) == PAUSE_MARK) {
            do {
                yield_to_other_tasks(g);
            } while (is_queue_full(g));
            at = ram8(g, WRAM_VRAM_QUEUE_SIZE);
            piece++;
        }
        place = mem8(g, piece + 1u);
        queue_sheet_piece(g, WRAM_VRAM_QUEUE + at, mem8(g, piece), place);
        piece += 2u;
        at = (uint16_t)(at + QUEUE_ENTRY);
        set_ram8(g, WRAM_VRAM_QUEUE_SIZE, (uint8_t)at);
    } while ((place & LAST_PIECE) == 0u);
}

ROUTINE(upload_sprite_tiles) {
    uint16_t page = g->dp;
    uint8_t number = ram8(g, PACKED_NUMBER);
    uint32_t bank = (uint32_t)g->db << 16;
    uint16_t place;
    g->dp = 0u;
    set_ram16(g, SHEET_ADDRESS, ram16(g, WRAM_SLOT_TILE_ADDRESS + number * 2u));
    if (ram16(g, SHEET_VRAM) != NO_SHEET) {
        upload_sheet_pieces(g, bank | (uint16_t)(SPRITE_TILE_UPLOAD_LISTS + mem16(g, bank | (uint16_t)(SPRITE_TILE_UPLOAD_LISTS + number * 2u))));
    }
    place = ram16(g, SHEET_VRAM) >> 4;
    set_ram8(g, WRAM_SPRITE_SET_TILE + ram8(g, PACKED_NUMBER), (uint8_t)place);
    set_ram8(g, SHEET_ATTR, high_byte(place));
    g->dp = page;
}

ROUTINE(start_unpack_fill_long) {
    start_unpack_fill(g);
}

ROUTINE(start_unpack_fill) {
    start_task(g, TASK_SLOT_6, UNPACK_FILL_TASK);
    set_ram8(g, UNPACK_BUSY, 1u);
}

ROUTINE(task_unpack_fill) {
    g->dp = 0u;
    set_ram16(g, 0u, ram8(g, 0x0098u));
    uint16_t value_5 = (ram8(g, 0x0098u) << 2) + ram16(g, 0u);
    set_ram16(g, 0x18000u + (uint16_t)(ram8(g, 0x0098u) << 1), ram16(g, 0x00F9u));
    uint16_t value_4 = (rom16(g, TASK_UNPACK_FILL_DATA + value_5) + 7u) + (((uint32_t)(uint16_t)(ram8(g, 0x0098u) << 2) + ram16(g, 0u) > 0xFFFFu) ? 1u : 0u);
    uint16_t value_3 = value_4 >> 3;
    set_ram16(g, 0x00FBu, value_3);
    set_ram16(g, WRAM_DRAW_COUNTS + 14u, 0u);
    set_ram8(g, 0x00F8u, rom8(g, TASK_UNPACK_FILL_DATA_2 + value_5));
    uint16_t index = ram16(g, 0x00F9u);
    uint16_t index_2 = rom16(g, TASK_UNPACK_GRAPHICS_DATA - 1u + value_5);
    uint16_t index_3 = 0u;
    uint16_t index_4 = 0u;
    uint16_t index_5 = 0u;
    uint16_t index_7 = 0u;
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    uint8_t value_6 = 0u;
    for (;;) {
        set_ram8(g, 0u, mem8(g, ram24(g, WRAM_DRAW_COUNTS + 14u) + index_2));
        if ((uint16_t)(index_2 + 1u) != 0u) {
            index_3 = index_2 + 1u;
        } else {
            add_ram8(g, 0x00F8u, 1);
            index_3 = 0x8000u;
        }
        set_ram8(g, 1u, mem8(g, ram24(g, WRAM_DRAW_COUNTS + 14u) + index_3));
        if ((uint16_t)(index_3 + 1u) != 0u) {
            index_4 = index_3 + 1u;
        } else {
            add_ram8(g, 0x00F8u, 1);
            index_4 = 0x8000u;
        }
        set_ram8(g, 2u, 8u);
        index_5 = index;
        uint16_t index_6 = index_4;
        for (;;) {
            value_6 = ram8(g, 0u);
            set_ram8(g, 0u, value_6 << 1);
            if ((value_6 & 0x80u) != 0u) {
                value_2 = mem8(g, ram24(g, WRAM_DRAW_COUNTS + 14u) + index_6);
                if ((uint16_t)(index_6 + 1u) != 0u) {
                    value = value_2;
                    index_7 = index_6 + 1u;
                } else {
                    add_ram8(g, 0x00F8u, 1);
                    value = value_2;
                    index_7 = 0x8000u;
                }
            } else {
                value = ram8(g, 1u);
                index_7 = index_6;
            }
            set_ram8(g, 0x10000u + index_5, value);
            add_ram8(g, 2u, -1);
            index_5 = index_5 + 1u;
            if (ram8(g, 2u) == 0u) {
                break;
            }
            index_6 = index_7;
        }
        if ((ram8(g, 0x00FBu) & 0x1Fu) == 0u) {
            set_a8(g, ram8(g, 0x00FBu) & 0x1Fu);
            task_yield_if_late(g);
        }
        add_ram16(g, 0x00FBu, -1);
        if (ram16(g, 0x00FBu) == 0u) {
            break;
        }
        index = index_5;
        index_2 = index_7;
    }
    while (index_5 >= 0x8000u) {
        wait_a_little(g);
    }
    set_ram16(g, 0x00F9u, index_5);
    set_ram8(g, WRAM_DRAW_COUNTS + 13u, 0u);
    task_end(g);
}

ROUTINE(load_graphics_set_long) {
    load_graphics_set(g);
}

static uint16_t unpack_set_sheet(Game *g, uint8_t number) {
    set_obj8(g, PACKED_NUMBER, number);
    start_unpack_graphics(g);
    do {
        task_yield(g);
    } while (obj16(g, UNPACK_BUSY) != 0u);
    return ram16(g, WRAM_SLOT_TILE_ADDRESS + obj8(g, PACKED_NUMBER) * 2u);
}

static void queue_set_piece(Game *g, uint8_t at, uint16_t size, uint16_t vram, uint16_t from) {
    uint32_t entry = WRAM_VRAM_QUEUE + at;
    set_ram16(g, entry + 3u, size);
    set_ram16(g, entry + 1u, vram & 0x7FFFu);
    set_ram16(g, entry + 5u, from);
    set_ram8(g, entry + 7u, UNPACK_RAM_BANK);
    set_ram8(g, entry, QUEUE_ACROSS);
}

static uint8_t queue_sheet_pieces(Game *g, uint32_t list, uint8_t place, uint8_t *at, bool is_task) {
    uint16_t done = 0u;
    uint16_t vram;
    do {
        uint16_t size = mem16(g, list + place);
        vram = mem16(g, list + (uint8_t)(place + 2u));
        place = (uint8_t)(place + 4u);
        set_obj16(g, PIECE_SIZE, size);
        set_obj16(g, PIECE_VRAM, vram);
        queue_set_piece(g, *at, size, vram, (uint16_t)(obj16(g, SHEET_FROM) + done));
        set_obj16(g, SHEET_DONE, (uint16_t)(done + size));
        done = is_task ? (uint16_t)(done + size) : 0u;
        *at = (uint8_t)(*at + QUEUE_ENTRY);
    } while ((vram & LAST_PIECE_WORD) == 0u);
    return place;
}

static uint32_t sheet_list(Game *g, bool is_task) {
    return 0x060000u | obj16(g, is_task ? GRAPHICS_SET_LIST : SET_POINTER);
}

static uint8_t load_sheets(Game *g, bool is_task) {
    uint8_t at = obj8(g, WRAM_VRAM_QUEUE_SIZE);
    uint8_t place = 0u;
    uint8_t number;
    while ((number = mem8(g, sheet_list(g, is_task) + place++)) != LIST_END) {
        uint16_t from = unpack_set_sheet(g, number);
        set_obj16(g, SHEET_FROM, from);
        if (!is_task) {
            set_obj16(g, UNPACK_TO, from);
        }
        place = queue_sheet_pieces(g, sheet_list(g, is_task), place, &at, is_task);
    }
    set_obj8(g, WRAM_VRAM_QUEUE_SIZE, at);
    return place;
}

ROUTINE(load_graphics_set) {
    set_obj16(g, UNPACK_TO, 0u);
    set_obj16(g, SET_POINTER, rom16(g, LOAD_GRAPHICS_SET_DATA + (uint8_t)g->y));
    g->y = load_sheets(g, false);
    g->x = obj8(g, WRAM_VRAM_QUEUE_SIZE);
    g->a = LIST_END;
}

ROUTINE(start_load_graphics_set_long) {
    start_load_graphics_set(g);
}

ROUTINE(start_load_graphics_set) {
    uint16_t slot = g->x;
    uint16_t second = g->y;
    uint16_t own_page = g->dp;
    g->dp = 0u;
    g->a = 0xB51Cu;
    g->x = 0x0010u;
    task_start(g);
    g->dp = own_page;
    g->x = (uint8_t)slot;
    g->y = (uint8_t)second;
}

ROUTINE(task_load_graphics_set) {
    set_obj16(g, 0xF9u, 0u);
    set_obj16(g, 0xF3u, rom16(g, LOAD_GRAPHICS_SET_DATA + obj8(g, 0xF2u)));
    uint8_t index = obj8(g, 0xA4u);
    uint8_t index_2 = 0u;
    while (mem8(g, 0x060000u + (uint32_t)obj16(g, 0xF3u) + index_2) != 0xFFu) {
        set_obj8(g, 0x98u, mem8(g, 0x060000u + (uint32_t)obj16(g, 0xF3u) + index_2));
        start_unpack_graphics(g);
        do {
            task_yield(g);
        } while (obj16(g, 0xF5u) != 0u);
        set_obj16(g, OBJ_X + 1u, ram16(g, 0x18000u + (uint16_t)(obj8(g, 0x98u) << 1)));
        set_obj16(g, OBJ_SUB_STATE, 0u);
        uint8_t index_3 = index;
        uint8_t index_4 = index_2 + 1u;
        do {
            set_ram16(g, WRAM_VRAM_QUEUE + 3u + index_3, mem16(g, 0x060000u + (uint32_t)obj16(g, 0xF3u) + index_4));
            set_obj16(g, OBJ_Y, ram16(g, WRAM_VRAM_QUEUE + 3u + index_3));
            set_obj16(g, OBJ_X_SUB, mem16(g, 0x060000u + (uint32_t)obj16(g, 0xF3u) + (uint8_t)(index_4 + 2u)));
            set_ram16(g, WRAM_VRAM_QUEUE + 1u + index_3, obj16(g, OBJ_X_SUB) & 0x7FFFu);
            set_ram16(g, WRAM_VRAM_QUEUE + 5u + index_3, obj16(g, OBJ_X + 1u) + obj16(g, OBJ_SUB_STATE));
            set_obj16(g, OBJ_SUB_STATE, obj16(g, OBJ_SUB_STATE) + obj16(g, OBJ_Y));
            set_ram8(g, WRAM_VRAM_QUEUE + 7u + index_3, 0x7Fu);
            set_ram8(g, WRAM_VRAM_QUEUE + index_3, 0x80u);
            index_3 = index_3 + 8u;
            index_4 = index_4 + 4u;
        } while ((obj16(g, OBJ_X_SUB) & 0x8000u) == 0u);
        index = index_3;
        index_2 = index_4;
    }
    set_obj8(g, 0xA4u, index);
    task_end(g);
}

ROUTINE(start_load_section_tiles_long) {
    start_load_section_tiles(g);
}

ROUTINE(start_load_section_tiles) {
    uint16_t second = g->y;
    uint16_t own_page = g->dp;
    set_ram8(g, WRAM_SCENE_VARS + 10u, ram8(g, WRAM_SCENE_VARS + 10u) | 4u);
    g->dp = 0u;
    set_ram8(g, 0x0050u, 0x20u);
    g->a = 0xB5CCu;
    g->x = 0x0020u;
    task_start(g);
    g->dp = own_page;
    g->y = (uint8_t)second;
}

ROUTINE(task_load_section_tiles) {
    g->dp = 0u;
    set_ram16(g, 0u, ram8(g, WRAM_SECTION_DATA + 1u) << 1);
    uint16_t index = rom16(g, TASK_LOAD_SECTION_TILES_DATA + (uint16_t)(rom16(g, TASK_LOAD_SECTION_TILES_DATA + (uint16_t)(ram8(g, WRAM_STAGE) << 1)) + ram16(g, 0u)));
    while (rom16(g, TASK_LOAD_SECTION_TILES_DATA + index) != 0u) {
        set_ram16(g, 0x0058u, rom16(g, TASK_LOAD_SECTION_TILES_DATA + index));
        set_ram16(g, 0x005Au, 0u);
        for (;;) {
            if (ram8(g, WRAM_VRAM_QUEUE_LOAD) >= 0x0040u) {
                task_yield(g);
                continue;
            }
            set_ram16(g, WRAM_VRAM_QUEUE + ram16(g, WRAM_VRAM_QUEUE_SIZE), 0x0080u);
            set_ram16(g, 0u, ram16(g, 0x0058u) - 0x0400u);
            if (ram16(g, 0x0058u) >= 0x0400u) {
                set_ram16(g, WRAM_VRAM_QUEUE + 3u + ram16(g, WRAM_VRAM_QUEUE_SIZE), 0x0400u);
            } else {
                set_ram16(g, WRAM_VRAM_QUEUE + 3u + ram16(g, WRAM_VRAM_QUEUE_SIZE), ram16(g, 0x0058u));
            }
            set_ram16(g, 0x0058u, ram16(g, 0u));
            set_ram16(g, WRAM_VRAM_QUEUE + 1u + ram16(g, WRAM_VRAM_QUEUE_SIZE), (ram16(g, 0x005Au) >> 1) + rom16(g, TASK_LOAD_SECTION_TILES_DATA_2 + index));
            set_ram16(g, WRAM_VRAM_QUEUE + 5u + ram16(g, WRAM_VRAM_QUEUE_SIZE), rom16(g, TASK_LOAD_SECTION_TILES_DATA_3 + index) + ram16(g, 0x005Au));
            set_ram16(g, 0x005Au, ram16(g, 0x005Au) + 0x0400u);
            set_ram8(g, WRAM_VRAM_QUEUE + 7u + ram16(g, WRAM_VRAM_QUEUE_SIZE), rom8(g, TASK_LOAD_SECTION_TILES_VRAM_QUEUE + index));
            add_ram8(g, WRAM_VRAM_QUEUE_SIZE, 8);
            task_yield(g);
            if (ram16(g, 0x0058u) == 0u || (ram16(g, 0x0058u) & 0x8000u) != 0u) {
                break;
            }
        }
        g->y = rom16(g, TASK_LOAD_SECTION_TILES_DATA_4 + index);
        load_palette_set(g);
        index = index + 9u;
    }
    set_ram8(g, WRAM_SCENE_VARS + 10u, ram8(g, WRAM_SCENE_VARS + 10u) & 0xFBu);
    task_end(g);
}

ROUTINE(load_section_palettes_long) {
    uint16_t own_page = g->dp;
    g->dp = 0u;
    load_section_palettes(g);
    g->dp = own_page;
}

static void load_palette_list(Game *g, uint16_t offset) {
    uint16_t stage = rom16(g, LOAD_SECTION_PALETTES_CHANGED_DATA + ram8(g, WRAM_STAGE) * 2u);
    uint16_t section = (uint16_t)(ram8(g, WRAM_SECTION_DATA + 2u) * 2u + offset);
    uint16_t record = rom16(g, LOAD_SECTION_PALETTES_CHANGED_DATA + (uint16_t)(stage + section));
    uint16_t from;
    while ((from = rom16(g, LOAD_SECTION_PALETTES_CHANGED_DATA + record)) != PALETTE_LIST_END) {
        uint32_t to = WRAM_PALETTE + rom8(g, LOAD_SECTION_PALETTES_CHANGED_DATA_2 + record) * 2u;
        for (uint32_t i = 0u; i < LINE_COLOURS; i++) {
            set_ram16(g, to + i * 2u, mem16(g, PALETTE_BANK + from + i * 2u));
        }
        record = (uint16_t)(record + SECTION_PALETTE_RECORD);
    }
    add_ram16(g, WRAM_PALETTE_DIRTY, 1);
    g->y = record;
}

ROUTINE(load_section_palettes) {
    load_palette_list(g, 0u);
}

ROUTINE(load_section_palettes_changed) {
    uint8_t stage = ram8(g, WRAM_STAGE);
    bool is_changed = (stage == 4u && (ram8(g, STAGE_4_CHANGED) & WEAPON_OWNED) != 0u) || (stage == 6u && (ram8(g, STAGE_6_CHANGED) & WEAPON_OWNED) != 0u);
    load_palette_list(g, is_changed ? CHANGED_OFFSET : obj16(g, PALETTE_OFFSET));
}

ROUTINE(start_unpack_graphics_long) {
    start_unpack_graphics(g);
}

ROUTINE(start_unpack_graphics) {
    start_task(g, TASK_SLOT_6, (uint16_t)TASK_UNPACK_GRAPHICS);
    set_ram8(g, UNPACK_BUSY, 1u);
}

ROUTINE(task_unpack_graphics) {
    g->dp = 0u;
    set_ram16(g, 0u, ram8(g, 0x0098u));
    uint16_t value_3 = ((ram8(g, 0x0098u) << 2) + ram16(g, 0x0098u)) + (((ram8(g, 0x0098u) & 0x4000u) != 0u) ? 1u : 0u);
    set_ram16(g, 0x18000u + (uint16_t)(ram8(g, 0x0098u) << 1), ram16(g, 0x00F9u));
    set_ram16(g, WRAM_DRAW_COUNTS + 15u, rom16(g, TASK_UNPACK_GRAPHICS_DATA - 2u + value_3));
    set_ram16(g, WRAM_DRAW_COUNTS + 14u, 0u);
    set_ram16(g, 0x00FBu, rom16(g, TASK_UNPACK_GRAPHICS_DATA + value_3));
    uint8_t own_bank = g->db;
    uint16_t value = rom16(g, TASK_UNPACK_GRAPHICS_DATA + value_3);
    uint16_t index = ram16(g, 0x00F9u);
    uint16_t index_2 = rom16(g, TASK_UNPACK_FILL_DATA + value_3);
    uint16_t index_10 = 0u;
    uint16_t index_3 = 0u;
    uint16_t index_4 = 0u;
    uint16_t index_5 = 0u;
    uint16_t index_6 = 0u;
    uint16_t index_7 = 0u;
    uint16_t index_8 = 0u;
    uint16_t index_9 = 0u;
    bool leaving = false;
    uint8_t value_2 = 0u;
    uint8_t value_4 = 0u;
    do {
        g->db = 6u;
        set_a8(g, value);
        task_yield_if_late(g);
        g->db = 0x7Fu;
        set_ram8(g, 0x00FEu, 8u);
        set_ram8(g, 0x00FDu, mem8(g, ram24(g, WRAM_DRAW_COUNTS + 14u) + index_2));
        if ((uint16_t)(index_2 + 1u) != 0u) {
            value_2 = high_byte(g->a);
            index_3 = index;
            index_4 = index_2 + 1u;
        } else {
            add_ram8(g, 0x00F8u, 1);
            value_2 = high_byte(g->a);
            index_3 = index;
            index_4 = 0x8000u;
        }
        leaving = false;
        for (;;) {
            value_4 = ram8(g, 0x00FDu);
            set_ram8(g, 0x00FDu, value_4 << 1);
            if ((value_4 & 0x80u) == 0u) {
                set_near8(g, index_3, mem8(g, ram24(g, WRAM_DRAW_COUNTS + 14u) + index_4));
                if ((uint16_t)(index_4 + 1u) != 0u) {
                    index_9 = index_4 + 1u;
                } else {
                    add_ram8(g, 0x00F8u, 1);
                    index_9 = 0x8000u;
                }
                add_ram16(g, 0x00FBu, -1);
                if (ram16(g, 0x00FBu) == 0u) {
                    index_10 = index_3 + 1u;
                    break;
                }
                add_ram8(g, 0x00FEu, -1);
                if (ram8(g, 0x00FEu) != 0u) {
                    index_3 = index_3 + 1u;
                    index_4 = index_9;
                    continue;
                }
                value = (value_2 << 8) | near8(g, index_3);
                index = index_3 + 1u;
                index_2 = index_9;
                leaving = true;
                break;
            }
            set_ram8(g, 0u, mem8(g, ram24(g, WRAM_DRAW_COUNTS + 14u) + index_4) >> 2);
            set_ram8(g, 4u, ram8(g, 0u));
            set_ram8(g, 3u, mem8(g, ram24(g, WRAM_DRAW_COUNTS + 14u) + index_4) & 3u);
            if ((uint16_t)(index_4 + 1u) != 0u) {
                index_5 = index_4 + 1u;
            } else {
                add_ram8(g, 0x00F8u, 1);
                index_5 = 0x8000u;
            }
            set_ram8(g, 2u, mem8(g, ram24(g, WRAM_DRAW_COUNTS + 14u) + index_5));
            if ((uint16_t)(index_5 + 1u) != 0u) {
                index_6 = index_5 + 1u;
            } else {
                add_ram8(g, 0x00F8u, 1);
                index_6 = 0x8000u;
            }
            index_7 = index_3;
            index_8 = index_3 - ram16(g, 2u);
            do {
                set_near8(g, index_7, near8(g, index_8));
                add_ram8(g, 0u, -1);
                index_7 = index_7 + 1u;
                index_8 = index_8 + 1u;
            } while (ram8(g, 0u) != 0u);
            set_ram8(g, 5u, 0u);
            set_ram16(g, 0x00FBu, ram16(g, 0x00FBu) - ram16(g, 4u));
            if (ram16(g, 0x00FBu) == 0u) {
                index_10 = index_7;
                break;
            }
            g->db = 6u;
            set_a8(g, ram16(g, 0x00FBu));
            task_yield_if_late(g);
            g->db = 0x7Fu;
            add_ram8(g, 0x00FEu, -1);
            if (ram8(g, 0x00FEu) != 0u) {
                value_2 = high_byte(g->a);
                index_3 = index_7;
                index_4 = index_6;
                continue;
            }
            value = g->a;
            index = index_7;
            index_2 = index_6;
            leaving = true;
            break;
        }
    } while (leaving);
    g->db = own_bank;
    while (index_10 >= 0x8001u) {
        wait_a_little(g);
    }
    set_ram16(g, 0x00F9u, index_10);
    set_ram8(g, WRAM_DRAW_COUNTS + 13u, 0u);
    task_end(g);
}
