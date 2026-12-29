#include "helpers.h"

ROUTINE(update_stage_clear) {
    if (ram8(g, WRAM_OPENING_DONE) != 0u) {
        if (ram8(g, WRAM_STAGE) != 0x0Du) {
            set_ram8(g, WRAM_WEAPON_ENERGY + rom8(g, STAGE_WEAPON_OFFSETS + ram8(g, WRAM_STAGE)), 0xFFu);
        } else {
            set_ram8(g, WRAM_FINAL_STAGE, 5u);
        }
    } else {
        set_ram8(g, WRAM_OPENING_DONE, 1u);
    }
    add_ram8(g, WRAM_STAGE_END, 1);
    remove_object(g);
}
