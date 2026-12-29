#include "weapons/common.h"

#define VEHICLE_FRAME_FLAGS (WRAM_VEHICLE_ACTIVE + OBJ_FRAME_FLAGS)
#define VEHICLE_ATTR (WRAM_VEHICLE_ACTIVE + OBJ_ATTR)
#define PUNCHING 0x40u
#define PUNCH_HITBOXES 0xBB0Au

ROUTINE(ride_armour_punch_hit_follow) {
    set_obj8(g, OBJ_INVULNERABLE, (uint8_t)g->x);
    uint8_t flags = ram8(g, VEHICLE_FRAME_FLAGS);
    if ((flags & PUNCHING) == 0u) {
        remove_enemy(g);
        return;
    }
    if ((flags & 0x08u) != 0u) {
        set_obj8(g, OBJ_TYPE, 0x1Au);
    }
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_ATTR, ram8(g, VEHICLE_ATTR));
    set_obj16(g, OBJ_HITBOX, (uint16_t)(PUNCH_HITBOXES + ((ram16(g, VEHICLE_FRAME_FLAGS) & 0x0030u) >> 2)));
    set_obj16(g, OBJ_X, ram16(g, WRAM_VEHICLE_X));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_VEHICLE_Y));
}

ROUTINE(ride_armour_punch_hit_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_VISIBLE, 1u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    ride_armour_punch_hit_follow(g);
}

ROUTINE(update_ride_armour_punch_hit) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: ride_armour_punch_hit_start(g); break;
    case 2u:
    case 4u:
    case 6u:
    case 8u: ride_armour_punch_hit_follow(g); break;
    default: break;
    }
}
