#include "helpers.h"

#define SCENE_ABILITY_LOCK 0x10u

static void force_state(Game *g, uint8_t state) {
    set_a8(g, 0x80u);
    set_ram8(g, WRAM_PLAYER_FORCED_STATE, state);
    set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0x7Fu);
}

ROUTINE(player_freeze) {
    set_ram8(g, WRAM_PLAYER_FLOOR_SNAP_OFF, 8u);
    force_state(g, 0x96u);
}

ROUTINE(player_held_by_boss) {
    set_ram8(g, WRAM_PLAYER_INVULNERABLE, 8u);
    set_ram8(g, WRAM_PLAYER_CONTACT_IMMUNE, 0u);
    player_freeze(g);
}

ROUTINE(damage_player_long) {
    damage_player(g);
}

ROUTINE(damage_player_quietly) {
    uint16_t second = g->y;
    if (ram8(g, WRAM_PLAYER_DAMAGE) != 0u) {
        set_ram8(g, 0u, ram8(g, WRAM_PLAYER_DAMAGE));
        armour_reduce_damage(g);
        set_ram8(g, WRAM_PLAYER_HEALTH, (ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) - ram8(g, 0u));
        if (ram8(g, WRAM_PLAYER_HEALTH) == 0u || (ram8(g, WRAM_PLAYER_HEALTH) & 0x80u) != 0u) {
            set_ram8(g, WRAM_PLAYER_HEALTH, 0u);
            set_ram8(g, WRAM_PLAYER_FORCED_STATE, 0x8Cu);
            set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0x7Fu);
            set_ram8(g, WRAM_PLAYER_HEALTH, ram8(g, WRAM_PLAYER_HEALTH) | 0x80u);
            g->y = (uint8_t)second;
            return;
        }
    }
    set_ram8(g, WRAM_PLAYER_HEALTH, ram8(g, WRAM_PLAYER_HEALTH) | 0x80u);
    play_sound_centred(g, 0x0Du);
    g->y = (uint8_t)second;
}

ROUTINE(damage_player_knockback_alias) {
    uint16_t second = g->y;
    set_ram8(g, WRAM_PLAYER_FORCED_STATE, 0x8Eu);
    set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0x7Fu);
    add_ram8(g, WRAM_PLAYER_INVULNERABLE, 1);
    set_ram8(g, WRAM_PLAYER_FLOOR_SNAP_OFF, 8u);
    if (ram8(g, WRAM_PLAYER_DAMAGE) != 0u) {
        set_ram8(g, 0u, ram8(g, WRAM_PLAYER_DAMAGE));
        armour_reduce_damage(g);
        set_ram8(g, WRAM_PLAYER_HEALTH, (ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) - ram8(g, 0u));
        if (ram8(g, WRAM_PLAYER_HEALTH) == 0u || (ram8(g, WRAM_PLAYER_HEALTH) & 0x80u) != 0u) {
            set_ram8(g, WRAM_PLAYER_HEALTH, 0u);
            set_ram8(g, WRAM_PLAYER_FORCED_STATE, 0x8Cu);
            set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0x7Fu);
            set_ram8(g, WRAM_PLAYER_HEALTH, ram8(g, WRAM_PLAYER_HEALTH) | 0x80u);
            g->y = (uint8_t)second;
            return;
        }
    }
    set_ram8(g, WRAM_PLAYER_HEALTH, ram8(g, WRAM_PLAYER_HEALTH) | 0x80u);
    play_sound_centred(g, 0x0Du);
    g->y = (uint8_t)second;
}

