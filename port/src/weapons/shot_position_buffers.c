#include "weapons/common.h"

#define OBJ_RECORD 0x39u
#define RECORD_BANK 0x10000u
#define RECORD_SIZE 0x80u

static uint32_t record_at(const Game *g, uint32_t place) {
    return RECORD_BANK + obj16(g, OBJ_RECORD) + place;
}

ROUTINE(claim_shot_buffer) {
    set_ram8(g, 0u, 1u);
    uint8_t value = ram8(g, WRAM_SHOT_BUFFERS_USED);
    uint8_t index = 0u;
    while ((value & 1u) != 0u) {
        set_ram8(g, 0u, ram8(g, 0u) << 1);
        value = value >> 1;
        index = index + 1u;
    }
    uint8_t shot_buffers_used = ram8(g, WRAM_SHOT_BUFFERS_USED);
    set_ram8(g, WRAM_SHOT_BUFFERS_USED, shot_buffers_used | ram8(g, 0u));
    g->a = (high_byte(g->a) << 8) | ram8(g, 0u);
    g->y = index;
    g->z = (shot_buffers_used & ram8(g, 0u)) == 0u;
}

ROUTINE(record_shot_position) {
    g->db = 0x7Fu;
    uint8_t value_2 = obj8(g, 0x3Du);
    set_mem16(g, 0x7F0000u + (uint32_t)obj16(g, 0x39u) + value_2, obj16(g, OBJ_X));
    uint8_t value = value_2 + 2u;
    set_mem16(g, 0x7F0000u + (uint32_t)obj16(g, 0x39u) + value, obj16(g, OBJ_Y));
    g->db = 6u;
    set_obj8(g, 0x3Du, (value_2 + 4u) & 0x7Fu);
    g->y = value;
}

ROUTINE(end_shot_positions) {
    g->db = 0x7Fu;
    uint8_t value_2 = obj8(g, 0x3Du);
    set_mem16(g, 0x7F0000u + (uint32_t)obj16(g, 0x39u) + value_2, 0xFFFFu);
    uint8_t value = value_2 + 2u;
    set_mem16(g, 0x7F0000u + (uint32_t)obj16(g, 0x39u) + value, 0xFFFFu);
    g->db = 6u;
    set_obj8(g, 0x3Du, (value_2 + 4u) & 0x7Fu);
    g->y = value;
}

ROUTINE(splash_ray_spawn_trail) {
    uint16_t index = 1u;
    uint16_t index_2 = 0u;
    for (;;) {
        find_effect_slot(g);
        if (!g->z) {
            index_2 = index;
            break;
        }
        set_near8(g, g->x + OBJ_TYPE, 0x0Fu);
        set_near8(g, g->x, 0x88u);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_PARAM, index);
        set_near16(g, g->x + OBJ_SPAWN_FLAG, g->dp);
        set_near16(g, g->x + OBJ_X_SPEED, obj16(g, 0x39u));
        index = index - 1u;
        if ((index & 0x8000u) != 0u) {
            index_2 = index;
            break;
        }
    }
    g->y = (uint8_t)index_2;
}

ROUTINE(clear_shot_positions) {
    for (uint32_t place = 0u; place < RECORD_SIZE; place += 2u) {
        set_ram16(g, record_at(g, place), 0x7F00u);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}
