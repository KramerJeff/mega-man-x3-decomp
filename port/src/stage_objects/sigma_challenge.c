#include "items/common.h"

ROUTINE(update_sigma_challenge) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: sigma_challenge_wait(g); break;
    case 2u: sigma_challenge_talk(g); break;
    case 4u: sigma_challenge_shake(g); break;
    default: break;
    }
}

ROUTINE(sigma_challenge_wait) {
    if ((ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) & 0x04u) != 0u && ram8(g, WRAM_REMATCHES_WON) == 0xFFu) {
        set_obj8(g, OBJ_STATE, 2u);
        player_enter_door(g);
        set_a8(g, 0x30u);
        open_message_window(g);
    }
}

ROUTINE(sigma_challenge_talk) {
    if ((ram8(g, WRAM_MESSAGE_STATE) & 0x80u) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        add_ram8(g, WRAM_STAGE_END, 1);
        set_ram8(g, WRAM_FINAL_STAGE, 4u);
    }
    sigma_challenge_shake(g);
}

ROUTINE(sigma_challenge_shake) {
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x3Fu) == 0u) {
        set_a8(g, 0x40u);
        start_shake_y(g);
    }
    set_ram16(g, 0u, 0xFF80u);
    set_ram16(g, 2u, 0xFF80u);
    set_ram16(g, 4u, 0x00FFu);
    set_ram16(g, 6u, 0x00FFu);
    set_ram16(g, 8u, 0x0001u);
    spawn_random_explosions(g);
}
