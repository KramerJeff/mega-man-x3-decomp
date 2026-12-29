#include "helpers.h"

static void keeping_flags(Game *g, void (*action)(Game *)) {
    bool c = g->c;
    bool z = g->z;
    bool n = g->n;
    bool v = g->v;
    action(g);
    g->c = c;
    g->z = z;
    g->n = n;
    g->v = v;
}

static void track_object(Game *g) {
    set_ram16(g, WRAM_BACK_LAYER_X, (uint16_t)(obj16(g, 0x12u) + ram16(g, WRAM_CAMERA_X) - obj16(g, OBJ_X)));
    g->a = (uint16_t)(obj16(g, 0x14u) + ram16(g, WRAM_CAMERA_Y) - obj16(g, OBJ_Y));
    set_ram16(g, WRAM_BACK_LAYER_Y, g->a);
}

ROUTINE(back_layer_track_object) {
    keeping_flags(g, track_object);
}

ROUTINE(armour_halve_damage) {
    g->a = ram16(g, WRAM_ARMOUR) & 5u;
    if (g->a == 5u) {
        set_ram16(g, 0u, (uint16_t)(ram16(g, 0u) >> 1));
    }
}

ROUTINE(copy_look) {
    set_ram8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
    set_a8(g, obj8(g, OBJ_TILE_BASE));
    set_ram8(g, g->x + OBJ_TILE_BASE, (uint8_t)g->a);
}

ROUTINE(copy_position) {
    set_near8(g, g->x + OBJ_X, obj8(g, OBJ_X));
    set_near8(g, g->x + OBJ_Y, obj8(g, OBJ_Y));
}

ROUTINE(check_stage_12) {
    set_a8(g, ram8(g, WRAM_STAGE));
    g->z = (uint8_t)g->a == 0x0Cu;
}

ROUTINE(end_if_player_dead) {
    set_a8(g, ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu);
    if ((uint8_t)g->a == 0u) {
        set_a8(g, 1u);
        set_obj8(g, OBJ_INVULNERABLE, 1u);
    }
}

ROUTINE(end_rematch) {
    set_a8(g, rom8(g, END_REMATCH_DATA));
    sound_play_song_long(g);
    set_ram8(g, WRAM_CHECKPOINT, 1u);
    set_a8(g, 0x80u);
    set_ram8(g, WRAM_STAGE_END, 0x80u);
}

ROUTINE(load_boss_tiles) {
    set_ram8(g, 6u, rom8(g, LOAD_BOSS_TILES_DATA_7 + g->x));
    set_ram8(g, 7u, rom8(g, LOAD_BOSS_TILES_DATA_8 + g->x));
    set_ram8(g, 0u, 0u);
    set_ram8(g, 1u, 0x70u);
    set_ram8(g, 2u, rom8(g, LOAD_BOSS_TILES_DATA + g->x));
    set_ram8(g, 0x10u, rom8(g, LOAD_BOSS_TILES_DATA_2 + g->x));
    set_ram8(g, 0x11u, rom8(g, LOAD_BOSS_TILES_DATA_3 + g->x));
    set_ram8(g, 0x12u, rom8(g, LOAD_BOSS_TILES_DATA_4 + g->x));
    set_ram8(g, 4u, rom8(g, LOAD_BOSS_TILES_DATA_5 + g->x));
    set_ram8(g, 5u, rom8(g, LOAD_BOSS_TILES_DATA_6 + g->x));
    set_ram16(g, 8u, ram16(g, 4u) >> 5);
    uint8_t index = ram8(g, WRAM_VRAM_QUEUE_SIZE);
    do {
        set_ram8(g, WRAM_VRAM_QUEUE + index, 0x80u);
        set_ram8(g, WRAM_VRAM_QUEUE + 5u + index, ram8(g, 0x10u));
        set_ram8(g, WRAM_VRAM_QUEUE + 6u + index, ram8(g, 0x11u));
        set_ram8(g, WRAM_VRAM_QUEUE + 7u + index, ram8(g, 0x12u));
        set_ram8(g, WRAM_VRAM_QUEUE_LOAD, ram8(g, WRAM_VRAM_QUEUE_LOAD) + ram8(g, 8u));
        set_ram16(g, WRAM_VRAM_QUEUE + 1u + index, ram16(g, 0u));
        set_ram16(g, WRAM_VRAM_QUEUE + 3u + index, ram16(g, 4u));
        set_ram16(g, 0x10u, ram16(g, 0x10u) + ram16(g, 6u));
        add_ram8(g, 1u, 1);
        add_ram8(g, 2u, -1);
        index = index + 8u;
    } while (ram8(g, 2u) != 0u);
    set_ram8(g, WRAM_VRAM_QUEUE_SIZE, index);
    g->a = (high_byte(ram16(g, 0x10u)) << 8) | index;
}

ROUTINE(copy_cx4_picture) {
    uint8_t own_bank = g->db;
    copy_bytes(g, 0x7F0000u + rom16(g, COPY_CX4_PICTURE_DATA_2 + (uint16_t)((uint8_t)g->a << 3)), 0x000000u + rom16(g, COPY_CX4_PICTURE_DATA + (uint16_t)((uint8_t)g->a << 3)), (uint16_t)(rom16(g, COPY_CX4_PICTURE_DATA_3 + (uint16_t)((uint8_t)g->a << 3)) + 1u));
    g->db = 0x7Fu;
    g->db = own_bank;
    g->a = 0xFFFFu;
}
