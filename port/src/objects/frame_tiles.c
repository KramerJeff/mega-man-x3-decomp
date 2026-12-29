#include "helpers.h"

#define FRAME_BANK 0x050000u
#define NEW_FRAME 0x80u
#define LAST_PIECE 0x8000u
#define CX4_BANK 0x050000u
#define CX4_DMA_SOURCE 0x7F40u
#define CX4_DMA_SOURCE_BANK 0x7F42u
#define CX4_DMA_SIZE 0x7F43u
#define CX4_DMA_TARGET 0x7F45u

static uint16_t take_frame(Game *g) {
    uint8_t frame = (uint8_t)(obj8(g, OBJ_FRAME) & ~NEW_FRAME);
    set_obj8(g, OBJ_FRAME, frame);
    uint16_t set = obj16(g, OBJ_TILE_SET);
    return (uint16_t)(mem16(g, FRAME_BANK + set + frame * 2u) + set);
}

ROUTINE(load_frame_tiles_second_page) {
    set_ram8(g, 6u, 0u);
    set_ram8(g, 7u, 0x10u);
    if ((obj8(g, OBJ_FRAME) & 0x80u) == 0u) {
        g->y = (uint8_t)g->y;
        return;
    }
    set_obj8(g, OBJ_FRAME, obj8(g, OBJ_FRAME) & 0x7Fu);
    g->db = 5u;
    set_ram16(g, 0u, ram16(g, 0x18000u + (uint16_t)(obj8(g, OBJ_GROUP) << 1)));
    uint16_t value_4 = mem16(g, 0x050000u + (uint32_t)obj16(g, OBJ_TILE_SET) + (uint16_t)(obj8(g, OBJ_FRAME) << 1)) + obj16(g, OBJ_TILE_SET);
    uint16_t index_3 = 0u;
    if (near8(g, value_4) == 0u) {
        index_3 = ram8(g, WRAM_VRAM_QUEUE_SIZE);
    } else {
        uint16_t index = value_4;
        uint16_t index_2 = ram8(g, WRAM_VRAM_QUEUE_SIZE);
        uint16_t x_sub = 0u;
        for (;;) {
            set_ram8(g, WRAM_VRAM_QUEUE + index_2, 0x80u);
            set_ram8(g, WRAM_VRAM_QUEUE_LOAD, (near8(g, index) >> 1) + ram8(g, WRAM_VRAM_QUEUE_LOAD));
            set_ram8(g, WRAM_VRAM_QUEUE + 7u + index_2, near8(g, index + OBJ_STEP));
            set_ram16(g, WRAM_VRAM_QUEUE + 3u + index_2, near8(g, index) << 4);
            set_ram16(g, WRAM_VRAM_QUEUE + 5u + index_2, near16(g, index + OBJ_STATE) + ram16(g, 0u));
            set_ram16(g, 2u, ((obj16(g, OBJ_FRAME) & 0xFF00u) >> 4) | ram16(g, 6u));
            x_sub = near16(g, index + OBJ_X_SUB);
            if ((x_sub & 0x8000u) != 0u) {
                break;
            }
            set_ram16(g, WRAM_VRAM_QUEUE + 1u + index_2, x_sub + ram16(g, 2u));
            uint16_t value = (index + 6u) + (((uint32_t)index_2 + 8u + (((uint32_t)x_sub + ram16(g, 2u) > 0xFFFFu) ? 1u : 0u) > 0xFFFFu) ? 1u : 0u);
            index = value;
            index_2 = (index_2 + 8u) + (((uint32_t)x_sub + ram16(g, 2u) > 0xFFFFu) ? 1u : 0u);
        }
        uint16_t value_3 = x_sub & 0x7FFFu;
        set_ram16(g, WRAM_VRAM_QUEUE + 1u + index_2, value_3 + ram16(g, 2u));
        uint8_t value_2 = (index_2 + 8u) + (((uint32_t)value_3 + ram16(g, 2u) > 0xFFFFu) ? 1u : 0u);
        set_ram8(g, WRAM_VRAM_QUEUE_SIZE, value_2);
        index_3 = index_2;
    }
    g->db = 6u;
    g->y = index_3;
}

