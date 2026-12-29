#include "helpers.h"

ROUTINE(update_sigma_stage_trigger) {
    switch (obj8(g, OBJ_PARAM)) {
    case 0u:
    case 2u: sigma_stage_trigger_zero(g); break;
    case 4u: sigma_stage_trigger_virus(g); break;
    default: break;
    }
}

ROUTINE(sigma_stage_trigger_zero) {
    if ((ram8(g, WRAM_PROGRESS_FLAGS) & 0x40u) == 0u) {
        if ((ram8(g, WRAM_STAGE_KEPT_FLAGS) & 1u) != 0u) {
            set_a8(g, 0u);
            change_blocks(g);
        } else {
            if (((uint16_t)(ram16(g, WRAM_PLAYER_X) - obj16(g, OBJ_X)) & 0x8000u) != 0u) {
                return;
            }
            set_ram16(g, WRAM_RIDE_ARMOUR_FLAGS + 1u, obj16(g, OBJ_X));
            g->a = ram16(g, WRAM_RIDE_ARMOUR_FLAGS + 1u) + 0x0040u;
            force_walk_to_x(g);
            set_a8(g, 0x10u);
            start_zero_scene(g);
            clear_shots(g);
        }
    }
    remove_and_respawn(g);
}

ROUTINE(sigma_stage_trigger_virus) {
    uint16_t second = g->y;
    if ((int16_t)(ram16(g, WRAM_PLAYER_X) - 0x07F0u) < 0) {
        return;
    }
    g->a = 0x0ADBu;
    force_walk_to_x(g);
    find_enemy_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x64u);
        set_near8(g, g->x + OBJ_PARAM, 0u);
        set_near16(g, g->x + OBJ_X, 0x07B0u);
        set_near16(g, g->x + OBJ_Y, 0x0640u);
    }
    g->y = (uint8_t)second;
    remove_and_respawn(g);
}
