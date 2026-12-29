#include "helpers.h"

#define PAD_HIGH (WRAM_PLAYER_PAD_HELD + 1u)
#define PAD_HIGH_KEPT 0xCFu
#define PAD_LOW_KEPT 0x30u
#define PAD_START 0x10u
#define PAD_A 0x80u
#define TIME_MASK 0x3Fu
#define INPUT_BYTES 0x1C00u
#define SPARE_BYTE 0x00u
#define RECORD_TIME 0x0001u
#define RECORD_PLACE 0x0008u
#define RECORD_FRAME 0x000Au
#define RECORD_STAGE 0x000Bu
#define RECORD_CHECKPOINT 0x000Cu
#define RECORD_END 0x000Du
#define DEMO_TIME (WRAM_DEMO_STATE + RECORD_TIME)
#define DEMO_SEED (WRAM_DEMO_STATE + 0x02u)
#define DEMO_PLACE (WRAM_DEMO_STATE + RECORD_PLACE)
#define DEMO_END (WRAM_DEMO_STATE + RECORD_END)

enum {
    DEMO_START = 0,
    DEMO_PLAY = 2,
    DEMO_OVER = 4
};

static void set_pad_words(Game *g, uint16_t pad) {
    set_ram16(g, WRAM_PLAYER_PAD_HELD, pad);
    set_ram16(g, WRAM_PLAYER_PAD_LAST, pad);
    set_ram16(g, WRAM_PLAYER_PAD_PRESSED, pad);
}

ROUTINE(run_demo_input) {
    uint16_t second = g->y;
    set_ram8(g, WRAM_PLAYER_PAD_LAST, ram8(g, WRAM_PLAYER_PAD_HELD));
    set_ram8(g, WRAM_PLAYER_PAD_LAST + 1u, ram8(g, WRAM_PLAYER_PAD_HELD + 1u));
    uint8_t own_bank = g->db;
    g->db = 0x7Fu;
    switch (ram8(g, 0x18400u)) {
    case 0u: demo_start(g); break;
    case 2u: demo_play(g); break;
    case 4u: demo_release_pad(g); break;
    default: break;
    }
    g->db = own_bank;
    g->y = (uint8_t)second;
}

ROUTINE(record_demo_start) {
    set_ram8(g, 0x18400u, 2u);
    set_ram8(g, WRAM_BOSS_MUSIC_ON, 1u);
    save_demo_progress(g);
    set_ram8(g, 0x1840Au, ram8(g, WRAM_FRAME_COUNTER));
    set_ram8(g, 0x1840Bu, ram8(g, WRAM_STAGE));
    set_ram8(g, 0x1840Cu, ram8(g, WRAM_CHECKPOINT));
    set_obj8(g, OBJ_ACTIVE, ram8(g, WRAM_PLAYER_PAD_HELD + 1u) & 0xCFu);
    set_ram8(g, 0x18440u, (ram8(g, WRAM_PLAYER_PAD_HELD) & 0x30u) | obj8(g, OBJ_ACTIVE));
    set_ram8(g, 0x18441u, (ram8(g, WRAM_PLAYER_PAD_HELD + 1u) & 0x10u) << 2);
    set_ram8(g, 0x18441u, ram8(g, 0x18441u) | (ram8(g, WRAM_PLAYER_PAD_HELD) & 0x80u));
    set_ram16(g, 0x18404u, ram16(g, WRAM_PLAYER_PAD_HELD));
    set_ram16(g, 0x18401u, 0u);
    set_ram16(g, 0x18408u, 0u);
    set_ram16(g, 0x1840Du, 0u);
}

ROUTINE(record_demo) {
    add_ram8(g, 0x18401u, 1);
    if (ram8(g, 0x18401u) != 0x3Fu && ram16(g, WRAM_PLAYER_PAD_HELD) == ram16(g, 0x18404u)) {
        run_demo_state(g);
        return;
    }
    set_obj8(g, OBJ_ACTIVE, ram8(g, WRAM_PLAYER_PAD_HELD + 1u) & 0xCFu);
    set_ram8(g, 0x18442u + ram16(g, 0x18408u), (ram8(g, WRAM_PLAYER_PAD_HELD) & 0x30u) | obj8(g, OBJ_ACTIVE));
    set_obj8(g, OBJ_ACTIVE, (ram8(g, WRAM_PLAYER_PAD_HELD + 1u) & 0x10u) << 2);
    set_ram8(g, 0x18443u + ram16(g, 0x18408u), (ram8(g, WRAM_PLAYER_PAD_HELD) & 0x80u) | obj8(g, OBJ_ACTIVE));
    set_ram8(g, 0x18441u + ram16(g, 0x18408u), (ram8(g, 0x18401u) & 0x3Fu) | ram8(g, 0x18441u + ram16(g, 0x18408u)));
    set_ram16(g, 0x18404u, ram16(g, WRAM_PLAYER_PAD_HELD));
    add_ram16(g, 0x18408u, 2);
    set_ram16(g, 0x1840Du, ram16(g, 0x18408u));
    set_ram8(g, 0x18401u, 0u);
    if (ram16(g, 0x18408u) != 0x1C00u) {
        run_demo_state(g);
        return;
    }
    set_ram8(g, 0x18400u, 4u);
    run_demo_state(g);
}

