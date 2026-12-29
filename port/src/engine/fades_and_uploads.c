#include "engine/hardware.h"

#define FULL_BRIGHTNESS 0x0Fu
#define SCREEN_OFF 0x80u
#define NO_FIXED_COLOUR 0xE0u
#define TEXT_NUMBER 0x7Fu
#define TEXT_ERASE 0x80u
#define ACROSS 0x80u
#define FRONT_TILEMAP 0x01u
#define BACK_TILEMAP 0x02u
#define TEXT_TILEMAP 0x04u
#define OFF_SCREEN_Y 0xE0u
#define OAM_BUFFER 0x6000u
#define OAM_BYTES 0x200u
#define OAM_HIGH_BYTES 0x20u
#define UPLOAD_SIZE 0x00u
#define UPLOAD_REST 0x02u
#define UPLOAD_VRAM 0x14u
#define UPLOAD_SOURCE 0x18u
#define UPLOAD_BANK 0x1Au
#define UPLOAD_REST_VRAM 0x1Cu
#define UPLOAD_LIST 0x10u
#define TILE_PATTERNS 0x10u
#define HDMA_CHANNELS 7u
#define HDMA_RECORD 7u

static void clear_scroll(Game *g) {
    for (uint32_t i = 0u; i < 12u; i += 2u) {
        set_obj16(g, WRAM_BG1_X + i, 0u);
    }
}

ROUTINE(set_display_defaults) {
    clear_scroll(g);
    set_ram8(g, WRAM_BG_MODE, 0x09u);
    reg_write8(g, BG1SC, 0x51u);
    reg_write8(g, BG2SC, 0x59u);
    reg_write8(g, BG3SC, 0x0Au);
    set_ram8(g, WRAM_BG3_MAP, 0x0Au);
    reg_write8(g, BG12NBA, 0x11u);
    reg_write8(g, BG34NBA, 0u);
    set_ram8(g, WRAM_BG34_TILES, 0u);
}

ROUTINE(reset_display) {
    reg_write8(g, BGMODE, 0x09u);
    reg_write8(g, MOSAIC, 0u);
    clear_scroll(g);
    reg_write8(g, W12SEL, 0u);
    set_ram8(g, WRAM_WINDOW_BG12, 0u);
    reg_write8(g, W34SEL, 0u);
    set_ram8(g, WRAM_WINDOW_BG34, 0u);
    set_obj8(g, WRAM_SUB_LAYERS, 0u);
    reg_write8(g, TMW, 0u);
    set_ram8(g, WRAM_WINDOW_MAIN, 0u);
    reg_write8(g, TSW, 0u);
    set_ram8(g, WRAM_WINDOW_SUB, 0u);
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0u);
    reg_write8(g, COLDATA, NO_FIXED_COLOUR);
    set_ram8(g, WRAM_FIXED_RED, NO_FIXED_COLOUR);
    set_ram8(g, WRAM_FIXED_GREEN, NO_FIXED_COLOUR);
    set_ram8(g, WRAM_FIXED_BLUE, NO_FIXED_COLOUR);
    reg_write8(g, TM, 0x17u);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x17u);
    reg_write8(g, TS, 0u);
    set_ram8(g, WRAM_SUB_LAYERS, 0u);
    set_ram8(g, WRAM_BG3_MAP, 0x0Au);
}

ROUTINE(fade_in_step) {
    uint8_t step = (uint8_t)g->y;
    uint8_t frames = (uint8_t)g->x;
    while (obj8(g, WRAM_BRIGHTNESS) != FULL_BRIGHTNESS) {
        uint8_t level = obj8(g, WRAM_BRIGHTNESS);
        uint8_t extra = level > FULL_BRIGHTNESS ? 1u : 0u;
        level = (uint8_t)((level + step + extra) & 0x7Fu);
        set_obj8(g, WRAM_BRIGHTNESS, level < FULL_BRIGHTNESS ? level : FULL_BRIGHTNESS);
        set_a8(g, frames);
        task_wait(g);
    }
}

ROUTINE(fade_in) {
    g->x = 2u;
    g->y = 1u;
    fade_in_step(g);
}

ROUTINE(fade_out_step) {
    uint8_t step = (uint8_t)g->y;
    uint8_t frames = (uint8_t)g->x;
    while ((obj8(g, WRAM_BRIGHTNESS) & FULL_BRIGHTNESS) != 0u) {
        uint8_t level = (uint8_t)(obj8(g, WRAM_BRIGHTNESS) - step);
        set_obj8(g, WRAM_BRIGHTNESS, level < 0x80u ? level : 0u);
        set_a8(g, frames);
        task_wait(g);
    }
    set_obj8(g, WRAM_BRIGHTNESS, SCREEN_OFF);
    task_yield(g);
}

ROUTINE(fade_out) {
    g->x = 2u;
    g->y = 1u;
    fade_out_step(g);
}

ROUTINE(start_fade_in) {
    g->a = 0x8675u;
    g->x = 0x0040u;
    g->y = (uint8_t)g->y;
    task_start(g);
}

