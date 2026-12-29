#include "helpers.h"

ROUTINE(update_hawk_missile) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: hawk_missile_start(g); break;
    case 2u: hawk_missile_fly(g); break;
    case 4u: hawk_missile_deflected(g); break;
    case 6u:
    case 8u: hawk_missile_hit(g); break;
    default: break;
    }
}

ROUTINE(hawk_missile_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SPRITE_SET, 0x3Du);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_RIDE_ARMOUR_FLAGS + 13u));
    set_obj8(g, OBJ_LAYER, 0u);
    start_anim(g, 3u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)HAWK_MISSILE_START_DATA);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_VEHICLE_Y) + 2u);
    g->a = rom16(g, HAWK_MISSILE_START_DATA_2 + (uint8_t)(obj8(g, OBJ_PARAM) << 1));
    negate_if_mirrored(g);
    set_obj16(g, OBJ_X, g->a + ram16(g, WRAM_VEHICLE_X));
    g->a = 0xFA00u;
    negate_if_mirrored(g);
    set_obj16(g, OBJ_X_SPEED, g->a);
    set_obj16(g, OBJ_Y_ACCEL, 0u);
    play_sound_centred(g, 0x51u);
    find_effect_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        set_near8(g, slot, near8(g, slot) + 1u);
        set_near8(g, slot + OBJ_TYPE, 0x10u);
        set_near8(g, slot + OBJ_PARAM, 0x0Du);
        set_near8(g, slot + OBJ_SUB_STATE, 0x10u);
        set_near8(g, slot + OBJ_ATTR, obj8(g, OBJ_ATTR) & 0x70u);
        set_near8(g, slot + OBJ_TILE_BASE, 0u);
        g->a = 8u;
        negate_if_mirrored(g);
        set_near16(g, slot + OBJ_X, g->a + obj16(g, OBJ_X));
        set_near16(g, slot + OBJ_Y, obj16(g, OBJ_Y));
        set_near16(g, slot + OBJ_X_SPEED, 0u);
        set_near16(g, slot + OBJ_Y_SPEED, 0x0100u);
    }
    draw_on_screen(g);
}

ROUTINE(hawk_missile_fly) {
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        add_ram8(g, WRAM_RIDE_ARMOUR_MISSILE_COUNT, -1);
        remove_enemy(g);
        return;
    }
    move_object_x(g);
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(hawk_missile_deflected) {
    spawn_explosion(g);
    add_ram8(g, WRAM_RIDE_ARMOUR_MISSILE_COUNT, -1);
    remove_enemy(g);
}

ROUTINE(hawk_missile_hit) {
    spawn_hit_spark(g);
    add_ram8(g, WRAM_RIDE_ARMOUR_MISSILE_COUNT, -1);
    remove_enemy(g);
}
