#ifndef MMX3_PLAY_API_H
#define MMX3_PLAY_API_H

#include <stdbool.h>
#include <stdint.h>

typedef struct Play Play;

Play *play_new(const uint8_t *rom, uint32_t rom_size, bool verify);
void play_free(Play *play);
bool play_frame(Play *play, uint32_t buttons, bool draw);
bool play_step(Play *play, uint32_t buttons, uint32_t kind, uint32_t cut, bool draw);
const char *play_message(const Play *play);
uint8_t *play_ram(Play *play, bool rom);
void play_picture(Play *play, uint8_t *pixels);
void play_sound(const Play *play, int16_t *samples, uint32_t count);
bool play_is_c_sound(const Play *play);

#endif
