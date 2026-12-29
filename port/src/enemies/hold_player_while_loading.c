#include "helpers.h"

ROUTINE(update_hold_player_while_loading) {
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) != 0u) {
        player_enter_door(g);
        return;
    }
    player_end_scene_wait(g);
    remove_object(g);
}
