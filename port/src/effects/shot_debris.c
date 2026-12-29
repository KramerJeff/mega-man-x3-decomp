#include "helpers.h"

ROUTINE(update_shot_debris) {
    if ((ram8(g, WRAM_MESSAGE_FLAGS + 1u) & 0x40u) == 0u) {
        update_debris(g);
        return;
    }
    add_ram8(g, WRAM_PLAYER_SHOT_TRAIL_COUNT, -1);
    remove_object(g);
}