ROUTINE(task_fade_in) {
    fade_in(g);
    task_end(g);
}

ROUTINE(start_fade_out) {
    g->a = 0x8687u;
    g->x = 0x0040u;
    g->y = (uint8_t)g->y;
    task_start(g);
}

ROUTINE(task_fade_out) {
    fade_out(g);
    task_end(g);
}

ROUTINE(draw_text_long) {
    draw_text(g);
}

static uint8_t queue_text_byte(Game *g, uint8_t at, uint8_t value) {
    set_ram8(g, WRAM_TILEMAP_QUEUE + at, value);
    return (uint8_t)(at + 1u);
}

ROUTINE(draw_text) {
    bool erase = (g->a & TEXT_ERASE) != 0u;
    uint32_t text = 0x060000u | rom16(g, DRAW_TEXT_DATA + (g->a & TEXT_NUMBER) * 2u);
    uint8_t to = obj8(g, WRAM_TILEMAP_QUEUE_SIZE);
    uint8_t from = 0u;
    uint8_t length;
    while ((length = mem8(g, text + from)) != 0u) {
        uint8_t attr = mem8(g, text + (uint8_t)(from + 1u));
        set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + to, (uint8_t)(length * 2u));
        to = queue_text_byte(g, to, ACROSS);
        to = queue_text_byte(g, to, mem8(g, text + (uint8_t)(from + 2u)));
        to = queue_text_byte(g, to, mem8(g, text + (uint8_t)(from + 3u)));
        to++;
        from = (uint8_t)(from + 4u);
        for (; length != 0u; length--) {
            to = queue_text_byte(g, to, erase ? 0u : mem8(g, text + from));
            to = queue_text_byte(g, to, erase ? 0u : attr);
            from++;
        }
    }
    set_obj8(g, WRAM_TILEMAP_QUEUE_SIZE, to);
    g->y = from;
}

static void mark_tilemaps(Game *g, uint8_t which) {
    set_obj8(g, WRAM_TILEMAP_DIRTY, obj8(g, WRAM_TILEMAP_DIRTY) | which);
}

ROUTINE(clear_screen) {
    clear_sprites(g);
    mark_tilemaps(g, FRONT_TILEMAP | BACK_TILEMAP | TEXT_TILEMAP);
    task_yield(g);
}

ROUTINE(clear_sprites_long) {
    clear_sprites(g);
}

ROUTINE(clear_sprites) {
    for (uint32_t at = 0u; at < OAM_BYTES; at += 4u) {
        reg_write8(g, OAM_BUFFER + 1u + at, OFF_SCREEN_Y);
    }
    for (uint32_t at = 0u; at < OAM_HIGH_BYTES; at++) {
        reg_write8(g, OAM_BUFFER + OAM_BYTES + at, 0u);
    }
    set_obj8(g, WRAM_BAR_X, 0u);
    set_obj8(g, WRAM_BAR_SPRITE_COUNT, 0u);
}

ROUTINE(upload_tilemap_front) {
    mark_tilemaps(g, FRONT_TILEMAP);
}

ROUTINE(upload_tilemap_back) {
    mark_tilemaps(g, BACK_TILEMAP);
}

ROUTINE(upload_tilemap_text) {
    mark_tilemaps(g, TEXT_TILEMAP);
}

ROUTINE(queue_uploads_long) {
    uint16_t own_page = g->dp;
    g->dp = 0u;
    queue_uploads(g);
    g->dp = own_page;
}

