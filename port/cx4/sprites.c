#include "common.h"

#define ENTRIES 0x220u
#define ENTRY_BYTES 16u
#define HIGH_BITS_PAGE 0x200u
#define TABLE_END 0x200u
#define HIDDEN_LINE 0xF0u
#define LAST_SPRITE 0x7Fu

enum {
    HEADER_COUNT = 0x620,
    HEADER_CAMERA_X = 0x621,
    HEADER_CAMERA_Y = 0x623,
    HEADER_HIGH_BITS = 0x625,
    HEADER_USED = 0x626,
    HEADER_NEXT = 0x627,
    HEADER_HIGH_BITS_AT = 0x629,
};

enum {
    ENTRY_X = 0,
    ENTRY_Y = 2,
    ENTRY_ATTRIBUTES = 4,
    ENTRY_TILE = 5,
    ENTRY_FLIPS = 6,
    ENTRY_PICTURE = 7,
};

enum {
    FLIP_X = 0x40,
    FLIP_Y = 0x80,
    IS_BIG = 0x20,
    KEPT_ATTRIBUTES = 0xCE,
};

typedef struct {
    uint32_t next;
    uint32_t used;
    uint32_t high_bits;
    uint32_t high_bits_at;
} SpriteTable;

static int32_t place_part(uint8_t offset, bool is_flipped, int32_t size) {
    int32_t from_middle = (int8_t)offset;
    return is_flipped ? -from_middle - size : from_middle;
}

static void add_high_bits(Chip *c, SpriteTable *table, bool is_past_256, bool is_big) {
    table->high_bits = ((table->high_bits >> 2) & 0x3Fu) | (is_past_256 ? 0x40u : 0u) | (is_big ? 0x80u : 0u);
    table->used++;
    if (table->used % 4u == 0u) {
        set_ram8(c, table->high_bits_at, table->high_bits);
        table->high_bits_at++;
    }
}

static bool add_metasprite(Chip *c, SpriteTable *table, uint32_t entry) {
    int32_t left = (int16_t)ram16(c, entry + ENTRY_X) - (int16_t)ram16(c, HEADER_CAMERA_X);
    int32_t top = (int16_t)ram16(c, entry + ENTRY_Y) - (int16_t)ram16(c, HEADER_CAMERA_Y);
    uint32_t base_attributes = ram8(c, entry + ENTRY_ATTRIBUTES) & 0x3Fu;
    uint32_t first_tile = ram8(c, entry + ENTRY_TILE);
    uint32_t flips = ram8(c, entry + ENTRY_FLIPS);
    uint32_t picture = ram24(c, entry + ENTRY_PICTURE);
    uint32_t parts = bus8(c, picture);
    uint32_t part = picture + 1u;
    do {
        uint32_t attributes = bus8(c, part);
        bool is_big = (attributes & IS_BIG) != 0u;
        int32_t size = is_big ? 16 : 8;
        int32_t x = left + place_part(bus8(c, part + 1u), (flips & FLIP_X) != 0u, size);
        int32_t y = top + place_part(bus8(c, part + 2u), (flips & FLIP_Y) != 0u, size);
        set_ram8(c, table->next, (uint32_t)x);
        set_ram8(c, table->next + 1u, (uint32_t)y);
        if (y > -16 && y < 0xE0) {
            set_ram8(c, table->next + 2u, bus8(c, part + 3u) + first_tile);
            set_ram8(c, table->next + 3u, ((attributes & KEPT_ATTRIBUTES) | base_attributes) ^ (flips & (FLIP_X | FLIP_Y)));
            add_high_bits(c, table, ((uint32_t)x & 0x100u) != 0u, is_big);
            table->next += 4u;
            if ((table->next & TABLE_END) != 0u) {
                return false;
            }
        }
        part += 4u;
        parts = word24((int64_t)parts - 1);
    } while (parts != 0u);
    return true;
}

static void finish_high_bits(Chip *c, const SpriteTable *table) {
    uint32_t missing = (4u - table->used) % 4u;
    if (missing != 0u) {
        set_ram8(c, table->high_bits_at, table->high_bits >> (missing * 2u));
    }
}

static void hide_unused_sprites(Chip *c, uint32_t next) {
    for (uint32_t number = next / 4u; number <= LAST_SPRITE; number++) {
        set_ram8(c, next + 1u, HIDDEN_LINE);
        next += 4u;
    }
}

CHIP_JOB(cx4_build_sprites, 0u) {
    uint32_t count = ram8(c, HEADER_COUNT);
    SpriteTable table = {
        .next = ram16(c, HEADER_NEXT),
        .used = ram8(c, HEADER_USED),
        .high_bits = ram8(c, HEADER_HIGH_BITS) | ((uint32_t)ram8(c, HEADER_NEXT + 1u) << 8),
        .high_bits_at = HIGH_BITS_PAGE + ram8(c, HEADER_HIGH_BITS_AT),
    };
    for (uint32_t i = 0u; i < count; i++) {
        if (!add_metasprite(c, &table, ENTRIES + i * ENTRY_BYTES)) {
            return;
        }
    }
    if (count != 0u) {
        finish_high_bits(c, &table);
    }
    hide_unused_sprites(c, table.next);
}
