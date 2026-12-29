#include "stage_objects/common.h"

#define LEFT_EDGE 0x0000u
#define RIGHT_EDGE 0x0002u
#define LINES_1 0x0952u
#define SOURCE_1 0x0953u
#define LINES_2 0x0955u
#define SOURCE_2 0x0956u
#define LINES_3 0x0958u
#define SOURCE_3 0x0959u
#define TABLE_END 0x095Bu

static void set_sources(Game *g, uint16_t first, uint16_t second, uint16_t third) {
    set_ram16(g, SOURCE_1, first);
    set_ram16(g, SOURCE_2, second);
    set_ram16(g, SOURCE_3, third);
}

ROUTINE(build_side_window) {
    uint16_t height = (uint16_t)(0x0160u - ram16(g, WRAM_CAMERA_Y));
    uint8_t low = (uint8_t)height;
    if (low >= 0x80u) {
        set_ram8(g, LINES_2, (uint8_t)(low - 0x80u));
        set_ram8(g, LINES_3, (uint8_t)(0x60u - ram8(g, LINES_2)));
        set_ram8(g, LINES_1, 0x7Fu);
        set_ram8(g, TABLE_END, 0u);
        set_sources(g, 0x090Eu, 0x090Eu, 0x0910u);
    } else {
        uint8_t lines = (uint8_t)(low - 1u);
        set_ram8(g, LINES_1, lines);
        uint16_t sum = (uint16_t)(lines + 0x7Fu);
        if (sum <= 0xFFu && sum < 0xE0u) {
            set_ram8(g, LINES_2, 0x7Fu);
            set_ram8(g, LINES_3, (uint8_t)(0x60u - ram8(g, LINES_1)));
            set_ram8(g, TABLE_END, 0u);
        } else {
            set_ram8(g, LINES_2, (uint8_t)(0xE0u - ram8(g, LINES_1)));
            set_ram8(g, LINES_3, 0u);
        }
        set_sources(g, 0x090Eu, 0x0910u, 0x0910u);
    }
    set_ram16(g, 0x095Eu, 0u);
    set_ram8(g, 0x0960u, ram8(g, LEFT_EDGE));
    set_ram8(g, 0x0961u, ram8(g, RIGHT_EDGE));
    g->x = ram8(g, WRAM_HDMA_NEXT);
    static const uint8_t channel[] = {0x41u, 0x26u, 0x02u, 0x09u, 0x00u, 0x00u};
    for (uint32_t i = 0; i < 6u; i++) {
        set_ram8(g, WRAM_HDMA_CHANNELS + g->x + i, channel[i]);
    }
    set_ram8(g, WRAM_HDMA_NEXT, (uint8_t)(g->x + 6u));
}

static void close_window(Game *g) {
    set_ram8(g, LEFT_EDGE, 0xFFu);
    set_ram8(g, RIGHT_EDGE, 0u);
}

static void set_edges(Game *g) {
    uint16_t past = (uint16_t)(ram16(g, WRAM_CAMERA_X) - 0x0900u);
    if (negative16(past)) {
        uint16_t distance = (uint16_t)(0u - past);
        if (!negative16((uint32_t)distance - 0x0100u)) {
            close_window(g);
            return;
        }
        set_ram8(g, LEFT_EDGE, (uint8_t)distance);
        set_ram8(g, RIGHT_EDGE, 0xFFu);
        return;
    }
    set_ram16(g, LEFT_EDGE, 0u);
    uint16_t left = (uint16_t)(0x0B60u - ram16(g, WRAM_CAMERA_X));
    if (negative16(left) || left == 0u) {
        close_window(g);
        return;
    }
    set_ram8(g, RIGHT_EDGE, negative16((uint32_t)left - 0x0100u) ? (uint8_t)left : 0xFFu);
}

ROUTINE(update_side_window) {
    if (obj8(g, OBJ_STATE) == 0u) {
        add_obj8(g, OBJ_STATE, 1);
        if (ram8(g, WRAM_MESSAGE_STATE) != 0u) {
            remove_and_respawn(g);
            return;
        }
        add_ram8(g, WRAM_MESSAGE_STATE, 1);
        set_obj8(g, OBJ_ACTIVE, 0xFFu);
    }
    set_edges(g);
    build_side_window(g);
}
