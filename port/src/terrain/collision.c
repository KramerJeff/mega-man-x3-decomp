#include "helpers.h"
#include "terrain/common.h"

#define BOX_BANK 0x060000u
#define PLAYER_SLOT WRAM_PLAYER_ACTIVE
#define FACING_LEFT 0x40u
#define OVERLAP_X 0x00u

static uint8_t box8(Game *g, uint16_t object, uint32_t part) {
    return mem8(g, BOX_BANK + get16(g, object, OBJ_HITBOX) + part);
}

static uint8_t box_side(Game *g, uint16_t object) {
    uint8_t offset = box8(g, object, 5u);
    return get8(g, object, OBJ_ATTR) & FACING_LEFT ? (uint8_t)(0u - offset) : offset;
}

ROUTINE(push_vehicle_out) {
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (ram8(g, WRAM_VEHICLE_ACTIVE) == 0u) {
        value = high_byte(g->a);
        value_2 = ram8(g, WRAM_VEHICLE_ACTIVE);
    } else if ((ram8(g, WRAM_VEHICLE_HEALTH) & 0x7Fu) == 0u) {
        value = high_byte(g->a);
        value_2 = ram8(g, WRAM_VEHICLE_HEALTH) & 0x7Fu;
    } else {
        add_ram16(g, 0x0CE8u, 5);
        g->x = 0x0CC8u;
        check_overlap(g);
        if (g->c) {
            push_target_out(g);
        }
        add_ram16(g, 0x0CE8u, -5);
        value = high_byte(ram16(g, 0x0CE8u));
        value_2 = ram16(g, 0x0CE8u);
    }
    g->a = (value << 8) | value_2;
}

