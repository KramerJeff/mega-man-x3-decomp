#include "stage_objects/common.h"

ROUTINE(update_stage_end_line) {
    if (obj8(g, OBJ_STATE) == 0u) {
        add_obj8(g, OBJ_STATE, 1);
        if (!(ram8(g, WRAM_WEAPON_ENERGY + 8u) & 0x40u)) {
            remove_object(g);
            return;
        }
    }
    if (obj16(g, OBJ_X) < ram16(g, WRAM_PLAYER_X)) {
        set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, ram16(g, WRAM_CAMERA_X));
        set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, ram16(g, WRAM_CAMERA_X));
        set_ram16(g, WRAM_CAMERA_TARGET_MAX_Y, ram16(g, WRAM_CAMERA_Y));
        set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, ram16(g, WRAM_CAMERA_Y));
        add_ram8(g, WRAM_STAGE_END, 1);
        remove_object(g);
        return;
    }
    remove_if_far(g);
}
