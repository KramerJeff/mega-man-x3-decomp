#include "weapons/common.h"

ROUTINE(update_parasitic_bomb) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0x00u: parasitic_bomb_start(g); break;
    case 0x02u: parasitic_bomb_fly(g); break;
    case 0x04u: parasitic_bomb_deflected(g); break;
    case 0x06u:
    case 0x08u: parasitic_bomb_hit(g); break;
    case 0x0Au: parasitic_bomb_remove(g); break;
    default: break;
    }
}

ROUTINE(parasitic_bomb_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    add_ram8(g, WRAM_PLAYER_POD_COUNT, 1);
    set_obj8(g, OBJ_ATTR, (ram8(g, WRAM_PLAYER_ATTR) & 0x70u) | 6u);
    place_shot_at_muzzle_long(g);
    g->a = 0xFD00u;
    negate_if_mirrored(g);
    set_obj16(g, OBJ_X_SPEED, g->a);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)PARASITIC_BOMB_START_DATA_2);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)PARASITIC_BOMB_START_DATA);
    set_obj8(g, OBJ_SPRITE_SET, 6u);
    g->a = (high_byte((uint16_t)PARASITIC_BOMB_START_DATA) << 8) | 0u;
    set_anim(g);
    load_frame_tiles(g);
    draw_on_screen(g);
}

ROUTINE(parasitic_bomb_fly) {
    step_anim(g);
    uint16_t second = g->y;
    move_object_x(g);
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        g->y = (uint8_t)second;
        draw_on_screen(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 0x0Au);
    g->y = (uint8_t)second;
}

ROUTINE(parasitic_bomb_deflected) {
    set_obj8(g, OBJ_STATE, 2u);
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        g->y = (uint8_t)g->y;
        draw_on_screen(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 0x0Au);
    g->y = (uint8_t)g->y;
}

ROUTINE(parasitic_bomb_hit) {
    uint16_t second = g->y;
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        spawn_explosion(g);
        g->y = (uint8_t)second;
        return;
    }
    set_obj8(g, OBJ_TYPE, 0x1Eu);
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x40u);
    set_obj8(g, OBJ_STATE, 0u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_LAYER, 2u);
    start_anim(g, 1u);
    uint16_t second_2 = g->y;
    play_sound_centred(g, 0x3Bu);
    set_obj16(g, OBJ_X, near16(g, obj16(g, 0x38u) + OBJ_X));
    set_obj16(g, OBJ_Y, near16(g, obj16(g, 0x38u) + OBJ_Y));
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        g->y = (uint8_t)second_2;
        draw_on_screen(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 0x0Au);
    g->y = (uint8_t)second_2;
}
