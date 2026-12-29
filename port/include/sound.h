#ifndef MMX3_SOUND_H
#define MMX3_SOUND_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint8_t *ram;
    uint8_t in[4];
    void *owner;
    void (*write_chip)(void *owner, uint8_t reg, uint8_t value);
    uint8_t (*read_chip)(void *owner, uint8_t reg);
    void (*answer)(void *owner, uint8_t port, uint8_t value);
    uint8_t receiving;
    uint8_t command;
    uint8_t counter;
    uint16_t target;
} Sound;

void sound_start(Sound *s);
void sound_tick(Sound *s);
bool sound_command(Sound *s, uint8_t command);
bool sound_receive(Sound *s);

#endif
