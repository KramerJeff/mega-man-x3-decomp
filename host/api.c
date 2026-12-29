#include <stdlib.h>

#include "cx4.h"

Cx4 *cx4_new(const uint8_t *rom, uint32_t rom_size) {
    Cx4 *chip = malloc(sizeof(*chip));
    if (chip) {
        cx4_init(chip, rom, rom_size);
    }
    return chip;
}

void cx4_free(Cx4 *chip) {
    free(chip);
}
