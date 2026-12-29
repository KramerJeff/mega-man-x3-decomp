#include "helpers.h"

ROUTINE(update_rex_part) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: rex_part_start(g); break;
    case 2u: rex_part_follow(g); break;
    default: break;
    }
}

ROUTINE(rex_part_start) {
    set_obj8(g, OBJ_SPRITE_SET, 0x86u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_STATE, 2u);
    start_anim(g, 5u);
}

ROUTINE(rex_part_follow) {
    if (ram8(g, WRAM_SCENE_VARS + 1u) == 4u || ram8(g, WRAM_SCENE_VARS + 5u) == 3u) {
        spawn_explosion(g);
        remove_object(g);
        return;
    }
    set_obj8(g, OBJ_ATTR, near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_ATTR));
    if ((int8_t)(ram8(g, WRAM_SCENE_VARS + 1u) - 4u) < 0) {
        add_obj8(g, OBJ_ATTR, 1);
        add_obj8(g, OBJ_ATTR, 1);
    }
    uint16_t value = (near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_FRAME_FLAGS) & 3u) << 1;
    set_obj16(g, OBJ_Y, near16(g, obj16(g, OBJ_Y_ACCEL) + OBJ_Y) + rom16(g, REX_PART_FOLLOW_DATA + value));
    set_obj16(g, OBJ_X, near16(g, obj16(g, OBJ_Y_ACCEL) + OBJ_X));
    draw_on_screen(g);
    g->y = value;
    step_anim(g);
}