ROUTINE(damage_player_knockback) {
    uint16_t slot = g->x;
    uint16_t second = g->y;
    set_ram8(g, WRAM_PLAYER_FORCED_STATE, 0x8Eu);
    set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0x7Fu);
    add_ram8(g, WRAM_PLAYER_INVULNERABLE, 1);
    set_ram8(g, WRAM_PLAYER_FLOOR_SNAP_OFF, 8u);
    if (ram8(g, WRAM_PLAYER_DAMAGE) != 0u) {
        set_ram8(g, 0u, ram8(g, WRAM_PLAYER_DAMAGE));
        armour_reduce_damage(g);
        set_ram8(g, WRAM_PLAYER_HEALTH, (ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) - ram8(g, 0u));
        if (ram8(g, WRAM_PLAYER_HEALTH) == 0u || (ram8(g, WRAM_PLAYER_HEALTH) & 0x80u) != 0u) {
            set_ram8(g, WRAM_PLAYER_HEALTH, 0u);
            set_ram8(g, WRAM_PLAYER_FORCED_STATE, 0x8Cu);
            set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0x7Fu);
            set_ram8(g, WRAM_PLAYER_HEALTH, ram8(g, WRAM_PLAYER_HEALTH) | 0x80u);
            g->x = (uint8_t)slot;
            g->y = (uint8_t)second;
            return;
        }
    }
    set_ram8(g, WRAM_PLAYER_HEALTH, ram8(g, WRAM_PLAYER_HEALTH) | 0x80u);
    play_sound_centred(g, 0x0Du);
    g->x = (uint8_t)slot;
    g->y = (uint8_t)second;
}

ROUTINE(player_release_grab) {
    uint8_t flags = ram8(g, WRAM_PLAYER_SCENE_FLAGS);
    set_a8(g, flags);
    if (!(flags & SCENE_ABILITY_LOCK)) {
        set_ram8(g, WRAM_PLAYER_INVULNERABLE, 0u);
        force_state(g, 0x88u);
    }
}

ROUTINE(player_start_fall) {
    force_state(g, 0x88u);
}

ROUTINE(player_hold_for_scene) {
    if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x18u) {
        set_ram8(g, WRAM_PLAYER_FORCED_STATE, ram8(g, WRAM_PLAYER_FORCED_STATE) & 0x7Fu);
        g->x = (uint8_t)g->x;
        g->y = (uint8_t)g->y;
        return;
    }
    uint8_t index = 0u;
    if (ram8(g, WRAM_PLAYER_SUB_STATE) != 0x5Cu && ram8(g, WRAM_PLAYER_SUB_STATE) != 0x5Eu) {
        if ((ram8(g, WRAM_PLAYER_FORCED_STATE) & 0x80u) == 0u) {
            set_ram8(g, WRAM_PLAYER_SAVED_STATE, ram8(g, WRAM_PLAYER_SUB_STATE));
            set_ram8(g, WRAM_PLAYER_FORCED_STEP, ram8(g, WRAM_PLAYER_STEP));
            index = ram8(g, WRAM_PLAYER_FORCED_STATE);
        } else {
            set_ram8(g, WRAM_PLAYER_FORCED_STEP, 0u);
            set_ram8(g, WRAM_PLAYER_SAVED_STATE, ram8(g, WRAM_PLAYER_FORCED_STATE));
            index = ram8(g, WRAM_PLAYER_FORCED_STATE);
        }
    } else {
        set_ram8(g, WRAM_PLAYER_SAVED_STATE, 0u);
        set_ram8(g, WRAM_PLAYER_FORCED_STEP, 0u);
        index = (uint8_t)g->x;
    }
    set_ram8(g, WRAM_PLAYER_SCENE_HOLD, 1u);
    set_ram8(g, WRAM_PLAYER_FORCED_STATE, 0x98u);
    set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0x7Fu);
    g->x = index;
    g->y = (uint8_t)g->y;
}

ROUTINE(player_resume) {
    set_ram8(g, WRAM_PLAYER_FORCED_STATE, ram8(g, WRAM_PLAYER_SAVED_STATE) | 0x80u);
    uint8_t value = ram8(g, WRAM_PLAYER_FORCED_STATE) & 0x7Fu;
    if (value != 0x0Eu && value != 0x14u && value != 0x20u && value != 0x54u && value != 0x56u && (int8_t)(value - 0x54u) < 0) {
        set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0x7Fu);
    } else {
        set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) | 0x80u);
    }
    set_ram8(g, WRAM_PLAYER_SCENE_HOLD, 0u);
    set_ram8(g, WRAM_PAUSE_OFF, 0u);
    g->x = (uint8_t)g->x;
    g->y = (uint8_t)g->y;
}

