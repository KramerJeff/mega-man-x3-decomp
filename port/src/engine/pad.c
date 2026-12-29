#include "helpers.h"

#define LOW_BUTTONS 0x00u
#define HIGH_BUTTONS 0x01u
#define BUTTONS 0x02u

ROUTINE(read_player_pad) {
    uint8_t low = obj8(g, WRAM_PAD1_HELD);
    uint8_t high = obj8(g, WRAM_PAD1_HELD + 1u);
    uint16_t last = ram16(g, WRAM_PLAYER_PAD_HELD);
    set_ram16(g, WRAM_PLAYER_PAD_LAST, last);
    set_obj8(g, BUTTONS, (uint8_t)(((low >> 2) & 0x3Cu) | (high & 0xC0u) | ((high >> 4) & 3u)));
    set_ram8(g, WRAM_PLAYER_PAD_HELD + 1u, high & 0x0Fu);
    map_pad_buttons(g);
    set_ram16(g, WRAM_PLAYER_PAD_PRESSED, (uint16_t)(~last & ram16(g, WRAM_PLAYER_PAD_HELD)));
}

static uint8_t pressed(const Game *g, uint32_t action, uint8_t as) {
    uint8_t wanted = ram8(g, WRAM_PAD_CONFIG + action);
    return wanted != 0u && (obj8(g, BUTTONS) & wanted) == wanted ? as : 0u;
}

ROUTINE(map_pad_buttons) {
    uint8_t low = pressed(g, 2u, 0x80u) | pressed(g, 3u, 0x20u) | pressed(g, 4u, 0x10u);
    uint8_t high = pressed(g, 1u, 0x80u) | pressed(g, 0u, 0x40u) | pressed(g, 5u, 0x10u);
    set_obj8(g, LOW_BUTTONS, (uint8_t)(low << 1));
    set_obj8(g, HIGH_BUTTONS, (uint8_t)(high << 1));
    set_ram8(g, WRAM_PLAYER_PAD_HELD, low);
    set_ram8(g, WRAM_PLAYER_PAD_HELD + 1u, ram8(g, WRAM_PLAYER_PAD_HELD + 1u) | high);
}
