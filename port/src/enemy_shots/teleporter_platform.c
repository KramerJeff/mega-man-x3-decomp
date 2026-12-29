#include "helpers.h"

ROUTINE(update_teleporter_platform) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: teleporter_platform_start(g); break;
    case 2u: teleporter_platform_run(g); break;
    case 4u: teleporter_platform_remove(g); break;
    case 6u:
    case 8u:
    case 0x0Au: teleporter_platform_resume(g); break;
    default: break;
    }
}

ROUTINE(teleporter_platform_start) {
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x40u);
    set_obj8(g, OBJ_SPRITE_SET, 0xB7u);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, 0x18200u + 0x00D6u));
    set_obj8(g, OBJ_ATTR, ram8(g, 0x18300u + 0x00D6u));
    set_obj16(g, OBJ_HITBOX, (uint16_t)TELEPORTER_PLATFORM_START_DATA);
    g->a = (high_byte((uint16_t)TELEPORTER_PLATFORM_START_DATA) << 8) | 0u;
    set_anim(g);
}

ROUTINE(teleporter_platform_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    teleporter_platform_run(g);
}

ROUTINE(teleporter_platform_run) {
    draw_on_screen(g);
    set_obj8(g, OBJ_CONTACT, 0x80u);
    set_a8(g, 0x80u);
    push_player_out(g);
    push_vehicle_out(g);
    if ((obj8(g, OBJ_CONTACT) & 1u) != 0u) {
        set_ram8(g, WRAM_PLAYER_TERRAIN_TOUCH, ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) | 4u);
        return;
    }
    set_obj16(g, OBJ_HITBOX, (uint16_t)TELEPORTER_PLATFORM_RUN_DATA);
    set_obj8(g, OBJ_CONTACT, 0x80u);
    set_a8(g, 0x80u);
    push_player_out(g);
    push_vehicle_out(g);
    set_obj16(g, OBJ_HITBOX, (uint16_t)TELEPORTER_PLATFORM_START_DATA);
}

ROUTINE(teleporter_platform_remove) {
    remove_enemy(g);
}
