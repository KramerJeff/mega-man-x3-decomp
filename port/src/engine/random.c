#include "game.h"

ROUTINE(random) {
    uint16_t tripled = (uint16_t)(ram16(g, WRAM_RANDOM_SEED) * 3u);
    uint8_t high = high_byte(tripled);
    uint8_t low = (uint8_t)(high + ram8(g, WRAM_RANDOM_SEED));
    set_ram8(g, WRAM_RANDOM_SEED + 1u, high);
    set_ram8(g, WRAM_RANDOM_SEED, low);
    g->a = (uint16_t)((tripled << 8) | low);
}