ROUTINE(queue_uploads) {
    set_obj16(g, OBJ_GROUP, rom16(g, QUEUE_UPLOADS_DATA + g->y));
    uint8_t index = obj8(g, 0xA4u);
    uint8_t index_2 = 0u;
    bool flag = false;
    bool flag_2 = false;
    uint8_t index_3 = 0u;
    uint8_t index_4 = 0u;
    uint8_t index_5 = 0u;
    uint8_t value = 0u;
    uint16_t value_2 = 0u;
    for (;;) {
        if ((mem8(g, 0x060000u + (uint32_t)obj16(g, OBJ_GROUP) + index_2) & 1u) != 0u) {
            value_2 = mem16(g, 0x060000u + (uint32_t)obj16(g, OBJ_GROUP) + index_2);
            flag_2 = false;
            index_4 = index;
            index_5 = index_2;
            break;
        }
        g->a = mem16(g, 0x060000u + (uint32_t)obj16(g, OBJ_GROUP) + index_2);
        g->y = index_2;
        g->c = false;
        queue_uploads_split(g);
        set_ram16(g, WRAM_VRAM_QUEUE + 3u + index, obj16(g, OBJ_ACTIVE));
        set_ram16(g, WRAM_VRAM_QUEUE + 1u + index, obj16(g, OBJ_ANIM_STEP));
        uint16_t tile_base = obj16(g, OBJ_TILE_BASE);
        set_ram16(g, WRAM_VRAM_QUEUE + 5u + index, tile_base);
        set_ram8(g, WRAM_VRAM_QUEUE + 7u + index, obj8(g, OBJ_X_SPEED));
        set_ram8(g, WRAM_VRAM_QUEUE + index, 0x80u);
        if (!g->c) {
            value = high_byte(tile_base);
            flag = g->c;
            index_3 = index;
        } else {
            set_ram16(g, WRAM_VRAM_QUEUE + 3u + (uint8_t)(index + 8u), obj16(g, OBJ_SUB_STATE));
            set_ram16(g, WRAM_VRAM_QUEUE + 1u + (uint8_t)(index + 8u), obj16(g, OBJ_Y_SPEED));
            set_ram16(g, WRAM_VRAM_QUEUE + 5u + (uint8_t)(index + 8u), 0x8000u);
            set_ram8(g, WRAM_VRAM_QUEUE + 7u + (uint8_t)(index + 8u), obj8(g, OBJ_X_SPEED) + 1u);
            set_ram8(g, WRAM_VRAM_QUEUE + (uint8_t)(index + 8u), 0x80u);
            value = 0x80u;
            flag = false;
            index_3 = index + 8u;
        }
        uint8_t value_3 = (index_3 + 8u) + (flag ? 1u : 0u);
        if (!((uint32_t)index_3 + 8u + (flag ? 1u : 0u) > 0xFFu)) {
            index = value_3;
            index_2 = (uint8_t)g->y;
            continue;
        }
        value_2 = (value << 8) | value_3;
        flag_2 = (uint32_t)index_3 + 8u + (flag ? 1u : 0u) > 0xFFu;
        index_4 = value_3;
        index_5 = (uint8_t)g->y;
        break;
    }
    set_obj8(g, 0xA4u, index_4);
    g->a = value_2;
    g->x = index_4;
    g->y = index_5;
    g->c = flag_2;
}

ROUTINE(queue_uploads_split) {
    uint32_t entry = 0x060000u | obj16(g, UPLOAD_LIST);
    uint16_t size = g->a;
    uint16_t vram = mem16(g, entry + (uint8_t)(g->y + 2u));
    uint16_t source = mem16(g, entry + (uint8_t)(g->y + 4u));
    uint32_t end = (uint32_t)source + size + (g->c ? 1u : 0u);
    uint16_t rest = (uint16_t)end;
    set_obj16(g, UPLOAD_SIZE, size);
    set_obj16(g, UPLOAD_VRAM, vram);
    set_obj16(g, UPLOAD_SOURCE, source);
    set_obj16(g, UPLOAD_BANK, mem16(g, entry + (uint8_t)(g->y + 6u)));
    g->y = (uint8_t)(g->y + 7u);
    g->c = end > 0xFFFFu && rest != 0u;
    if (g->c) {
        uint16_t first = (uint16_t)(size - rest);
        set_obj16(g, UPLOAD_REST, rest);
        set_obj16(g, UPLOAD_SIZE, first);
        set_obj16(g, UPLOAD_REST_VRAM, (uint16_t)(vram + (first >> 1) + (first & 1u)));
    }
}

ROUTINE(clear_tilemap_long) {
    uint16_t page = g->dp;
    g->dp = 0u;
    clear_tilemap(g);
    g->dp = page;
}

static void write_tile_rows(Game *g, uint32_t bits) {
    uint16_t row = (uint16_t)(((bits & 1u) != 0u ? 0x00FFu : 0u) | ((bits & 2u) != 0u ? 0xFF00u : 0u));
    for (uint32_t i = 0u; i < 8u; i++) {
        reg_write16(g, VMDATAL, row);
    }
}

ROUTINE(clear_tilemap) {
    nmi_off(g);
    reg_write8(g, HDMAEN, 0u);
    screen_off(g);
    reg_write8(g, VMAIN, ACROSS);
    reg_write8(g, VMADDL, 0u);
    reg_write8(g, VMADDH, rom8(g, CLEAR_TILEMAP_DATA + (uint8_t)g->x));
    for (uint32_t pattern = 0u; pattern < TILE_PATTERNS; pattern++) {
        write_tile_rows(g, pattern);
        write_tile_rows(g, pattern >> 2);
    }
    g->x = 0xFFu;
    g->y = 0u;
    set_ram8(g, WRAM_BRIGHTNESS, 0u);
    nmi_on(g);
}

ROUTINE(clear_hdma) {
    for (uint32_t i = 0u; i < HDMA_CHANNELS; i++) {
        set_ram8(g, WRAM_HDMA_CHANNELS + i * HDMA_RECORD, 0u);
    }
    reg_write8(g, HDMAEN, 0u);
}

ROUTINE(clear_objects_long) {
    clear_objects(g);
}

ROUTINE(clear_objects) {
    uint8_t own_bank = g->db;
    g->db = 0u;
    uint16_t index = 0x09D8u;
    uint16_t index_2 = 0x0ACFu;
    do {
        set_near16(g, index, 0u);
        index = index + 2u;
        index_2 = index_2 - 1u;
    } while (index_2 != 0u);
    g->db = own_bank;
    g->x = index;
    g->y = index_2;
}