ROUTINE(player_end_scene) {
    if ((ram8(g, WRAM_RIDE_ARMOUR_FLAGS) & 0x40u) == 0u) {
        set_ram8(g, WRAM_PLAYER_FORCED_STATE, 0x80u);
        set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0x7Fu);
        set_ram8(g, WRAM_PLAYER_SCENE_HOLD, 0u);
        add_ram8(g, WRAM_PAUSE_OFF, -1);
        set_ram8(g, WRAM_SCENE_RUNNING, 0u);
        g->x = (uint8_t)g->x;
        g->y = (uint8_t)g->y;
        return;
    }
    set_ram8(g, WRAM_VEHICLE_SUB_STATE, 2u);
    set_ram8(g, WRAM_VEHICLE_STEP, 0u);
    set_ram8(g, WRAM_PLAYER_SCENE_HOLD, 0u);
    add_ram8(g, WRAM_PAUSE_OFF, -1);
    set_ram8(g, WRAM_VEHICLE_INVULNERABLE, 0u);
    set_ram8(g, WRAM_SCENE_RUNNING, 0u);
    g->x = (uint8_t)g->x;
    g->y = (uint8_t)g->y;
}

ROUTINE(player_grab) {
    if (ram8(g, WRAM_PLAYER_SUB_STATE) != 0x1Cu) {
        set_ram8(g, WRAM_PLAYER_GRAB_SAVED_STATE, ram8(g, WRAM_PLAYER_SUB_STATE));
        set_ram8(g, WRAM_PLAYER_SCENE_HOLD, ram8(g, WRAM_PLAYER_SUB_STATE));
        set_ram8(g, WRAM_PLAYER_CONTACT_IMMUNE, 0u);
        set_ram8(g, WRAM_PLAYER_FORCED_STATE, 0x9Cu);
        set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0x7Fu);
    }
}

ROUTINE(player_let_go) {
    set_ram8(g, WRAM_PLAYER_FORCED_STATE, ram8(g, WRAM_PLAYER_GRAB_SAVED_STATE) | 0x80u);
    set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0x7Fu);
    set_ram8(g, WRAM_PLAYER_SCENE_HOLD, 0u);
}

ROUTINE(player_enter_door) {
    uint8_t value = 0u;
    if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
        value = ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu;
    } else {
        if ((ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0x10u) == 0u) {
            set_ram8(g, WRAM_PLAYER_FORCED_STATE, 0x9Eu);
            set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0x7Fu);
            set_ram8(g, WRAM_PLAYER_SCENE_HOLD, 0x80u);
            set_ram8(g, WRAM_PLAYER_INVULNERABLE, 0u);
            set_a8(g, 0x80u);
            g->n = true;
            return;
        }
        set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) | 0x20u);
        value = 0x20u;
    }
    set_a8(g, value);
    g->n = false;
}

ROUTINE(player_end_scene_wait) {
    if (ram8(g, WRAM_PLAYER_SUB_STATE) != 0x1Eu) {
        return;
    }
    if ((ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0x10u) != 0u) {
        set_ram8(g, WRAM_PLAYER_SHOT_CONTROL, ram8(g, WRAM_PLAYER_SHOT_CONTROL) | 0x40u);
        return;
    }
    set_ram8(g, WRAM_PLAYER_FORCED_STATE, 0x80u);
    set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0x7Fu);
    set_ram8(g, WRAM_PLAYER_SCENE_HOLD, 0u);
    set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0xDFu);
}

ROUTINE(player_start_weapon_pose) {
    set_ram8(g, WRAM_PLAYER_FORCED_STATE, 0xB8u);
    set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0x7Fu);
}

ROUTINE(force_scene_walk) {
    if ((ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0x10u) == 0u) {
        set_ram8(g, WRAM_PLAYER_FORCED_STATE, 0xBAu);
        set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0x7Fu);
        set_ram8(g, WRAM_PLAYER_SCENE_HOLD, 0x80u);
        set_ram8(g, WRAM_PLAYER_CONTACT_IMMUNE, 0u);
    }
}

