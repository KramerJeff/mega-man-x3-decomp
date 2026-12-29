#include "helpers.h"

ROUTINE(update_alarm_light) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: alarm_light_start(g); break;
    case 2u: alarm_light_run(g); break;
    case 4u: alarm_light_end(g); break;
    default: break;
    }
}

ROUTINE(alarm_light_start) {
    list_same_small_objects(g);
    if ((uint8_t)g->y != 0u) {
        remove_and_respawn(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_VISIBLE, 1u);
    set_obj8(g, OBJ_STEP, 8u);
    set_ram8(g, WRAM_COLOUR_SELECT, 1u);
    set_ram8(g, WRAM_COLOUR_MATH, 0x83u);
    set_ram8(g, WRAM_FIXED_RED, 0u);
    set_ram8(g, WRAM_FIXED_GREEN, 0u);
    set_ram8(g, WRAM_FIXED_BLUE, 0u);
}

ROUTINE(alarm_light_end) {
    set_ram8(g, WRAM_FIXED_RED, 0u);
    set_ram8(g, WRAM_FIXED_GREEN, 0u);
    set_ram8(g, WRAM_FIXED_BLUE, 0u);
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0u);
    remove_and_respawn(g);
}

ROUTINE(alarm_light_run) {
    add_obj8(g, OBJ_STEP, -1);
    if (obj8(g, OBJ_STEP) == 0u) {
        set_obj8(g, OBJ_STEP, 8u);
        set_ram8(g, WRAM_FIXED_GREEN, ram8(g, WRAM_FIXED_GREEN) + obj8(g, OBJ_VISIBLE));
        if ((obj8(g, OBJ_VISIBLE) & 0x80u) != 0u) {
            if (ram8(g, WRAM_SCENE_VARS) == 0u) {
                if (ram8(g, WRAM_FIXED_GREEN) < 4u) {
                    set_obj8(g, OBJ_VISIBLE, 1u);
                    set_ram8(g, WRAM_FIXED_GREEN, 5u);
                }
            } else if (ram8(g, WRAM_FIXED_GREEN) == 0u) {
                set_obj8(g, OBJ_STATE, 4u);
                return;
            }
        } else if (ram8(g, WRAM_FIXED_GREEN) >= 0x0Cu) {
            set_obj8(g, OBJ_VISIBLE, 0xFFu);
            set_ram8(g, WRAM_FIXED_GREEN, 0x0Bu);
        }
        set_ram8(g, WRAM_FIXED_BLUE, ram8(g, WRAM_FIXED_GREEN));
        set_ram8(g, WRAM_FIXED_RED, ram8(g, WRAM_FIXED_GREEN) >> 1);
    }
}