ROUTINE(push_player_out) {
    if ((ram8(g, WRAM_RIDE_ARMOUR_FLAGS) & 0x40u) == 0u && ram8(g, WRAM_PLAYER_TERRAIN_OFF) == 0u && (ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0u) {
        g->x = 0x09D8u;
        check_overlap(g);
        if (g->c) {
            set_ram16(g, 0x10u, 0x09D8u);
            set_ram16(g, 8u, near16(g, 0x09D8u + OBJ_X) - near16(g, 0x09D8u + OBJ_LAST_X));
            uint16_t index_3 = 0u;
            uint16_t value_5 = 0u;
            if (ram16(g, 6u) < 8u) {
                uint16_t index_2 = 0u;
                uint16_t value_4 = 0u;
                if ((ram16(g, 2u) & 0x8000u) == 0u) {
                    if ((obj8(g, OBJ_CONTACT) & 0x80u) == 0u && (near8(g, ram16(g, 0x10u) + OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
                        set_ram8(g, WRAM_PLAYER_DAMAGE, 0x7Fu);
                        damage_player_knockback(g);
                    }
                    if (ram16(g, 6u) < 4u) {
                        value_4 = ram16(g, 6u);
                        index_2 = 8u;
                    } else {
                        value_4 = 3u;
                        index_2 = 8u;
                    }
                } else {
                    set_obj16(g, OBJ_CONTACT, obj16(g, OBJ_CONTACT) | 1u);
                    if (ram16(g, 0x10u) == 0x09D8u) {
                        set_ram16(g, WRAM_PLAYER_SLOPE_PUSH, 0u);
                        set_ram16(g, WRAM_PLAYER_ICE_SPEED, 0u);
                    }
                    uint16_t value_3 = 0u;
                    if (ram16(g, 6u) < 4u) {
                        value_3 = ram16(g, 6u);
                    } else {
                        value_3 = 3u;
                    }
                    value_4 = 0u - (value_3 - 1u);
                    index_2 = 4u;
                }
                set_near16(g, ram16(g, 0x10u) + OBJ_Y, value_4 + near16(g, ram16(g, 0x10u) + OBJ_Y));
                set_near16(g, ram16(g, 0x10u) + OBJ_CONTACT, index_2 | near16(g, ram16(g, 0x10u) + OBJ_CONTACT));
                value_5 = near16(g, ram16(g, 0x10u) + OBJ_CONTACT);
                index_3 = ram16(g, 0x10u);
            } else {
                uint16_t value = 0u;
                if (ram16(g, 4u) < 8u) {
                    value = ram16(g, 4u);
                } else {
                    value = 7u;
                }
                uint16_t index = 0u;
                uint16_t value_2 = 0u;
                if ((ram16(g, 0u) & 0x8000u) == 0u) {
                    value_2 = value - 1u;
                    index = 2u;
                } else {
                    value_2 = 0u - (value - 1u);
                    index = 1u;
                }
                set_near16(g, ram16(g, 0x10u) + OBJ_X, value_2 + near16(g, ram16(g, 0x10u) + OBJ_X));
                set_near16(g, ram16(g, 0x10u) + OBJ_CONTACT, index | near16(g, ram16(g, 0x10u) + OBJ_CONTACT));
                value_5 = near16(g, ram16(g, 0x10u) + OBJ_CONTACT);
                index_3 = ram16(g, 0x10u);
            }
            g->a = value_5;
            g->y = index_3;
        }
    }
}

ROUTINE(push_target_out) {
    set_ram16(g, 0x10u, g->x);
    set_ram16(g, 8u, near16(g, g->x + OBJ_X) - near16(g, g->x + OBJ_LAST_X));
    uint16_t index_3 = 0u;
    if (ram16(g, 6u) < 8u) {
        uint16_t index_2 = 0u;
        uint16_t value_4 = 0u;
        if ((ram16(g, 2u) & 0x8000u) == 0u) {
            if ((obj8(g, OBJ_CONTACT) & 0x80u) == 0u && (near8(g, ram16(g, 0x10u) + OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
                set_ram8(g, WRAM_PLAYER_DAMAGE, 0x7Fu);
                damage_player_knockback(g);
            }
            if (ram16(g, 6u) < 4u) {
                value_4 = ram16(g, 6u);
                index_2 = 8u;
            } else {
                value_4 = 3u;
                index_2 = 8u;
            }
        } else {
            set_obj16(g, OBJ_CONTACT, obj16(g, OBJ_CONTACT) | 1u);
            if (ram16(g, 0x10u) == 0x09D8u) {
                set_ram16(g, WRAM_PLAYER_SLOPE_PUSH, 0u);
                set_ram16(g, WRAM_PLAYER_ICE_SPEED, 0u);
            }
            uint16_t value_3 = 0u;
            if (ram16(g, 6u) < 4u) {
                value_3 = ram16(g, 6u);
            } else {
                value_3 = 3u;
            }
            value_4 = 0u - (value_3 - 1u);
            index_2 = 4u;
        }
        set_near16(g, ram16(g, 0x10u) + OBJ_Y, value_4 + near16(g, ram16(g, 0x10u) + OBJ_Y));
        set_near16(g, ram16(g, 0x10u) + OBJ_CONTACT, index_2 | near16(g, ram16(g, 0x10u) + OBJ_CONTACT));
        index_3 = ram16(g, 0x10u);
    } else {
        uint16_t value = 0u;
        if (ram16(g, 4u) < 8u) {
            value = ram16(g, 4u);
        } else {
            value = 7u;
        }
        uint16_t index = 0u;
        uint16_t value_2 = 0u;
        if ((ram16(g, 0u) & 0x8000u) == 0u) {
            value_2 = value - 1u;
            index = 2u;
        } else {
            value_2 = 0u - (value - 1u);
            index = 1u;
        }
        set_near16(g, ram16(g, 0x10u) + OBJ_X, value_2 + near16(g, ram16(g, 0x10u) + OBJ_X));
        set_near16(g, ram16(g, 0x10u) + OBJ_CONTACT, index | near16(g, ram16(g, 0x10u) + OBJ_CONTACT));
        index_3 = ram16(g, 0x10u);
    }
    g->y = index_3;
}

ROUTINE(restore_probe_scratch) {
    uint8_t walls_only = ram8(g, WALLS_ONLY);
    answer_in_a(g, walls_only);
    if (walls_only != 0u) {
        put16(g, g->x, OBJ_X, ram16(g, SAVED_X));
        g->y = ram16(g, SAVED_Y);
        put16(g, g->x, OBJ_Y, g->y);
        g->z = g->y == 0u;
    }
}

ROUTINE(wall_sticky) {
    uint16_t object = ram16(g, OBJECT);
    uint16_t last = get16(g, object, OBJ_LAST_X);
    uint16_t now = get16(g, object, OBJ_X);
    uint16_t toward_last = last >= now ? 1u : 0u;
    g->y = toward_last;
    set_ram16(g, WORK_B, toward_last);
    uint16_t sum = (uint16_t)(last + get16(g, object, OBJ_X));
    uint16_t middle = sum >> 1;
    if (sum & 1u) {
        middle = (uint16_t)(middle + ram16(g, WORK_B));
    }
    put16(g, object, OBJ_X, middle);
    g->a = middle;
    g->x = ram16(g, WRAM_PLAYER_COLLISION_PASS);
    if (g->x != 0u) {
        set_ram8(g, WRAM_PLAYER_SHOT_FLAGS, ram8(g, WRAM_PLAYER_SHOT_FLAGS) | 8u);
    }
    set_a8(g, 0xFFu);
    g->n = true;
    g->z = false;
}

ROUTINE(collide_wall_point) {
    uint16_t object = g->x;
    probe_terrain_here(g);
    set_ram16(g, SAVED_X, get16(g, object, OBJ_X));
    g->y = get16(g, object, OBJ_Y);
    set_ram16(g, SAVED_Y, g->y);
    put8(g, object, OBJ_WALL_TILE, (uint8_t)g->a);
    set_ram16(g, OBJECT, object);
    uint8_t kind = (uint8_t)(g->a & KIND_MASK);
    g->x = (uint16_t)(kind * 2u);
    g->a = 0u;
    bool hit = kind >= 0x33u || kind == 0x11u;
    bool drop = false;
    if (kind == 0x11u) {
        wall_sticky(g);
        drop = true;
    } else if (kind == 0x3Eu) {
        wall_spikes(g);
    } else if (kind == 0x3Fu) {
        wall_deadly(g);
    } else if (kind >= 0x33u) {
        wall_solid(g);
    } else {
        tile_empty(g);
    }
    object = ram16(g, OBJECT);
    g->x = object;
    uint8_t side = get8(g, object, OBJ_PROBE_X) & 0x80u ? 2u : 1u;
    uint8_t touch = get8(g, object, OBJ_TERRAIN_TOUCH);
    bool set = hit && !drop;
    put8(g, object, OBJ_TERRAIN_TOUCH, set ? (uint8_t)(touch | side) : (uint8_t)(touch & ~side));
    restore_probe_scratch(g);
    answer_in_a(g, hit ? 1u : 0u);
}

static bool touches_wall(Game *g, uint16_t object, uint8_t height) {
    put8(g, object, OBJ_PROBE_Y, height);
    g->x = object;
    collide_wall_point(g);
    return !g->z;
}

ROUTINE(collide_walls) {
    uint16_t object = g->x;
    g->a = (uint16_t)(get16(g, object, OBJ_X) - get16(g, object, OBJ_LAST_X));
    set_ram16(g, PROBE_X, g->a);
    if (g->a == 0u) {
        return;
    }
    uint8_t side = box_side(g, object);
    uint8_t half = box8(g, object, 7u);
    set_a8(g, (uint8_t)(ram8(g, PROBE_X) & 0x80u ? side - half : side + half));
    put8(g, object, OBJ_PROBE_X, (uint8_t)g->a);
    if (touches_wall(g, object, box8(g, object, 6u))) {
        return;
    }
    if (touches_wall(g, object, (uint8_t)(box8(g, object, 6u) - box8(g, object, 8u) + box8(g, object, 9u)))) {
        return;
    }
    touches_wall(g, object, (uint8_t)(box8(g, object, 6u) + box8(g, object, 8u) - box8(g, object, 9u)));
}

static bool touches_ceiling(Game *g, uint16_t object, uint8_t side) {
    set_a8(g, side);
    put8(g, object, OBJ_PROBE_X, side);
    g->x = object;
    collide_ceiling_point(g);
    return !g->z;
}

static void touch_ceiling(Game *g, uint16_t object) {
    put8(g, object, OBJ_PROBE_Y, (uint8_t)(box8(g, object, 6u) - box8(g, object, 8u)));
    if (touches_ceiling(g, object, box_side(g, object))) {
        return;
    }
    if (touches_ceiling(g, object, (uint8_t)(box_side(g, object) - box8(g, object, 7u)))) {
        return;
    }
    touches_ceiling(g, object, (uint8_t)(box_side(g, object) + box8(g, object, 7u)));
}

static bool touches_floor(Game *g, uint16_t object, uint8_t side) {
    set_a8(g, side);
    put8(g, object, OBJ_PROBE_X, side);
    g->x = object;
    collide_floor_point(g);
    return !g->z;
}

static void touch_floor(Game *g, uint16_t object) {
    uint8_t reach = ram8(g, WRAM_PLAYER_COLLISION_PASS) != 0u ? 6u : 4u;
    if (get8(g, object, OBJ_FLOOR_SNAP_OFF) != 0u) {
        reach = 0u;
    }
    set_ram8(g, BLOCK_VALUE, (uint8_t)(reach | 0x80u));
    put8(g, object, OBJ_PROBE_Y, (uint8_t)(box8(g, object, 6u) + box8(g, object, 8u)));
    if (touches_floor(g, object, box_side(g, object))) {
        return;
    }
    set_ram8(g, BLOCK_VALUE, ram8(g, BLOCK_VALUE) & 0x7Fu);
    if (touches_floor(g, object, (uint8_t)(box_side(g, object) - box8(g, object, 7u)))) {
        return;
    }
    touches_floor(g, object, (uint8_t)(box_side(g, object) + box8(g, object, 7u)));
}

ROUTINE(collide_floor_or_ceiling) {
    uint16_t object = g->x;
    g->a = get16(g, object, OBJ_Y);
    uint16_t moved = (uint16_t)(g->a - get16(g, object, OBJ_LAST_Y));
    bool floor = !(moved & 0x8000u);
    if (moved == 0u) {
        g->a = get16(g, object, OBJ_Y_SPEED);
        if (g->a == 0u) {
            g->a = ram16(g, WALLS_ONLY);
            if (g->a != 0u) {
                g->x &= 0xFFu;
                g->y &= 0xFFu;
                return;
            }
            floor = true;
        } else {
            floor = (g->a & 0x8000u) != 0u;
        }
    }
    if (floor) {
        touch_floor(g, object);
    } else {
        touch_ceiling(g, object);
    }
}

static void collide(Game *g, uint16_t walls_only) {
    uint16_t object = g->dp;
    uint16_t page = g->dp;
    g->dp = 0u;
    g->x = object;
    g->a = 1u;
    set_ram16(g, WALLS_ONLY, walls_only);
    put16(g, object, OBJ_TERRAIN_TOUCH, get16(g, object, OBJ_TERRAIN_TOUCH) & 0xFF00u);
    collide_walls(g);
    collide_floor_or_ceiling(g);
    g->dp = page;
}

static void keeping_flags(Game *g, uint16_t walls_only, bool only_with_box) {
    bool carry = g->c;
    bool zero = g->z;
    bool negative = g->n;
    bool overflow = g->v;
    if (only_with_box && obj16(g, OBJ_HITBOX) == 0u) {
        g->a = 0u;
    } else {
        collide(g, walls_only);
    }
    g->c = carry;
    g->z = zero;
    g->n = negative;
    g->v = overflow;
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(collide_terrain) {
    keeping_flags(g, 0u, true);
}

ROUTINE(collide_terrain_walls) {
    keeping_flags(g, 1u, false);
}

static uint16_t object_of(Game *g) {
    g->x = ram16(g, OBJECT);
    return g->x;
}

ROUTINE(tile_empty) {
    answer_in_a(g, 0u);
    g->n = false;
}

ROUTINE(floor_out_of_water) {
    leave_water(g);
}

ROUTINE(floor_water) {
    enter_water(g);
}

static void slide(Game *g, uint16_t object, uint16_t amount, uint8_t high) {
    uint32_t sum = (uint32_t)amount + get16(g, object, OBJ_X_SUB);
    g->a = (uint16_t)sum;
    put16(g, object, OBJ_X_SUB, g->a);
    set_a8(g, (uint8_t)(get8(g, object, OBJ_X + 1u) + high + (sum >> 16)));
    put8(g, object, OBJ_X + 1u, (uint8_t)g->a);
    collide_walls(g);
}

static void convey(Game *g, uint16_t amount, uint16_t high) {
    set_ram16(g, FLOOR_KIND, high);
    slide(g, object_of(g), amount, (uint8_t)high);
    answer_in_a(g, 1u);
}

ROUTINE(floor_conveyor_right) {
    floor_solid(g);
    convey(g, 0x0080u, 0u);
}

ROUTINE(floor_conveyor_left) {
    floor_solid(g);
    convey(g, 0xFF80u, 0xFFFFu);
}

ROUTINE(clear_player_landing) {
    uint8_t pass = ram8(g, WRAM_PLAYER_COLLISION_PASS);
    set_a8(g, pass);
    if (pass & 0x80u) {
        set_ram16(g, WRAM_PLAYER_PUSH_X_SPEED, 0u);
    }
}

ROUTINE(touch_player) {
    bool carry = g->c;
    g->x = PLAYER_SLOT;
    check_overlap(g);
    if (g->c) {
        uint8_t contact = (uint8_t)(ram8(g, WRAM_PLAYER_CONTACT) | 0xC0u);
        g->y = ram16(g, OVERLAP_X);
        if (g->y & 0x8000u) {
            contact &= (uint8_t)~0x40u;
        }
        set_ram8(g, WRAM_PLAYER_CONTACT, contact);
    }
    g->c = carry;
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(slope_to_frame) {
    uint8_t tile = obj8(g, OBJ_FLOOR_TILE);
    uint8_t frame = 4u;
    if (tile != 0u) {
        static const uint8_t limits[] = {3u, 5u, 9u, 13u};
        frame = 0u;
        for (int i = 0; i < 4 && !((uint8_t)(tile - limits[i]) & 0x80u); i++) {
            frame++;
        }
    }
    set_a8(g, frame);
}

ROUTINE(slope_to_facing_frame) {
    bool moving = obj16(g, OBJ_X_SPEED) != 0u;
    slope_to_frame(g);
    uint8_t frame = (uint8_t)g->a;
    bool mirrored = moving ? (obj8(g, OBJ_X_SPEED + 1u) & 0x80u) != 0u : (obj8(g, OBJ_ATTR) & FACING_LEFT) != 0u;
    g->c = frame >= 4u;
    if (frame == 4u) {
        if (moving ? mirrored : !mirrored) {
            set_a8(g, 5u);
        }
    } else if (moving ? !mirrored : mirrored) {
        g->x = frame;
        set_a8(g, rom8(g, SLOPE_TO_FACING_FRAME_DATA + frame));
    }
}

ROUTINE(ceiling_out_of_water) {
    leave_water(g);
}

ROUTINE(ceiling_water) {
    enter_water(g);
}

ROUTINE(ceiling_quicksand) {
    set_ram8(g, UNUSED_ACCEL, 0x63u);
    answer_in_a(g, 0u);
}

ROUTINE(carry_player) {
    set_ram16(g, WRAM_PLAYER_X, (uint16_t)(obj16(g, OBJ_X) - obj16(g, OBJ_LAST_X) + ram16(g, WRAM_PLAYER_X)));
    g->a = (uint16_t)(obj16(g, OBJ_Y) - obj16(g, OBJ_LAST_Y) + ram16(g, WRAM_PLAYER_Y));
    set_ram16(g, WRAM_PLAYER_Y, g->a);
}

ROUTINE(carry_vehicle) {
    set_ram16(g, WRAM_VEHICLE_X, (obj16(g, OBJ_X) - obj16(g, OBJ_LAST_X)) + ram16(g, WRAM_VEHICLE_X));
    set_ram16(g, WRAM_VEHICLE_Y, (obj16(g, OBJ_Y) - obj16(g, OBJ_LAST_Y)) + ram16(g, WRAM_VEHICLE_Y));
}

ROUTINE(carry_vehicle_and_collide) {
    set_ram16(g, WRAM_VEHICLE_X, (obj16(g, OBJ_X) - obj16(g, OBJ_LAST_X)) + ram16(g, WRAM_VEHICLE_X));
    set_ram16(g, WRAM_VEHICLE_Y, (obj16(g, OBJ_Y) - obj16(g, OBJ_LAST_Y)) + ram16(g, WRAM_VEHICLE_Y));
    uint16_t own_page = g->dp;
    g->dp = 0x0CC8u;
    collide_terrain(g);
    g->dp = own_page;
}

ROUTINE(wall_solid) {
    set_ram8(g, 1u, 0u);
    uint8_t value = 0u;
    if ((near8(g, ram16(g, 0x002Cu) + 0x29u) & 0x80u) != 0u) {
        value = 0x11u - ram8(g, 0x0Cu);
    } else {
        add_ram8(g, 1u, -1);
        value = 0u - ram8(g, 0x0Cu);
    }
    uint8_t x = near8(g, ram16(g, 0x002Cu) + 5u);
    set_near8(g, ram16(g, 0x002Cu) + 5u, value + x);
    uint8_t value_3 = (near8(g, ram16(g, 0x002Cu) + 6u) + ram8(g, 1u)) + (((uint32_t)value + x > 0xFFu) ? 1u : 0u);
    set_near8(g, ram16(g, 0x002Cu) + 6u, value_3);
    uint8_t value_2 = 0u;
    if (ram8(g, WRAM_PLAYER_COLLISION_PASS) == 0u) {
        value_2 = high_byte(g->a);
    } else {
        set_near16(g, ram16(g, 0x002Cu) + 0xA7u, 0u);
        set_near16(g, ram16(g, 0x002Cu) + 0xB4u, 0u - near16(g, ram16(g, 0x002Cu) + 0xB4u));
        value_2 = high_byte(near16(g, ram16(g, 0x002Cu) + 0xB4u));
    }
    g->a = (value_2 << 8) | 1u;
    g->x = ram16(g, 0x002Cu);
    g->z = false;
    g->n = false;
}

ROUTINE(wall_spikes) {
    if (ram8(g, WRAM_PLAYER_COLLISION_PASS) != 0u) {
        set_ram8(g, WRAM_PLAYER_DAMAGE, 2u);
    }
    wall_solid(g);
    if (ram8(g, WRAM_PLAYER_COLLISION_PASS) != 0u) {
        set_ram8(g, WRAM_HIT_SIDE, ram8(g, WRAM_PLAYER_ATTR) & 0x40u);
        set_near8(g, g->x + 0xA7u, 0u);
        set_near8(g, g->x + 0xA8u, 0u);
        set_near8(g, g->x + 0xB4u, 0u);
        set_near8(g, g->x + 0xB5u, 0u);
        if (ram8(g, WRAM_PLAYER_HURT_OFF) == 0u) {
            damage_player_knockback(g);
        }
    }
    g->z = false;
    g->n = false;
}

ROUTINE(wall_deadly) {
    if (ram8(g, WRAM_PLAYER_COLLISION_PASS) != 0u) {
        set_ram8(g, WRAM_PLAYER_DAMAGE, 0x7Fu);
    }
    wall_solid(g);
    if (ram8(g, WRAM_PLAYER_COLLISION_PASS) != 0u) {
        set_ram8(g, WRAM_HIT_SIDE, ram8(g, WRAM_PLAYER_ATTR) & 0x40u);
        set_near8(g, g->x + 0xA7u, 0u);
        set_near8(g, g->x + 0xA8u, 0u);
        set_near8(g, g->x + 0xB4u, 0u);
        set_near8(g, g->x + 0xB5u, 0u);
        if (ram8(g, WRAM_PLAYER_HURT_OFF) == 0u) {
            damage_player_knockback(g);
        }
    }
    g->z = false;
    g->n = false;
}

ROUTINE(collide_ceiling_point) {
    uint16_t slot = g->x;
    set_near8(g, slot + 0x2Bu, near8(g, slot + 0x2Bu) & 0xF7u);
    probe_terrain_here(g);
    set_ram16(g, 0x10u, near16(g, slot + 5u));
    set_ram16(g, 0x12u, near16(g, slot + 8u));
    set_near8(g, slot + 0x2Eu, (uint8_t)g->a);
    set_ram16(g, 0x002Cu, slot);
    g->y = near16(g, slot + 8u);
    switch ((uint8_t)(((uint8_t)g->a & 0x3Fu) << 1)) {
    case 0u:
    case 0x1Eu:
    case 0x20u: ceiling_out_of_water(g); break;
    case 2u:
    case 4u:
    case 6u:
    case 8u:
    case 0x0Au:
    case 0x0Cu:
    case 0x0Eu:
    case 0x10u:
    case 0x12u:
    case 0x14u:
    case 0x16u:
    case 0x18u:
    case 0x24u:
    case 0x26u:
    case 0x28u:
    case 0x2Au:
    case 0x2Cu:
    case 0x2Eu:
    case 0x30u:
    case 0x32u:
    case 0x34u:
    case 0x36u:
    case 0x38u:
    case 0x3Au:
    case 0x3Cu:
    case 0x3Eu:
    case 0x40u:
    case 0x42u:
    case 0x44u:
    case 0x46u:
    case 0x48u:
    case 0x4Au:
    case 0x4Cu:
    case 0x4Eu:
    case 0x50u:
    case 0x52u:
    case 0x54u:
    case 0x56u:
    case 0x58u:
    case 0x5Au:
    case 0x5Cu:
    case 0x5Eu:
    case 0x60u:
    case 0x62u:
    case 0x64u: tile_empty(g); break;
    case 0x1Au:
    case 0x1Cu: ceiling_water(g); break;
    case 0x22u: ceiling_quicksand(g); break;
    case 0x66u:
    case 0x68u:
    case 0x6Au:
    case 0x6Cu:
    case 0x6Eu:
    case 0x70u:
    case 0x72u:
    case 0x74u:
    case 0x76u:
    case 0x78u:
    case 0x7Au: ceiling_solid(g); break;
    case 0x7Cu: ceiling_spikes(g); break;
    case 0x7Eu: ceiling_deadly(g); break;
    default: break;
    }
    if (g->z) {
        g->x = ram16(g, 0x002Cu);
        restore_probe_scratch(g);
        g->a = (uint8_t)g->a;
        return;
    }
    set_near8(g, ram16(g, 0x002Cu) + 0x2Bu, near8(g, ram16(g, 0x002Cu) + 0x2Bu) | 8u);
    g->x = ram16(g, 0x002Cu);
    restore_probe_scratch(g);
    g->a = 1u;
    g->z = false;
}

ROUTINE(ceiling_solid) {
    uint8_t y = near8(g, ram16(g, 0x002Cu) + 8u);
    set_near8(g, ram16(g, 0x002Cu) + 8u, (0x11u - ram8(g, 0x0Eu)) + y);
    uint8_t value = near8(g, ram16(g, 0x002Cu) + 9u) + (((uint32_t)(uint8_t)(0x11u - ram8(g, 0x0Eu)) + y > 0xFFu) ? 1u : 0u);
    set_near8(g, ram16(g, 0x002Cu) + 9u, value);
    g->x = ram16(g, 0x002Cu);
    g->z = false;
}

ROUTINE(ceiling_spikes) {
    if (ram8(g, WRAM_PLAYER_COLLISION_PASS) != 0u) {
        set_ram8(g, WRAM_PLAYER_DAMAGE, 2u);
    }
    ceiling_solid(g);
    if (ram8(g, WRAM_PLAYER_COLLISION_PASS) != 0u) {
        set_ram8(g, WRAM_HIT_SIDE, ram8(g, WRAM_PLAYER_ATTR) & 0x40u);
        set_near8(g, g->x + 0xA7u, 0u);
        set_near8(g, g->x + 0xA8u, 0u);
        set_near8(g, g->x + 0xB4u, 0u);
        set_near8(g, g->x + 0xB5u, 0u);
        if (ram8(g, WRAM_PLAYER_HURT_OFF) == 0u) {
            damage_player_knockback(g);
        }
    }
    g->z = false;
}

ROUTINE(ceiling_deadly) {
    if (ram8(g, WRAM_PLAYER_COLLISION_PASS) != 0u) {
        set_ram8(g, WRAM_PLAYER_DAMAGE, 0x7Fu);
    }
    ceiling_solid(g);
    if (ram8(g, WRAM_PLAYER_COLLISION_PASS) != 0u) {
        set_ram8(g, WRAM_HIT_SIDE, ram8(g, WRAM_PLAYER_ATTR) & 0x40u);
        set_near8(g, g->x + 0xA7u, 0u);
        set_near8(g, g->x + 0xA8u, 0u);
        set_near8(g, g->x + 0xB4u, 0u);
        set_near8(g, g->x + 0xB5u, 0u);
        if (ram8(g, WRAM_PLAYER_HURT_OFF) == 0u) {
            damage_player_knockback(g);
        }
    }
    g->z = false;
}

ROUTINE(collide_floor_point) {
    uint16_t slot = g->x;
    uint8_t probe_y = near8(g, slot + 0x2Au);
    set_near8(g, slot + 0x2Au, (ram8(g, 8u) & 0x7Fu) + near8(g, slot + 0x2Au));
    probe_terrain_here(g);
    set_near8(g, slot + 0x2Eu, (uint8_t)g->a);
    set_ram8(g, 0x18u, (uint8_t)g->a);
    set_ram16(g, 0x0028u, (uint8_t)(((uint8_t)g->a & 0x3Fu) << 1));
    set_ram16(g, 0x002Cu, slot);
    set_near8(g, slot + 0x2Au, probe_y);
    g->a = probe_y;
    collide_floor_tile(g);
}

ROUTINE(collide_floor_tile) {
    set_near8(g, ram16(g, 0x002Cu) + 0x2Bu, near8(g, ram16(g, 0x002Cu) + 0x2Bu) & 0xFBu);
    set_ram8(g, 1u, 0u);
    set_ram8(g, 3u, 0u);
    set_ram8(g, 2u, near8(g, ram16(g, 0x002Cu) + 0x2Au));
    if ((near8(g, ram16(g, 0x002Cu) + 0x2Au) & 0x80u) != 0u) {
        add_ram8(g, 3u, -1);
    }
    set_ram16(g, 0x10u, near16(g, ram16(g, 0x002Cu) + 5u));
    set_ram16(g, 0x12u, near16(g, ram16(g, 0x002Cu) + 8u));
    g->y = near16(g, ram16(g, 0x002Cu) + 8u);
    switch (ram16(g, 0x0028u)) {
    case 0u:
    case 0x1Eu:
    case 0x20u: floor_out_of_water(g); break;
    case 2u: floor_steep_down_low(g); break;
    case 4u: floor_steep_down_high(g); break;
    case 6u: floor_steep_up_high(g); break;
    case 8u: floor_steep_up_low(g); break;
    case 0x0Au: floor_gentle_down_1(g); break;
    case 0x0Cu: floor_gentle_down_2(g); break;
    case 0x0Eu: floor_gentle_down_3(g); break;
    case 0x10u: floor_gentle_down_4(g); break;
    case 0x12u: floor_gentle_up_4(g); break;
    case 0x14u: floor_gentle_up_3(g); break;
    case 0x16u: floor_gentle_up_2(g); break;
    case 0x18u: floor_gentle_up_1(g); break;
    case 0x1Au:
    case 0x1Cu: floor_water(g); break;
    case 0x22u: floor_quicksand(g); break;
    case 0x24u:
    case 0x28u:
    case 0x2Au:
    case 0x2Cu:
    case 0x2Eu:
    case 0x30u:
    case 0x32u:
    case 0x34u:
    case 0x36u:
    case 0x38u:
    case 0x3Au:
    case 0x3Cu:
    case 0x3Eu:
    case 0x40u:
    case 0x42u:
    case 0x44u:
    case 0x46u:
    case 0x48u:
    case 0x4Au:
    case 0x4Cu:
    case 0x4Eu:
    case 0x50u:
    case 0x52u:
    case 0x54u:
    case 0x56u:
    case 0x58u:
    case 0x5Au:
    case 0x5Cu:
    case 0x5Eu:
    case 0x60u:
    case 0x62u:
    case 0x64u: tile_empty(g); break;
    case 0x26u:
    case 0x66u:
    case 0x68u:
    case 0x6Au:
    case 0x6Cu:
    case 0x76u:
    case 0x78u:
    case 0x7Au: floor_solid(g); break;
    case 0x6Eu: floor_conveyor_left(g); break;
    case 0x70u: floor_conveyor_right(g); break;
    case 0x72u:
    case 0x74u: floor_slope_base(g); break;
    case 0x7Cu: floor_spikes(g); break;
    case 0x7Eu: floor_deadly(g); break;
    default: break;
    }
    if (g->z) {
        g->x = ram16(g, 0x002Cu);
        restore_probe_scratch(g);
        return;
    }
    uint16_t value = ram16(g, 0x002Cu);
    set_near8(g, value + 0x2Bu, near8(g, value + 0x2Bu) | 4u);
    clear_player_landing(g);
    g->x = value;
    restore_probe_scratch(g);
    set_a8(g, 1u);
    g->z = false;
}

ROUTINE(floor_solid) {
    set_ram8(g, 0u, ram8(g, 0x0Eu));
    set_ram8(g, 1u, 0u);
    if (ram8(g, WRAM_PLAYER_COLLISION_PASS) != 0u) {
        if ((ram16(g, 0x17u) & 0x8000u) == 0u) {
            set_near16(g, ram16(g, 0x002Cu) + 0xB4u, 0u);
        } else if (near16(g, ram16(g, 0x002Cu) + 0xB4u) == 0u) {
            uint16_t value = 0u;
            if (near16(g, ram16(g, 0x002Cu) + 0xA7u) != 0u) {
                value = near16(g, ram16(g, 0x002Cu) + 0xA7u);
            } else {
                value = near16(g, ram16(g, 0x002Cu) + 0x1Au);
            }
            set_near16(g, ram16(g, 0x002Cu) + 0xB4u, value);
        }
        set_near16(g, ram16(g, 0x002Cu) + 0xA7u, 0u);
    }
    set_near16(g, ram16(g, 0x002Cu) + 8u, ((ram8(g, 8u) & 0x7Fu) + near16(g, ram16(g, 0x002Cu) + 8u)) - ram16(g, 0u));
    set_near8(g, ram16(g, 0x002Cu) + 0x2Fu, 0u);
    g->a = (high_byte(near16(g, ram16(g, 0x002Cu) + 8u)) << 8) | 1u;
    g->x = ram16(g, 0x002Cu);
    g->z = false;
}

ROUTINE(floor_steep_down_low) {
    if ((ram8(g, 8u) & 0x80u) == 0u) {
        tile_empty(g);
        return;
    }
    set_ram8(g, 0u, ram8(g, 0x0Cu) >> 1);
    if ((uint8_t)(0x10u - ram8(g, 0u)) >= ram8(g, 0x0Eu)) {
        tile_empty(g);
        return;
    }
    set_near16(g, ram16(g, 0x002Cu) + 8u, ((ram16(g, 0x0Au) + 0x000Fu) - ram16(g, 0u)) - ram16(g, 2u));
    uint16_t value_2 = 0u;
    if (ram8(g, WRAM_PLAYER_COLLISION_PASS) == 0u) {
        value_2 = ram8(g, WRAM_PLAYER_COLLISION_PASS);
    } else if ((ram16(g, 0x17u) & 0x8000u) == 0u) {
        set_near16(g, ram16(g, 0x002Cu) + 0xA7u, 0u);
        set_near16(g, ram16(g, 0x002Cu) + 0xB4u, 0u);
        value_2 = ram8(g, WRAM_PLAYER_COLLISION_PASS);
    } else {
        uint16_t value = 0u;
        if ((near16(g, ram16(g, 0x002Cu) + 0xA7u) & 0x8000u) == 0u) {
            value = near16(g, ram16(g, 0x002Cu) + 0xA7u) - 0x0400u;
        } else {
            value = 0xFC00u;
        }
        set_near16(g, ram16(g, 0x002Cu) + 0xA7u, value);
        set_near16(g, ram16(g, 0x002Cu) + 0xB4u, 0u);
        value_2 = value;
    }
    uint16_t value_3 = 0u;
    if ((ram16(g, 0x17u) & 0x4000u) == 0u) {
        value_3 = value_2;
    } else {
        uint16_t x_sub = near16(g, ram16(g, 0x002Cu) + 4u);
        set_near16(g, ram16(g, 0x002Cu) + 4u, x_sub - 0x0120u);
        uint8_t value_4 = (near8(g, ram16(g, 0x002Cu) + 6u) - 1u) + ((x_sub >= 0x0120u) ? 1u : 0u);
        set_near8(g, ram16(g, 0x002Cu) + 6u, value_4);
        g->x = ram16(g, 0x002Cu);
        collide_walls(g);
        value_3 = g->a;
    }
    g->a = (high_byte(value_3) << 8) | 1u;
    g->z = false;
}

ROUTINE(floor_steep_down_high) {
    if ((ram8(g, 8u) & 0x80u) == 0u) {
        tile_empty(g);
        return;
    }
    set_ram8(g, 0u, (ram8(g, 0x0Cu) >> 1) + 8u);
    if ((uint8_t)(0x10u - ram8(g, 0u)) >= ram8(g, 0x0Eu)) {
        tile_empty(g);
        return;
    }
    set_near16(g, ram16(g, 0x002Cu) + 8u, ((ram16(g, 0x0Au) + 0x000Fu) - ram16(g, 0u)) - ram16(g, 2u));
    uint16_t value_2 = 0u;
    if (ram8(g, WRAM_PLAYER_COLLISION_PASS) == 0u) {
        value_2 = ram8(g, WRAM_PLAYER_COLLISION_PASS);
    } else if ((ram16(g, 0x17u) & 0x8000u) == 0u) {
        set_near16(g, ram16(g, 0x002Cu) + 0xA7u, 0u);
        set_near16(g, ram16(g, 0x002Cu) + 0xB4u, 0u);
        value_2 = ram8(g, WRAM_PLAYER_COLLISION_PASS);
    } else {
        uint16_t value = 0u;
        if ((near16(g, ram16(g, 0x002Cu) + 0xA7u) & 0x8000u) == 0u) {
            value = near16(g, ram16(g, 0x002Cu) + 0xA7u) - 0x0400u;
        } else {
            value = 0xFC00u;
        }
        set_near16(g, ram16(g, 0x002Cu) + 0xA7u, value);
        set_near16(g, ram16(g, 0x002Cu) + 0xB4u, 0u);
        value_2 = value;
    }
    uint16_t value_3 = 0u;
    if ((ram16(g, 0x17u) & 0x4000u) == 0u) {
        value_3 = value_2;
    } else {
        uint16_t x_sub = near16(g, ram16(g, 0x002Cu) + 4u);
        set_near16(g, ram16(g, 0x002Cu) + 4u, x_sub - 0x0120u);
        uint8_t value_4 = (near8(g, ram16(g, 0x002Cu) + 6u) - 1u) + ((x_sub >= 0x0120u) ? 1u : 0u);
        set_near8(g, ram16(g, 0x002Cu) + 6u, value_4);
        g->x = ram16(g, 0x002Cu);
        collide_walls(g);
        value_3 = g->a;
    }
    g->a = (high_byte(value_3) << 8) | 1u;
    g->z = false;
}

ROUTINE(floor_steep_up_high) {
    if ((ram8(g, 8u) & 0x80u) == 0u) {
        tile_empty(g);
        return;
    }
    set_ram8(g, 0u, (ram8(g, 0x0Cu) >> 1) + 8u);
    if (ram8(g, 0u) >= ram8(g, 0x0Eu)) {
        tile_empty(g);
        return;
    }
    set_near16(g, ram16(g, 0x002Cu) + 8u, ((ram16(g, 0x0Au) + ram16(g, 0u)) - ram16(g, 2u)) - (!((uint32_t)ram16(g, 0x0Au) + ram16(g, 0u) > 0xFFFFu) ? 1u : 0u));
    uint16_t value_2 = 0u;
    if (ram8(g, WRAM_PLAYER_COLLISION_PASS) == 0u) {
        value_2 = ram8(g, WRAM_PLAYER_COLLISION_PASS);
    } else if ((ram16(g, 0x17u) & 0x8000u) == 0u) {
        set_near16(g, ram16(g, 0x002Cu) + 0xA7u, 0u);
        set_near16(g, ram16(g, 0x002Cu) + 0xB4u, 0u);
        value_2 = ram8(g, WRAM_PLAYER_COLLISION_PASS);
    } else {
        uint16_t value = 0u;
        if ((near16(g, ram16(g, 0x002Cu) + 0xA7u) & 0x8000u) != 0u) {
            value = near16(g, ram16(g, 0x002Cu) + 0xA7u) + 0x0400u;
        } else {
            value = 0x0400u;
        }
        set_near16(g, ram16(g, 0x002Cu) + 0xA7u, value);
        set_near16(g, ram16(g, 0x002Cu) + 0xB4u, 0u);
        value_2 = value;
    }
    uint16_t value_3 = 0u;
    if ((ram16(g, 0x17u) & 0x4000u) == 0u) {
        value_3 = value_2;
    } else {
        uint16_t x_sub = near16(g, ram16(g, 0x002Cu) + 4u);
        set_near16(g, ram16(g, 0x002Cu) + 4u, x_sub + 0x0120u);
        uint8_t value_4 = near8(g, ram16(g, 0x002Cu) + 6u) + ((x_sub >= 0xFEE0u) ? 1u : 0u);
        set_near8(g, ram16(g, 0x002Cu) + 6u, value_4);
        g->x = ram16(g, 0x002Cu);
        collide_walls(g);
        value_3 = g->a;
    }
    g->a = (high_byte(value_3) << 8) | 1u;
    g->z = false;
}

ROUTINE(floor_steep_up_low) {
    if ((ram8(g, 8u) & 0x80u) == 0u) {
        tile_empty(g);
        return;
    }
    set_ram8(g, 0u, ram8(g, 0x0Cu) >> 1);
    if (ram8(g, 0u) >= ram8(g, 0x0Eu)) {
        tile_empty(g);
        return;
    }
    set_near16(g, ram16(g, 0x002Cu) + 8u, ((ram16(g, 0x0Au) + ram16(g, 0u)) - ram16(g, 2u)) - (!((uint32_t)ram16(g, 0x0Au) + ram16(g, 0u) > 0xFFFFu) ? 1u : 0u));
    uint16_t value_2 = 0u;
    if (ram8(g, WRAM_PLAYER_COLLISION_PASS) == 0u) {
        value_2 = ram8(g, WRAM_PLAYER_COLLISION_PASS);
    } else if ((ram16(g, 0x17u) & 0x8000u) == 0u) {
        set_near16(g, ram16(g, 0x002Cu) + 0xA7u, 0u);
        set_near16(g, ram16(g, 0x002Cu) + 0xB4u, 0u);
        value_2 = ram8(g, WRAM_PLAYER_COLLISION_PASS);
    } else {
        uint16_t value = 0u;
        if ((near16(g, ram16(g, 0x002Cu) + 0xA7u) & 0x8000u) != 0u) {
            value = near16(g, ram16(g, 0x002Cu) + 0xA7u) + 0x0400u;
        } else {
            value = 0x0400u;
        }
        set_near16(g, ram16(g, 0x002Cu) + 0xA7u, value);
        set_near16(g, ram16(g, 0x002Cu) + 0xB4u, 0u);
        value_2 = value;
    }
    uint16_t value_3 = 0u;
    if ((ram16(g, 0x17u) & 0x4000u) == 0u) {
        value_3 = value_2;
    } else {
        uint16_t x_sub = near16(g, ram16(g, 0x002Cu) + 4u);
        set_near16(g, ram16(g, 0x002Cu) + 4u, x_sub + 0x0120u);
        uint8_t value_4 = near8(g, ram16(g, 0x002Cu) + 6u) + ((x_sub >= 0xFEE0u) ? 1u : 0u);
        set_near8(g, ram16(g, 0x002Cu) + 6u, value_4);
        g->x = ram16(g, 0x002Cu);
        collide_walls(g);
        value_3 = g->a;
    }
    g->a = (high_byte(value_3) << 8) | 1u;
    g->z = false;
}

ROUTINE(floor_gentle_down_1) {
    set_ram8(g, 6u, 0x10u);
    set_ram8(g, 7u, 0u);
    if ((ram8(g, 8u) & 0x80u) == 0u) {
        tile_empty(g);
        return;
    }
    set_ram8(g, 0u, ram8(g, 0x0Cu) >> 2);
    if ((uint8_t)(ram8(g, 6u) - ram8(g, 0u)) >= ram8(g, 0x0Eu)) {
        tile_empty(g);
        return;
    }
    set_near16(g, ram16(g, 0x002Cu) + 8u, (((ram16(g, 0x0Au) + ram16(g, 6u)) - ram16(g, 0u)) - (!((uint32_t)ram16(g, 0x0Au) + ram16(g, 6u) > 0xFFFFu) ? 1u : 0u)) - ram16(g, 2u));
    uint16_t value_2 = 0u;
    if (ram8(g, WRAM_PLAYER_COLLISION_PASS) == 0u) {
        value_2 = ram8(g, WRAM_PLAYER_COLLISION_PASS);
    } else if ((ram16(g, 0x17u) & 0x8000u) == 0u) {
        set_near16(g, ram16(g, 0x002Cu) + 0xA7u, 0u);
        set_near16(g, ram16(g, 0x002Cu) + 0xB4u, 0u);
        value_2 = ram8(g, WRAM_PLAYER_COLLISION_PASS);
    } else {
        uint16_t value = 0u;
        if ((near16(g, ram16(g, 0x002Cu) + 0xA7u) & 0x8000u) == 0u) {
            value = near16(g, ram16(g, 0x002Cu) + 0xA7u) - 0x0400u;
        } else {
            value = 0xFC00u;
        }
        set_near16(g, ram16(g, 0x002Cu) + 0xA7u, value);
        set_near16(g, ram16(g, 0x002Cu) + 0xB4u, 0u);
        value_2 = value;
    }
    uint16_t value_3 = 0u;
    if ((ram16(g, 0x17u) & 0x4000u) == 0u) {
        value_3 = value_2;
    } else {
        uint16_t x_sub = near16(g, ram16(g, 0x002Cu) + 4u);
        set_near16(g, ram16(g, 0x002Cu) + 4u, x_sub - 0x0100u);
        uint8_t value_4 = (near8(g, ram16(g, 0x002Cu) + 6u) - 1u) + ((x_sub >= 0x0100u) ? 1u : 0u);
        set_near8(g, ram16(g, 0x002Cu) + 6u, value_4);
        g->x = ram16(g, 0x002Cu);
        collide_walls(g);
        value_3 = g->a;
    }
    g->a = (high_byte(value_3) << 8) | 1u;
    g->z = false;
}

ROUTINE(floor_gentle_down_2) {
    set_ram8(g, 6u, 0x0Cu);
    set_ram8(g, 7u, 0u);
    if ((ram8(g, 8u) & 0x80u) == 0u) {
        tile_empty(g);
        return;
    }
    set_ram8(g, 0u, ram8(g, 0x0Cu) >> 2);
    if ((uint8_t)(ram8(g, 6u) - ram8(g, 0u)) >= ram8(g, 0x0Eu)) {
        tile_empty(g);
        return;
    }
    set_near16(g, ram16(g, 0x002Cu) + 8u, (((ram16(g, 0x0Au) + ram16(g, 6u)) - ram16(g, 0u)) - (!((uint32_t)ram16(g, 0x0Au) + ram16(g, 6u) > 0xFFFFu) ? 1u : 0u)) - ram16(g, 2u));
    uint16_t value_2 = 0u;
    if (ram8(g, WRAM_PLAYER_COLLISION_PASS) == 0u) {
        value_2 = ram8(g, WRAM_PLAYER_COLLISION_PASS);
    } else if ((ram16(g, 0x17u) & 0x8000u) == 0u) {
        set_near16(g, ram16(g, 0x002Cu) + 0xA7u, 0u);
        set_near16(g, ram16(g, 0x002Cu) + 0xB4u, 0u);
        value_2 = ram8(g, WRAM_PLAYER_COLLISION_PASS);
    } else {
        uint16_t value = 0u;
        if ((near16(g, ram16(g, 0x002Cu) + 0xA7u) & 0x8000u) == 0u) {
            value = near16(g, ram16(g, 0x002Cu) + 0xA7u) - 0x0400u;
        } else {
            value = 0xFC00u;
        }
        set_near16(g, ram16(g, 0x002Cu) + 0xA7u, value);
        set_near16(g, ram16(g, 0x002Cu) + 0xB4u, 0u);
        value_2 = value;
    }
    uint16_t value_3 = 0u;
    if ((ram16(g, 0x17u) & 0x4000u) == 0u) {
        value_3 = value_2;
    } else {
        uint16_t x_sub = near16(g, ram16(g, 0x002Cu) + 4u);
        set_near16(g, ram16(g, 0x002Cu) + 4u, x_sub - 0x0100u);
        uint8_t value_4 = (near8(g, ram16(g, 0x002Cu) + 6u) - 1u) + ((x_sub >= 0x0100u) ? 1u : 0u);
        set_near8(g, ram16(g, 0x002Cu) + 6u, value_4);
        g->x = ram16(g, 0x002Cu);
        collide_walls(g);
        value_3 = g->a;
    }
    g->a = (high_byte(value_3) << 8) | 1u;
    g->z = false;
}

ROUTINE(floor_gentle_down_3) {
    set_ram8(g, 6u, 8u);
    set_ram8(g, 7u, 0u);
    if ((ram8(g, 8u) & 0x80u) == 0u) {
        tile_empty(g);
        return;
    }
    set_ram8(g, 0u, ram8(g, 0x0Cu) >> 2);
    if ((uint8_t)(ram8(g, 6u) - ram8(g, 0u)) >= ram8(g, 0x0Eu)) {
        tile_empty(g);
        return;
    }
    set_near16(g, ram16(g, 0x002Cu) + 8u, (((ram16(g, 0x0Au) + ram16(g, 6u)) - ram16(g, 0u)) - (!((uint32_t)ram16(g, 0x0Au) + ram16(g, 6u) > 0xFFFFu) ? 1u : 0u)) - ram16(g, 2u));
    uint16_t value_2 = 0u;
    if (ram8(g, WRAM_PLAYER_COLLISION_PASS) == 0u) {
        value_2 = ram8(g, WRAM_PLAYER_COLLISION_PASS);
    } else if ((ram16(g, 0x17u) & 0x8000u) == 0u) {
        set_near16(g, ram16(g, 0x002Cu) + 0xA7u, 0u);
        set_near16(g, ram16(g, 0x002Cu) + 0xB4u, 0u);
        value_2 = ram8(g, WRAM_PLAYER_COLLISION_PASS);
    } else {
        uint16_t value = 0u;
        if ((near16(g, ram16(g, 0x002Cu) + 0xA7u) & 0x8000u) == 0u) {
            value = near16(g, ram16(g, 0x002Cu) + 0xA7u) - 0x0400u;
        } else {
            value = 0xFC00u;
        }
        set_near16(g, ram16(g, 0x002Cu) + 0xA7u, value);
        set_near16(g, ram16(g, 0x002Cu) + 0xB4u, 0u);
        value_2 = value;
    }
    uint16_t value_3 = 0u;
    if ((ram16(g, 0x17u) & 0x4000u) == 0u) {
        value_3 = value_2;
    } else {
        uint16_t x_sub = near16(g, ram16(g, 0x002Cu) + 4u);
        set_near16(g, ram16(g, 0x002Cu) + 4u, x_sub - 0x0100u);
        uint8_t value_4 = (near8(g, ram16(g, 0x002Cu) + 6u) - 1u) + ((x_sub >= 0x0100u) ? 1u : 0u);
        set_near8(g, ram16(g, 0x002Cu) + 6u, value_4);
        g->x = ram16(g, 0x002Cu);
        collide_walls(g);
        value_3 = g->a;
    }
    g->a = (high_byte(value_3) << 8) | 1u;
    g->z = false;
}

ROUTINE(floor_gentle_down_4) {
    set_ram8(g, 6u, 4u);
    set_ram8(g, 7u, 0u);
    if ((ram8(g, 8u) & 0x80u) == 0u) {
        tile_empty(g);
        return;
    }
    set_ram8(g, 0u, ram8(g, 0x0Cu) >> 2);
    if ((uint8_t)(ram8(g, 6u) - ram8(g, 0u)) >= ram8(g, 0x0Eu)) {
        tile_empty(g);
        return;
    }
    set_near16(g, ram16(g, 0x002Cu) + 8u, (((ram16(g, 0x0Au) + ram16(g, 6u)) - ram16(g, 0u)) - (!((uint32_t)ram16(g, 0x0Au) + ram16(g, 6u) > 0xFFFFu) ? 1u : 0u)) - ram16(g, 2u));
    uint16_t value_2 = 0u;
    if (ram8(g, WRAM_PLAYER_COLLISION_PASS) == 0u) {
        value_2 = ram8(g, WRAM_PLAYER_COLLISION_PASS);
    } else if ((ram16(g, 0x17u) & 0x8000u) == 0u) {
        set_near16(g, ram16(g, 0x002Cu) + 0xA7u, 0u);
        set_near16(g, ram16(g, 0x002Cu) + 0xB4u, 0u);
        value_2 = ram8(g, WRAM_PLAYER_COLLISION_PASS);
    } else {
        uint16_t value = 0u;
        if ((near16(g, ram16(g, 0x002Cu) + 0xA7u) & 0x8000u) == 0u) {
            value = near16(g, ram16(g, 0x002Cu) + 0xA7u) - 0x0400u;
        } else {
            value = 0xFC00u;
        }
        set_near16(g, ram16(g, 0x002Cu) + 0xA7u, value);
        set_near16(g, ram16(g, 0x002Cu) + 0xB4u, 0u);
        value_2 = value;
    }
    uint16_t value_3 = 0u;
    if ((ram16(g, 0x17u) & 0x4000u) == 0u) {
        value_3 = value_2;
    } else {
        uint16_t x_sub = near16(g, ram16(g, 0x002Cu) + 4u);
        set_near16(g, ram16(g, 0x002Cu) + 4u, x_sub - 0x0100u);
        uint8_t value_4 = (near8(g, ram16(g, 0x002Cu) + 6u) - 1u) + ((x_sub >= 0x0100u) ? 1u : 0u);
        set_near8(g, ram16(g, 0x002Cu) + 6u, value_4);
        g->x = ram16(g, 0x002Cu);
        collide_walls(g);
        value_3 = g->a;
    }
    g->a = (high_byte(value_3) << 8) | 1u;
    g->z = false;
}

ROUTINE(floor_gentle_up_4) {
    set_ram8(g, 6u, 0x0Cu);
    set_ram8(g, 7u, 0u);
    if ((ram8(g, 8u) & 0x80u) != 0u) {
        set_ram8(g, 0u, (ram8(g, 0x0Cu) >> 2) + ram8(g, 6u));
        if (ram8(g, 0u) < ram8(g, 0x0Eu)) {
            set_near16(g, ram16(g, 0x002Cu) + 8u, ((ram16(g, 0x0Au) + ram16(g, 0u)) - ram16(g, 2u)) - (!((uint32_t)ram16(g, 0x0Au) + ram16(g, 0u) > 0xFFFFu) ? 1u : 0u));
            uint16_t value_2 = 0u;
            if (ram8(g, WRAM_PLAYER_COLLISION_PASS) == 0u) {
                value_2 = ram8(g, WRAM_PLAYER_COLLISION_PASS);
            } else if ((ram16(g, 0x17u) & 0x8000u) == 0u) {
                set_near16(g, ram16(g, 0x002Cu) + 0xA7u, 0u);
                set_near16(g, ram16(g, 0x002Cu) + 0xB4u, 0u);
                value_2 = ram8(g, WRAM_PLAYER_COLLISION_PASS);
            } else {
                uint16_t value = 0u;
                if ((near16(g, ram16(g, 0x002Cu) + 0xA7u) & 0x8000u) != 0u) {
                    value = near16(g, ram16(g, 0x002Cu) + 0xA7u) + 0x0400u;
                } else {
                    value = 0x0400u;
                }
                set_near16(g, ram16(g, 0x002Cu) + 0xA7u, value);
                set_near16(g, ram16(g, 0x002Cu) + 0xB4u, 0u);
                value_2 = value;
            }
            uint16_t value_3 = 0u;
            if ((ram16(g, 0x17u) & 0x4000u) == 0u) {
                value_3 = value_2;
            } else {
                uint16_t x_sub = near16(g, ram16(g, 0x002Cu) + 4u);
                set_near16(g, ram16(g, 0x002Cu) + 4u, x_sub + 0x0100u);
                uint8_t value_4 = near8(g, ram16(g, 0x002Cu) + 6u) + ((x_sub >= 0xFF00u) ? 1u : 0u);
                set_near8(g, ram16(g, 0x002Cu) + 6u, value_4);
                g->x = ram16(g, 0x002Cu);
                collide_walls(g);
                value_3 = g->a;
            }
            g->a = (high_byte(value_3) << 8) | 1u;
            g->z = false;
            return;
        }
    }
    g->z = true;
}

ROUTINE(floor_gentle_up_3) {
    set_ram8(g, 6u, 8u);
    set_ram8(g, 7u, 0u);
    if ((ram8(g, 8u) & 0x80u) != 0u) {
        set_ram8(g, 0u, (ram8(g, 0x0Cu) >> 2) + ram8(g, 6u));
        if (ram8(g, 0u) < ram8(g, 0x0Eu)) {
            set_near16(g, ram16(g, 0x002Cu) + 8u, ((ram16(g, 0x0Au) + ram16(g, 0u)) - ram16(g, 2u)) - (!((uint32_t)ram16(g, 0x0Au) + ram16(g, 0u) > 0xFFFFu) ? 1u : 0u));
            uint16_t value_2 = 0u;
            if (ram8(g, WRAM_PLAYER_COLLISION_PASS) == 0u) {
                value_2 = ram8(g, WRAM_PLAYER_COLLISION_PASS);
            } else if ((ram16(g, 0x17u) & 0x8000u) == 0u) {
                set_near16(g, ram16(g, 0x002Cu) + 0xA7u, 0u);
                set_near16(g, ram16(g, 0x002Cu) + 0xB4u, 0u);
                value_2 = ram8(g, WRAM_PLAYER_COLLISION_PASS);
            } else {
                uint16_t value = 0u;
                if ((near16(g, ram16(g, 0x002Cu) + 0xA7u) & 0x8000u) != 0u) {
                    value = near16(g, ram16(g, 0x002Cu) + 0xA7u) + 0x0400u;
                } else {
                    value = 0x0400u;
                }
                set_near16(g, ram16(g, 0x002Cu) + 0xA7u, value);
                set_near16(g, ram16(g, 0x002Cu) + 0xB4u, 0u);
                value_2 = value;
            }
            uint16_t value_3 = 0u;
            if ((ram16(g, 0x17u) & 0x4000u) == 0u) {
                value_3 = value_2;
            } else {
                uint16_t x_sub = near16(g, ram16(g, 0x002Cu) + 4u);
                set_near16(g, ram16(g, 0x002Cu) + 4u, x_sub + 0x0100u);
                uint8_t value_4 = near8(g, ram16(g, 0x002Cu) + 6u) + ((x_sub >= 0xFF00u) ? 1u : 0u);
                set_near8(g, ram16(g, 0x002Cu) + 6u, value_4);
                g->x = ram16(g, 0x002Cu);
                collide_walls(g);
                value_3 = g->a;
            }
            g->a = (high_byte(value_3) << 8) | 1u;
            g->z = false;
            return;
        }
    }
    g->z = true;
}

ROUTINE(floor_gentle_up_2) {
    set_ram8(g, 6u, 4u);
    set_ram8(g, 7u, 0u);
    if ((ram8(g, 8u) & 0x80u) != 0u) {
        set_ram8(g, 0u, (ram8(g, 0x0Cu) >> 2) + ram8(g, 6u));
        if (ram8(g, 0u) < ram8(g, 0x0Eu)) {
            set_near16(g, ram16(g, 0x002Cu) + 8u, ((ram16(g, 0x0Au) + ram16(g, 0u)) - ram16(g, 2u)) - (!((uint32_t)ram16(g, 0x0Au) + ram16(g, 0u) > 0xFFFFu) ? 1u : 0u));
            uint16_t value_2 = 0u;
            if (ram8(g, WRAM_PLAYER_COLLISION_PASS) == 0u) {
                value_2 = ram8(g, WRAM_PLAYER_COLLISION_PASS);
            } else if ((ram16(g, 0x17u) & 0x8000u) == 0u) {
                set_near16(g, ram16(g, 0x002Cu) + 0xA7u, 0u);
                set_near16(g, ram16(g, 0x002Cu) + 0xB4u, 0u);
                value_2 = ram8(g, WRAM_PLAYER_COLLISION_PASS);
            } else {
                uint16_t value = 0u;
                if ((near16(g, ram16(g, 0x002Cu) + 0xA7u) & 0x8000u) != 0u) {
                    value = near16(g, ram16(g, 0x002Cu) + 0xA7u) + 0x0400u;
                } else {
                    value = 0x0400u;
                }
                set_near16(g, ram16(g, 0x002Cu) + 0xA7u, value);
                set_near16(g, ram16(g, 0x002Cu) + 0xB4u, 0u);
                value_2 = value;
            }
            uint16_t value_3 = 0u;
            if ((ram16(g, 0x17u) & 0x4000u) == 0u) {
                value_3 = value_2;
            } else {
                uint16_t x_sub = near16(g, ram16(g, 0x002Cu) + 4u);
                set_near16(g, ram16(g, 0x002Cu) + 4u, x_sub + 0x0100u);
                uint8_t value_4 = near8(g, ram16(g, 0x002Cu) + 6u) + ((x_sub >= 0xFF00u) ? 1u : 0u);
                set_near8(g, ram16(g, 0x002Cu) + 6u, value_4);
                g->x = ram16(g, 0x002Cu);
                collide_walls(g);
                value_3 = g->a;
            }
            g->a = (high_byte(value_3) << 8) | 1u;
            g->z = false;
            return;
        }
    }
    g->z = true;
}

ROUTINE(floor_gentle_up_1) {
    set_ram8(g, 6u, 0u);
    set_ram8(g, 7u, 0u);
    if ((ram8(g, 8u) & 0x80u) != 0u) {
        set_ram8(g, 0u, (ram8(g, 0x0Cu) >> 2) + ram8(g, 6u));
        if (ram8(g, 0u) < ram8(g, 0x0Eu)) {
            set_near16(g, ram16(g, 0x002Cu) + 8u, ((ram16(g, 0x0Au) + ram16(g, 0u)) - ram16(g, 2u)) - (!((uint32_t)ram16(g, 0x0Au) + ram16(g, 0u) > 0xFFFFu) ? 1u : 0u));
            uint16_t value_2 = 0u;
            if (ram8(g, WRAM_PLAYER_COLLISION_PASS) == 0u) {
                value_2 = ram8(g, WRAM_PLAYER_COLLISION_PASS);
            } else if ((ram16(g, 0x17u) & 0x8000u) == 0u) {
                set_near16(g, ram16(g, 0x002Cu) + 0xA7u, 0u);
                set_near16(g, ram16(g, 0x002Cu) + 0xB4u, 0u);
                value_2 = ram8(g, WRAM_PLAYER_COLLISION_PASS);
            } else {
                uint16_t value = 0u;
                if ((near16(g, ram16(g, 0x002Cu) + 0xA7u) & 0x8000u) != 0u) {
                    value = near16(g, ram16(g, 0x002Cu) + 0xA7u) + 0x0400u;
                } else {
                    value = 0x0400u;
                }
                set_near16(g, ram16(g, 0x002Cu) + 0xA7u, value);
                set_near16(g, ram16(g, 0x002Cu) + 0xB4u, 0u);
                value_2 = value;
            }
            uint16_t value_3 = 0u;
            if ((ram16(g, 0x17u) & 0x4000u) == 0u) {
                value_3 = value_2;
            } else {
                uint16_t x_sub = near16(g, ram16(g, 0x002Cu) + 4u);
                set_near16(g, ram16(g, 0x002Cu) + 4u, x_sub + 0x0100u);
                uint8_t value_4 = near8(g, ram16(g, 0x002Cu) + 6u) + ((x_sub >= 0xFF00u) ? 1u : 0u);
                set_near8(g, ram16(g, 0x002Cu) + 6u, value_4);
                g->x = ram16(g, 0x002Cu);
                collide_walls(g);
                value_3 = g->a;
            }
            g->a = (high_byte(value_3) << 8) | 1u;
            g->z = false;
            return;
        }
    }
    g->z = true;
}

ROUTINE(floor_slope_base) {
    set_ram8(g, 0u, ram8(g, 8u) & 0x7Fu);
    set_ram8(g, 1u, 0u);
    uint16_t value_2 = ram16(g, 0x002Cu);
    set_near16(g, value_2 + 8u, (near16(g, value_2 + 8u) + ram16(g, 0u)) - 0x0010u);
    set_ram8(g, 0x1Au, ram8(g, 0x18u));
    g->x = value_2;
    probe_terrain_here(g);
    set_near8(g, value_2 + 0x2Eu, (uint8_t)g->a);
    set_ram8(g, 0x18u, (uint8_t)g->a);
    set_ram16(g, 0x0028u, (uint8_t)(((uint8_t)g->a & 0x3Fu) << 1));
    if ((ram8(g, 8u) & 0x80u) != 0u) {
        set_ram8(g, 0x0Eu, 0x80u);
        g->a = 0x0080u;
        collide_floor_tile(g);
        g->z = false;
        return;
    }
    set_ram8(g, 0u, ram8(g, 8u) & 0x7Fu);
    set_ram8(g, 1u, 0u);
    set_near16(g, ram16(g, 0x002Cu) + 8u, (near16(g, ram16(g, 0x002Cu) + 8u) + 0x0010u) - ram16(g, 0u));
    if ((ram8(g, 0x18u) & 0x80u) != 0u && ram8(g, WRAM_PLAYER_COLLISION_PASS) != 0u) {
        uint16_t value = 0u;
        if ((ram8(g, 0x1Au) & 0x3Fu) != 0x3Au) {
            if (((uint16_t)(near16(g, ram16(g, 0x002Cu) + 0xA7u) + 0x03C0u) & 0x8000u) == 0u) {
                value = near16(g, ram16(g, 0x002Cu) + 0xA7u) - 0x0040u;
            } else {
                value = 0xFC00u;
            }
        } else if (((uint16_t)(near16(g, ram16(g, 0x002Cu) + 0xA7u) - 0x03C0u) & 0x8000u) != 0u) {
            value = near16(g, ram16(g, 0x002Cu) + 0xA7u) + 0x0040u;
        } else {
            value = 0x0400u;
        }
        set_near16(g, ram16(g, 0x002Cu) + 0xA7u, value);
        set_near16(g, ram16(g, 0x002Cu) + 0xB4u, 0u);
    }
    if ((ram8(g, 0x1Au) & 0x40u) != 0u) {
        if ((ram8(g, 0x1Au) & 0x3Fu) != 0x3Au) {
            g->y = (uint8_t)(((uint8_t)g->a & 0x3Fu) << 1);
            floor_conveyor_left(g);
            return;
        }
        g->y = (uint8_t)(((uint8_t)g->a & 0x3Fu) << 1);
        floor_conveyor_right(g);
        return;
    }
    set_ram8(g, 0u, ram8(g, 0x0Eu));
    set_ram8(g, 1u, 0u);
    set_near16(g, ram16(g, 0x002Cu) + 8u, ((ram8(g, 8u) & 0x7Fu) + near16(g, ram16(g, 0x002Cu) + 8u)) - ram16(g, 0u));
    set_near8(g, ram16(g, 0x002Cu) + 0x2Fu, 0u);
    g->a = (high_byte(near16(g, ram16(g, 0x002Cu) + 8u)) << 8) | 1u;
    g->y = (uint8_t)((near8(g, value_2 + 0x2Eu) & 0x3Fu) << 1);
    g->z = false;
}

ROUTINE(floor_spikes) {
    if (ram8(g, WRAM_PLAYER_COLLISION_PASS) != 0u) {
        set_ram8(g, WRAM_PLAYER_DAMAGE, 2u);
        set_ram8(g, 0u, ram8(g, 8u) & 0x7Fu);
        if ((int8_t)((ram8(g, 0x0Eu) - ram8(g, 0u)) - 2u) < 0) {
            tile_empty(g);
            return;
        }
        add_ram8(g, 0x0Eu, -1);
        add_ram8(g, 0x0Eu, -1);
    }
    floor_solid(g);
    if (ram8(g, WRAM_PLAYER_COLLISION_PASS) != 0u) {
        set_ram8(g, WRAM_HIT_SIDE, ram8(g, WRAM_PLAYER_ATTR) & 0x40u);
        set_near8(g, g->x + 0xA7u, 0u);
        set_near8(g, g->x + 0xA8u, 0u);
        set_near8(g, g->x + 0xB4u, 0u);
        set_near8(g, g->x + 0xB5u, 0u);
        if (ram8(g, WRAM_PLAYER_HURT_OFF) == 0u) {
            damage_player_knockback(g);
        }
    }
    g->z = false;
}

ROUTINE(floor_deadly) {
    if (ram8(g, WRAM_PLAYER_COLLISION_PASS) != 0u) {
        set_ram8(g, WRAM_PLAYER_DAMAGE, 0x7Fu);
        set_ram8(g, 0u, ram8(g, 8u) & 0x7Fu);
        if ((int8_t)((ram8(g, 0x0Eu) - ram8(g, 0u)) - 2u) < 0) {
            tile_empty(g);
            return;
        }
        add_ram8(g, 0x0Eu, -1);
        add_ram8(g, 0x0Eu, -1);
    }
    floor_solid(g);
    if (ram8(g, WRAM_PLAYER_COLLISION_PASS) != 0u) {
        set_ram8(g, WRAM_HIT_SIDE, ram8(g, WRAM_PLAYER_ATTR) & 0x40u);
        set_near8(g, g->x + 0xA7u, 0u);
        set_near8(g, g->x + 0xA8u, 0u);
        set_near8(g, g->x + 0xB4u, 0u);
        set_near8(g, g->x + 0xB5u, 0u);
        if (ram8(g, WRAM_PLAYER_HURT_OFF) == 0u) {
            damage_player_knockback(g);
        }
    }
    g->z = false;
}

ROUTINE(floor_quicksand) {
    uint16_t y_sub = near16(g, ram16(g, 0x002Cu) + 7u);
    set_near16(g, ram16(g, 0x002Cu) + 7u, y_sub + 0x0020u);
    uint8_t value = near8(g, ram16(g, 0x002Cu) + 9u) + ((y_sub >= 0xFFE0u) ? 1u : 0u);
    set_near8(g, ram16(g, 0x002Cu) + 9u, value);
    set_near8(g, ram16(g, 0x002Cu) + 0x2Fu, 8u);
    set_ram8(g, 0x1Eu, 0x63u);
    g->a = (high_byte(near16(g, ram16(g, 0x002Cu) + 7u)) << 8) | 1u;
    g->z = false;
}

ROUTINE(check_ceiling) {
    uint16_t hitbox_3 = obj16(g, PLAYER_HITBOX);
    set_obj8(g, PLAYER_PROBE_Y, (near8(g, hitbox_3 + OBJ_X + 1u) - near8(g, hitbox_3 + OBJ_Y)) - 2u);
    set_obj8(g, PLAYER_PROBE_X, near8(g, hitbox_3 + OBJ_X));
    probe_terrain(g);
    bool flag = false;
    uint16_t index = 0u;
    uint16_t index_2 = 0u;
    uint8_t value = 0u;
    if (((uint8_t)g->a & 0x3Fu) >= 0x33u) {
        value = (uint8_t)g->a & 0x3Fu;
        flag = value >= 0x33u;
        index = hitbox_3;
        index_2 = g->y;
    } else {
        uint16_t hitbox_2 = obj16(g, PLAYER_HITBOX);
        set_obj8(g, PLAYER_PROBE_X, near8(g, hitbox_2 + OBJ_X) + near8(g, hitbox_2 + OBJ_Y_SUB));
        probe_terrain(g);
        if (((uint8_t)g->a & 0x3Fu) >= 0x33u) {
            value = (uint8_t)g->a & 0x3Fu;
            flag = value >= 0x33u;
            index = hitbox_2;
            index_2 = g->y;
        } else {
            uint16_t hitbox = obj16(g, PLAYER_HITBOX);
            set_obj8(g, PLAYER_PROBE_X, near8(g, hitbox + OBJ_X) - near8(g, hitbox + OBJ_Y_SUB));
            probe_terrain(g);
            value = (uint8_t)g->a & 0x3Fu;
            flag = value >= 0x33u;
            index = hitbox;
            index_2 = g->y;
        }
    }
    bool flag_2 = false;
    if (!flag) {
        flag_2 = flag;
    } else {
        if (value == 0x3Fu || (value == 0x3Cu && (ram8(g, WRAM_ARMOUR) & 1u) != 0u)) {
            g->x = (uint8_t)index;
            g->y = (uint8_t)index_2;
            g->c = false;
            return;
        }
        flag_2 = true;
    }
    g->x = (uint8_t)index;
    g->y = (uint8_t)index_2;
    g->c = flag_2;
}

ROUTINE(check_wall_ahead) {
    uint16_t hitbox = obj16(g, PLAYER_HITBOX);
    uint8_t value_3 = near8(g, hitbox + OBJ_Y_SUB) + 1u;
    uint8_t value = 0u;
    if ((obj8(g, PLAYER_ATTR) & 0x40u) != 0u) {
        value = value_3;
    } else {
        uint8_t value_2 = 0u - value_3;
        value = value_2;
    }
    set_obj8(g, PLAYER_PROBE_X, value + near8(g, hitbox + OBJ_X));
    set_obj8(g, PLAYER_PROBE_Y, (near8(g, hitbox + OBJ_X + 1u) + near8(g, hitbox + OBJ_Y)) - near8(g, hitbox + OBJ_Y + 1u));
    probe_terrain(g);
    if (((uint8_t)g->a & 0x3Fu) == 0x3Fu) {
        g->x = (uint8_t)hitbox;
        g->y = (uint8_t)g->y;
        g->c = false;
        return;
    }
    bool flag = false;
    uint16_t index = 0u;
    uint16_t index_2 = 0u;
    if (((uint8_t)g->a & 0x3Fu) >= 0x33u) {
        flag = ((uint8_t)g->a & 0x3Fu) >= 0x33u;
        index = hitbox;
        index_2 = g->y;
    } else {
        uint16_t hitbox_2 = obj16(g, PLAYER_HITBOX);
        set_obj8(g, PLAYER_PROBE_Y, (near8(g, hitbox_2 + OBJ_X + 1u) - near8(g, hitbox_2 + OBJ_Y)) + near8(g, hitbox_2 + OBJ_Y + 1u));
        probe_terrain(g);
        flag = ((uint8_t)g->a & 0x3Fu) >= 0x33u;
        index = hitbox_2;
        index_2 = g->y;
    }
    g->x = (uint8_t)index;
    g->y = (uint8_t)index_2;
    g->c = flag;
}

ROUTINE(check_walls) {
    check_wall_right(g);
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (g->c) {
        index = (uint8_t)g->x;
        index_2 = 0u;
    } else {
        check_wall_left(g);
        if (g->c) {
            g->y = 0x0040u;
            return;
        }
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    }
    g->x = index;
    g->y = index_2;
}

ROUTINE(check_wall_right) {
    uint16_t hitbox = obj16(g, PLAYER_HITBOX);
    set_obj8(g, PLAYER_PROBE_X, (near8(g, hitbox + OBJ_Y_SUB) + 8u) + near8(g, hitbox + OBJ_X));
    set_obj8(g, PLAYER_WALL_KICK_KIND, 0u);
    uint8_t y = near8(g, hitbox + OBJ_Y + 1u);
    uint8_t value_4 = near8(g, hitbox + OBJ_X + 1u) + near8(g, hitbox + OBJ_Y);
    uint8_t value_3 = value_4 - y;
    set_obj8(g, PLAYER_PROBE_Y, value_3);
    probe_terrain(g);
    uint8_t x = 0u;
    if (((uint8_t)g->a & 0x3Fu) == 0x3Cu) {
        set_a8(g, (uint8_t)g->a & 0x3Fu);
        g->x = (uint8_t)hitbox;
        g->c = (uint8_t)g->a >= 0x3Cu;
        g->v = true;
        return;
    }
    bool flag = false;
    bool flag_2 = false;
    uint16_t index = 0u;
    uint16_t index_2 = 0u;
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (((uint8_t)g->a & 0x3Fu) >= 0x33u) {
        value = (uint8_t)g->a & 0x3Fu;
        flag = (((value_4 ^ value_3) & ((y ^ 0xFFu) ^ value_3)) & 0x80u) != 0u;
        index = hitbox;
    } else {
        add_obj8(g, PLAYER_WALL_KICK_KIND, 1);
        uint16_t hitbox_2 = obj16(g, PLAYER_HITBOX);
        set_obj8(g, PLAYER_PROBE_Y, near8(g, hitbox_2 + OBJ_X + 1u));
        probe_terrain(g);
        if (((uint8_t)g->a & 0x3Fu) >= 0x33u) {
            value = (uint8_t)g->a & 0x3Fu;
            flag = (((value_4 ^ value_3) & ((y ^ 0xFFu) ^ value_3)) & 0x80u) != 0u;
            index = hitbox_2;
        } else {
            add_obj8(g, PLAYER_WALL_KICK_KIND, 1);
            uint16_t hitbox_3 = obj16(g, PLAYER_HITBOX);
            uint8_t y_2 = near8(g, hitbox_3 + OBJ_Y);
            x = near8(g, hitbox_3 + OBJ_X + 1u);
            uint8_t value_5 = x - y_2;
            set_obj8(g, PLAYER_PROBE_Y, value_5);
            probe_terrain(g);
            if (((uint8_t)g->a & 0x3Fu) < 0x33u) {
                value_2 = (uint8_t)g->a & 0x3Fu;
                flag_2 = (((x ^ value_5) & ((y_2 ^ 0xFFu) ^ value_5)) & 0x80u) != 0u;
                index_2 = hitbox_3;
                set_a8(g, value_2);
                g->x = (uint8_t)index_2;
                g->c = false;
                g->v = flag_2;
                return;
            }
            value = (uint8_t)g->a & 0x3Fu;
            flag = (((x ^ value_5) & ((y_2 ^ 0xFFu) ^ value_5)) & 0x80u) != 0u;
            index = hitbox_3;
        }
    }
    if (value != 0x36u) {
        set_a8(g, value);
        g->x = (uint8_t)index;
        g->c = true;
        g->v = false;
        return;
    }
    value_2 = value;
    flag_2 = flag;
    index_2 = index;
    set_a8(g, value_2);
    g->x = (uint8_t)index_2;
    g->c = false;
    g->v = flag_2;
}

ROUTINE(check_wall_left) {
    uint16_t hitbox = obj16(g, PLAYER_HITBOX);
    set_obj8(g, PLAYER_PROBE_X, ((0u - near8(g, hitbox + OBJ_Y_SUB)) - 8u) + near8(g, hitbox + OBJ_X));
    set_obj8(g, PLAYER_WALL_KICK_KIND, 0u);
    uint8_t y = near8(g, hitbox + OBJ_Y + 1u);
    uint8_t value_4 = near8(g, hitbox + OBJ_X + 1u) + near8(g, hitbox + OBJ_Y);
    uint8_t value_3 = value_4 - y;
    set_obj8(g, PLAYER_PROBE_Y, value_3);
    probe_terrain(g);
    uint8_t x = 0u;
    if (((uint8_t)g->a & 0x3Fu) == 0x3Cu) {
        set_a8(g, (uint8_t)g->a & 0x3Fu);
        g->x = (uint8_t)hitbox;
        g->y = (uint8_t)g->y;
        g->c = (uint8_t)g->a >= 0x3Cu;
        g->v = true;
        return;
    }
    bool flag = false;
    bool flag_2 = false;
    uint16_t index = 0u;
    uint16_t index_2 = 0u;
    uint16_t index_3 = 0u;
    uint16_t index_4 = 0u;
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (((uint8_t)g->a & 0x3Fu) >= 0x33u) {
        value = (uint8_t)g->a & 0x3Fu;
        flag = (((value_4 ^ value_3) & ((y ^ 0xFFu) ^ value_3)) & 0x80u) != 0u;
        index = hitbox;
        index_2 = g->y;
    } else {
        add_obj8(g, PLAYER_WALL_KICK_KIND, 1);
        uint16_t hitbox_2 = obj16(g, PLAYER_HITBOX);
        set_obj8(g, PLAYER_PROBE_Y, near8(g, hitbox_2 + OBJ_X + 1u));
        probe_terrain(g);
        if (((uint8_t)g->a & 0x3Fu) >= 0x33u) {
            value = (uint8_t)g->a & 0x3Fu;
            flag = (((value_4 ^ value_3) & ((y ^ 0xFFu) ^ value_3)) & 0x80u) != 0u;
            index = hitbox_2;
            index_2 = g->y;
        } else {
            add_obj8(g, PLAYER_WALL_KICK_KIND, 1);
            uint16_t hitbox_3 = obj16(g, PLAYER_HITBOX);
            uint8_t y_2 = near8(g, hitbox_3 + OBJ_Y);
            x = near8(g, hitbox_3 + OBJ_X + 1u);
            uint8_t value_5 = x - y_2;
            set_obj8(g, PLAYER_PROBE_Y, value_5);
            probe_terrain(g);
            if (((uint8_t)g->a & 0x3Fu) < 0x33u) {
                value_2 = (uint8_t)g->a & 0x3Fu;
                flag_2 = (((x ^ value_5) & ((y_2 ^ 0xFFu) ^ value_5)) & 0x80u) != 0u;
                index_3 = hitbox_3;
                index_4 = g->y;
                set_a8(g, value_2);
                g->x = (uint8_t)index_3;
                g->y = (uint8_t)index_4;
                g->c = false;
                g->v = flag_2;
                return;
            }
            value = (uint8_t)g->a & 0x3Fu;
            flag = (((x ^ value_5) & ((y_2 ^ 0xFFu) ^ value_5)) & 0x80u) != 0u;
            index = hitbox_3;
            index_2 = g->y;
        }
    }
    if (value != 0x36u) {
        set_a8(g, value);
        g->x = (uint8_t)index;
        g->y = (uint8_t)index_2;
        g->c = true;
        g->v = false;
        return;
    }
    value_2 = value;
    flag_2 = flag;
    index_3 = index;
    index_4 = index_2;
    set_a8(g, value_2);
    g->x = (uint8_t)index_3;
    g->y = (uint8_t)index_4;
    g->c = false;
    g->v = flag_2;
}