ROUTINE(force_walk_to_x_off_ride) {
    set_ram8(g, WRAM_PLAYER_SCENE_HOLD, 0u);
    add_ram8(g, WRAM_PAUSE_OFF, -1);
    set_ram8(g, WRAM_VEHICLE_INVULNERABLE, 0u);
    set_ram8(g, WRAM_SCENE_RUNNING, 0u);
    set_ram16(g, 0u, g->a);
    if ((ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0x10u) == 0u) {
        if ((ram8(g, WRAM_RIDE_ARMOUR_FLAGS) & 0x40u) != 0u) {
            add_ram8(g, WRAM_VEHICLE_INVULNERABLE, 1);
            set_ram8(g, WRAM_VEHICLE_SUB_STATE, 0x26u);
            set_ram8(g, WRAM_VEHICLE_STEP, 0u);
            set_ram8(g, WRAM_VEHICLE_INVULNERABLE + 12u, ram8(g, 0u));
            set_ram8(g, WRAM_VEHICLE_INVULNERABLE + 13u, ram8(g, 1u));
            add_ram8(g, WRAM_PAUSE_OFF, 1);
            return;
        }
        set_ram8(g, WRAM_PLAYER_FORCED_STATE, 0xE6u);
        set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0x7Fu);
        set_ram8(g, WRAM_PLAYER_SCENE_HOLD, 0x80u);
        set_ram8(g, WRAM_PLAYER_CONTACT_IMMUNE, 0u);
        add_ram8(g, WRAM_SCENE_RUNNING, 1);
        set_ram8(g, WRAM_PLAYER_INVULNERABLE, 0u);
        set_ram8(g, WRAM_PLAYER_HURT_OFF, 0u);
        set_ram8(g, WRAM_PLAYER_WALK_TARGET_X, ram8(g, 0u));
        set_ram8(g, WRAM_PLAYER_WALK_TARGET_X + 1u, ram8(g, 1u));
        add_ram8(g, WRAM_PAUSE_OFF, 1);
    }
}

ROUTINE(force_walk_to_x) {
    set_ram16(g, 0u, g->a);
    if ((ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0x10u) == 0u) {
        if ((ram8(g, WRAM_RIDE_ARMOUR_FLAGS) & 0x40u) != 0u) {
            add_ram8(g, WRAM_VEHICLE_INVULNERABLE, 1);
            set_ram8(g, WRAM_VEHICLE_SUB_STATE, 0x26u);
            set_ram8(g, WRAM_VEHICLE_STEP, 0u);
            set_ram8(g, WRAM_VEHICLE_INVULNERABLE + 12u, ram8(g, 0u));
            set_ram8(g, WRAM_VEHICLE_INVULNERABLE + 13u, ram8(g, 1u));
            add_ram8(g, WRAM_PAUSE_OFF, 1);
            g->y = (uint8_t)g->y;
            return;
        }
        set_ram8(g, WRAM_PLAYER_FORCED_STATE, 0xE6u);
        set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0x7Fu);
        set_ram8(g, WRAM_PLAYER_SCENE_HOLD, 0x80u);
        set_ram8(g, WRAM_PLAYER_CONTACT_IMMUNE, 0u);
        add_ram8(g, WRAM_SCENE_RUNNING, 1);
        set_ram8(g, WRAM_PLAYER_INVULNERABLE, 0u);
        set_ram8(g, WRAM_PLAYER_HURT_OFF, 0u);
        set_ram8(g, WRAM_PLAYER_WALK_TARGET_X, ram8(g, 0u));
        set_ram8(g, WRAM_PLAYER_WALK_TARGET_X + 1u, ram8(g, 1u));
        add_ram8(g, WRAM_PAUSE_OFF, 1);
    }
    g->y = (uint8_t)g->y;
}

ROUTINE(force_shoot_pose) {
    set_ram16(g, 0u, g->a);
    if ((ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0x10u) != 0u || ram8(g, WRAM_PLAYER_LAST_TILE_SET) == 0x34u || (ram8(g, WRAM_PLAYER_FORCED_STATE) & 0x80u) != 0u || ram8(g, WRAM_PLAYER_SUB_STATE) == 0x0Cu || ram8(g, WRAM_PLAYER_SUB_STATE) == 0x0Eu) {
        g->y = (uint8_t)g->y;
        g->c = true;
        return;
    }
    set_ram8(g, WRAM_PLAYER_FORCED_STATE, 0xECu);
    g->y = (uint8_t)g->y;
    g->c = false;
}

ROUTINE(force_teleport_out) {
    force_state(g, 0xB4u);
}

ROUTINE(force_new_power) {
    force_state(g, 0xC0u);
}

ROUTINE(force_flame_dash) {
    force_state(g, 0xDCu);
    set_ram8(g, WRAM_PLAYER_INVULNERABLE, 0x80u);
}

ROUTINE(force_flame_air_dash) {
    force_state(g, 0xDEu);
    set_ram8(g, WRAM_PLAYER_INVULNERABLE, 0x80u);
}