ROUTINE(load_frame_tiles) {
    set_ram8(g, 6u, 0u);
    set_ram8(g, 7u, 0u);
    if ((obj8(g, OBJ_FRAME) & 0x80u) == 0u) {
        set_a8(g, obj8(g, OBJ_FRAME));
        g->x = (uint8_t)g->x;
        g->y = (uint8_t)g->y;
        return;
    }
    set_obj8(g, OBJ_FRAME, obj8(g, OBJ_FRAME) & 0x7Fu);
    g->db = 5u;
    set_ram16(g, 0u, ram16(g, 0x18000u + (uint16_t)(obj8(g, OBJ_GROUP) << 1)));
    uint16_t value_6 = mem16(g, 0x050000u + (uint32_t)obj16(g, OBJ_TILE_SET) + (uint16_t)(obj8(g, OBJ_FRAME) << 1)) + obj16(g, OBJ_TILE_SET);
    uint16_t index_3 = 0u;
    uint16_t index_4 = 0u;
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (near8(g, value_6) == 0u) {
        value = 0u;
        value_2 = near8(g, value_6);
        index_3 = value_6;
        index_4 = ram8(g, WRAM_VRAM_QUEUE_SIZE);
    } else {
        uint16_t index = value_6;
        uint16_t index_2 = ram8(g, WRAM_VRAM_QUEUE_SIZE);
        uint16_t x_sub = 0u;
        for (;;) {
            set_ram8(g, WRAM_VRAM_QUEUE + index_2, 0x80u);
            set_ram8(g, WRAM_VRAM_QUEUE_LOAD, (near8(g, index) >> 1) + ram8(g, WRAM_VRAM_QUEUE_LOAD));
            set_ram8(g, WRAM_VRAM_QUEUE + 7u + index_2, near8(g, index + OBJ_STEP));
            set_ram16(g, WRAM_VRAM_QUEUE + 3u + index_2, near8(g, index) << 4);
            set_ram16(g, WRAM_VRAM_QUEUE + 5u + index_2, near16(g, index + OBJ_STATE) + ram16(g, 0u));
            set_ram16(g, 2u, ((obj16(g, OBJ_FRAME) & 0xFF00u) >> 4) | ram16(g, 6u));
            x_sub = near16(g, index + OBJ_X_SUB);
            if ((x_sub & 0x8000u) != 0u) {
                break;
            }
            set_ram16(g, WRAM_VRAM_QUEUE + 1u + index_2, x_sub + ram16(g, 2u));
            uint16_t value_3 = (index + 6u) + (((uint32_t)index_2 + 8u + (((uint32_t)x_sub + ram16(g, 2u) > 0xFFFFu) ? 1u : 0u) > 0xFFFFu) ? 1u : 0u);
            index = value_3;
            index_2 = (index_2 + 8u) + (((uint32_t)x_sub + ram16(g, 2u) > 0xFFFFu) ? 1u : 0u);
        }
        uint16_t value_5 = x_sub & 0x7FFFu;
        set_ram16(g, WRAM_VRAM_QUEUE + 1u + index_2, value_5 + ram16(g, 2u));
        uint8_t value_4 = (index_2 + 8u) + (((uint32_t)value_5 + ram16(g, 2u) > 0xFFFFu) ? 1u : 0u);
        set_ram8(g, WRAM_VRAM_QUEUE_SIZE, value_4);
        value = high_byte(ram16(g, WRAM_VRAM_QUEUE + 1u + index_2));
        value_2 = value_4;
        index_3 = index;
        index_4 = index_2;
    }
    g->db = 6u;
    g->a = (value << 8) | value_2;
    g->x = index_3;
    g->y = index_4;
}

ROUTINE(load_frame_tiles_cx4) {
    uint16_t piece = take_frame(g);
    if (mem8(g, FRAME_BANK | piece) == 0u) {
        return;
    }
    for (;;) {
        uint32_t record = FRAME_BANK | piece;
        reg_write8(g, CX4_BANK | CX4_DMA_SOURCE_BANK, mem8(g, record + 3u));
        reg_write16(g, CX4_BANK | CX4_DMA_SIZE, (uint16_t)(mem8(g, record) << 4));
        reg_write16(g, CX4_BANK | CX4_DMA_SOURCE, mem16(g, record + 1u));
        uint16_t target = mem16(g, record + 4u);
        reg_write16(g, CX4_BANK | CX4_DMA_TARGET, (uint16_t)(target & ~LAST_PIECE));
        g->a = 0u;
        cx4_start_dma(g);
        if (target & LAST_PIECE) {
            break;
        }
        piece = (uint16_t)(piece + 6u);
    }
}

static void write_low_bank(Game *g, uint16_t address, uint8_t value) {
    if (address < 0x2000u) {
        set_ram8(g, address, value);
    } else {
        reg_write8(g, address, value);
    }
}

ROUTINE(load_frame_tiles_ram) {
    uint16_t tiles = ram16(g, WRAM_SLOT_TILE_ADDRESS + obj8(g, OBJ_GROUP) * 2u);
    set_ram16(g, 0u, tiles);
    uint16_t piece = take_frame(g);
    if (mem8(g, FRAME_BANK | piece) == 0u) {
        return;
    }
    for (;;) {
        uint32_t record = FRAME_BANK | piece;
        uint16_t left = (uint16_t)((mem8(g, record) << 4) - 1u);
        set_ram16(g, 2u, left);
        uint16_t source = (uint16_t)(mem16(g, record + 1u) + ram16(g, 0u));
        set_ram16(g, 4u, source);
        uint16_t target = mem16(g, record + 4u);
        uint16_t to = (uint16_t)(target & ~LAST_PIECE);
        do {
            write_low_bank(g, to, ram8(g, 0x10000u + source));
            source++;
            to++;
        } while (left-- != 0u);
        if (target & LAST_PIECE) {
            break;
        }
        piece = (uint16_t)(piece + 6u);
    }
}