ROUTINE(run_demo_state) {
    (void)g;
}

ROUTINE(demo_start) {
    set_ram8(g, WRAM_BOSS_MUSIC_ON, 0u);
    set_ram8(g, WRAM_DEMO_STATE, DEMO_PLAY);
    load_demo_progress(g);
    set_ram8(g, WRAM_FRAME_COUNTER, ram8(g, WRAM_DEMO_STATE + RECORD_FRAME));
    set_ram8(g, WRAM_STAGE, ram8(g, WRAM_DEMO_STATE + RECORD_STAGE));
    set_ram8(g, WRAM_CHECKPOINT, ram8(g, WRAM_DEMO_STATE + RECORD_CHECKPOINT));
    set_ram8(g, DEMO_TIME, ram8(g, WRAM_DEMO_INPUTS + 1u) & TIME_MASK);
    set_obj8(g, SPARE_BYTE, ram8(g, WRAM_DEMO_INPUTS) & PAD_LOW_KEPT);
    set_ram16(g, DEMO_SEED, ram16(g, WRAM_RANDOM_SEED));
    set_ram16(g, DEMO_PLACE, 0u);
    set_pad_words(g, (uint16_t)(ram8(g, WRAM_DEMO_INPUTS) << 8));
}

static bool next_input(Game *g) {
    uint8_t left = (uint8_t)(ram8(g, DEMO_TIME) - 1u);
    uint16_t place = (uint16_t)(ram16(g, DEMO_PLACE) + 2u);
    if (left != 0u) {
        set_ram8(g, DEMO_TIME, left);
        return true;
    }
    set_ram16(g, DEMO_PLACE, place);
    set_ram8(g, DEMO_TIME, ram8(g, WRAM_DEMO_INPUTS + 1u + place) & TIME_MASK);
    return place != INPUT_BYTES - 2u && place < ram16(g, DEMO_END);
}

ROUTINE(demo_play) {
    uint8_t first;
    uint8_t second;
    if (!next_input(g)) {
        set_ram8(g, WRAM_DEMO_STATE, DEMO_OVER);
        set_ram16(g, WRAM_RANDOM_SEED, ram16(g, DEMO_SEED));
        demo_release_pad(g);
        return;
    }
    first = ram8(g, WRAM_DEMO_INPUTS + ram16(g, DEMO_PLACE));
    second = ram8(g, WRAM_DEMO_INPUTS + 1u + ram16(g, DEMO_PLACE));
    set_obj8(g, SPARE_BYTE, first & PAD_LOW_KEPT);
    set_ram8(g, PAD_HIGH, (first & PAD_HIGH_KEPT) | ((second >> 2) & PAD_START));
    set_ram8(g, WRAM_PLAYER_PAD_HELD, (first & PAD_LOW_KEPT) | (second & PAD_A));
    set_ram16(g, WRAM_PLAYER_PAD_PRESSED, (uint16_t)(~ram16(g, WRAM_PLAYER_PAD_LAST) & ram16(g, WRAM_PLAYER_PAD_HELD)));
}

ROUTINE(demo_release_pad) {
    set_pad_words(g, 0u);
}

ROUTINE(save_demo_progress) {
    set_ram8(g, 0x18410u, ram8(g, WRAM_SUB_TANKS));
    set_ram8(g, 0x18411u, ram8(g, WRAM_SUB_TANKS + 1u));
    set_ram8(g, 0x18412u, ram8(g, WRAM_SUB_TANKS + 2u));
    set_ram8(g, 0x18413u, ram8(g, WRAM_SUB_TANKS + 3u));
    set_ram8(g, 0x18414u, ram8(g, WRAM_MAX_HEALTH));
    set_ram8(g, 0x18415u, ram8(g, WRAM_ARMOUR));
    set_ram8(g, 0x1842Cu, ram8(g, WRAM_HEART_TANKS));
    uint8_t index = 0x15u;
    do {
        set_ram8(g, 0x18416u + index, ram8(g, WRAM_SUB_TANKS + 4u + index));
        index = index - 1u;
    } while ((index & 0x80u) == 0u);
}

ROUTINE(load_demo_progress) {
    set_ram8(g, WRAM_SUB_TANKS, ram8(g, 0x18410u));
    set_ram8(g, WRAM_SUB_TANKS + 1u, ram8(g, 0x18411u));
    set_ram8(g, WRAM_SUB_TANKS + 2u, ram8(g, 0x18412u));
    set_ram8(g, WRAM_SUB_TANKS + 3u, ram8(g, 0x18413u));
    set_ram8(g, WRAM_MAX_HEALTH, ram8(g, 0x18414u));
    set_ram8(g, WRAM_ARMOUR, ram8(g, 0x18415u));
    set_ram8(g, WRAM_HEART_TANKS, ram8(g, 0x1842Cu));
    uint8_t index = 0x15u;
    do {
        set_ram8(g, WRAM_SUB_TANKS + 4u + index, ram8(g, 0x18416u + index));
        index = index - 1u;
    } while ((index & 0x80u) == 0u);
    set_ram8(g, 0x11FAFu, 0u);
    set_ram8(g, 0x11FB2u, 0u);
}
