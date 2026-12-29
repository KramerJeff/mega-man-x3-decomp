#ifndef MMX3_HELPERS_H
#define MMX3_HELPERS_H

#include "game.h"

static inline void start_anim(Game *g, uint8_t number) {
    set_a8(g, number);
    set_anim(g);
}

static inline void play_sound_here(Game *g, uint8_t command) {
    set_a8(g, command);
    sound_queue_at_object_long(g);
}

static inline void play_sound_centred(Game *g, uint8_t command) {
    set_a8(g, command);
    sound_queue_centred_long(g);
}

static inline void add_ram8(Game *g, uint32_t at, int amount) {
    set_ram8(g, at, (uint8_t)(ram8(g, at) + amount));
}

static inline void add_ram16(Game *g, uint32_t at, int amount) {
    set_ram16(g, at, (uint16_t)(ram16(g, at) + amount));
}

static inline void add_obj8(Game *g, uint32_t field, int amount) {
    set_obj8(g, field, (uint8_t)(obj8(g, field) + amount));
}

static inline void add_obj16(Game *g, uint32_t field, int amount) {
    set_obj16(g, field, (uint16_t)(obj16(g, field) + amount));
}

static inline uint8_t random8(Game *g) {
    random(g);
    return (uint8_t)g->a;
}

void check_overlap_in_first_page(Game *g);

#endif
