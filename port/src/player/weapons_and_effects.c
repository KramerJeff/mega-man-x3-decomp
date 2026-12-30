#include "helpers.h"
#include "player/common.h"

#define FIRST_WEAPON 0x02u
#define LAST_WEAPON 0x14u
#define WEAPON_OWNED 0x40u
#define PAD_SHOULDERS 0x30u
#define PAD_LEFT_SHOULDER 0x20u
#define PAD_RIGHT_SHOULDER 0x10u
#define SPLASH_ON_BODY 0x10u
#define HEAD_SPLASH 0x14u
#define WATERFALL_TILE 0x31u
#define IN_WATERFALL 0x01u
#define WAS_IN_WATERFALL 0x02u
#define DRAW_LAYER 0x11u
#define SPLASH_EFFECT 0x0Cu
#define SOUND_SPLASH 0x14u
#define WATER_TILE_SURFACE 0x0Eu
#define QUICKSAND_TILE 0x11u

static uint16_t signed_byte(uint8_t value) {
    return (uint16_t)(value | (value >= 0x80u ? 0xFF00u : 0u));
}

static void put_at_player(Game *g) {
    set_field16(g, g->x, OBJ_X, obj16(g, PLAYER_X));
    set_field16(g, g->x, OBJ_Y, obj16(g, PLAYER_Y));
}

static void narrow_indexes(Game *g) {
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

static bool new_effect(Game *g, uint8_t type, uint8_t kind) {
    find_effect_slot(g);
    if (!g->z) {
        return false;
    }
    activate_slot(g);
    set_field8(g, g->x, OBJ_TYPE, type);
    set_field8(g, g->x, OBJ_PARAM, kind);
    return true;
}

static bool blocks_switch(Game *g, uint8_t value) {
    set_a8(g, value);
    return value != 0u;
}

static bool may_not_switch(Game *g) {
    if (blocks_switch(g, obj8(g, PLAYER_CHARACTER)) || blocks_switch(g, ram8(g, WRAM_STAGE_END))
        || blocks_switch(g, obj8(g, PLAYER_SCENE_HOLD)) || blocks_switch(g, obj8(g, PLAYER_SHOT_COUNT))
        || blocks_switch(g, obj8(g, PLAYER_SHOT_TRAIL_COUNT))) {
        return true;
    }
    set_a8(g, obj8(g, PLAYER_SHOT_FLAGS) >> 1);
    if ((obj8(g, PLAYER_SHOT_FLAGS) & 1u) != 0u || blocks_switch(g, ram8(g, WRAM_WEAPON_SWITCH_OFF))) {
        return true;
    }
    uint8_t state = obj8(g, PLAYER_SUB_STATE);
    set_a8(g, state);
    return state == 0x18u || state == 0x42u;
}

static bool weapon_owned(Game *g) {
    return (ram8(g, WRAM_SUB_TANKS + 3u + obj8(g, PLAYER_WEAPON)) & WEAPON_OWNED) != 0u;
}

static bool pick_previous_weapon(Game *g) {
    do {
        uint8_t weapon = obj8(g, PLAYER_WEAPON);
        if (weapon == FIRST_WEAPON) {
            return false;
        }
        set_obj8(g, PLAYER_WEAPON, weapon == 0u ? LAST_WEAPON : weapon - 2u);
    } while (!weapon_owned(g));
    return true;
}

static bool pick_next_weapon(Game *g) {
    do {
        if (obj8(g, PLAYER_WEAPON) == LAST_WEAPON) {
            return false;
        }
        add_obj8(g, PLAYER_WEAPON, 2);
    } while (!weapon_owned(g));
    return true;
}

static void put_weapon_away(Game *g) {
    drop_hyper_charge(g);
    set_obj8(g, PLAYER_WEAPON, 0u);
    set_ram8(g, WRAM_WEAPON_BAR_STATE, 4u);
}

static void show_picked_weapon(Game *g) {
    set_obj8(g, PLAYER_ATTR, 2u);
    if (obj8(g, PLAYER_FIRST_SHOT_READY) == 0u) {
        charge_sound_off(g);
        set_obj8(g, PLAYER_CHARGE_FLASH_LEVEL, 0u);
        set_obj8(g, PLAYER_CHARGE_FLASH_TIMER, 0u);
        set_obj8(g, PLAYER_SECOND_SHOT_READY, 0u);
        set_obj8(g, PLAYER_SABRE_READY, 0u);
    }
    set_ram8(g, WRAM_WEAPON_BAR_STATE, 0u);
    g->y = (uint8_t)(obj8(g, PLAYER_WEAPON) + 0x3Eu);
    queue_uploads_long(g);
    add_ram8(g, WRAM_VRAM_QUEUE_LOAD, 32);
}

static void ready_weapon(Game *g) {
    fit_charge_to_weapon(g);
    set_obj8(g, PLAYER_SHOT_LIMIT, rom8(g, APPLY_MENU_WEAPON_PLAYER_SHOT_LIMIT + (obj8(g, PLAYER_WEAPON) >> 1)));
    g->x = 0x0030u;
    g->y = (uint8_t)(obj8(g, PLAYER_WEAPON) + 0x40u);
    load_palette_set_at(g);
    load_weapon_palette(g);
    set_ram8(g, WRAM_PALETTE_DIRTY, 0u);
    add_ram8(g, WRAM_SPRITE_PALETTE_DIRTY, 1);
    set_ram8(g, WRAM_SHOT_BUFFERS_USED, 0u);
}

static void change_weapon(Game *g, bool (*pick)(Game *)) {
    drop_hyper_charge(g);
    if (pick(g)) {
        show_picked_weapon(g);
    } else {
        put_weapon_away(g);
    }
    ready_weapon(g);
}

ROUTINE(switch_weapon) {
    if (obj8(g, PLAYER_WEAPON_WAIT) != 0u) {
        set_a8(g, obj8(g, PLAYER_WEAPON_WAIT));
        add_obj8(g, PLAYER_WEAPON_WAIT, -1);
        return;
    }
    if (may_not_switch(g)) {
        return;
    }
    uint8_t buttons = obj8(g, PLAYER_PAD_PRESSED);
    if ((buttons & PAD_SHOULDERS) != 0u && (obj8(g, PLAYER_PAD_HELD) & PAD_SHOULDERS) == PAD_SHOULDERS) {
        put_weapon_away(g);
        ready_weapon(g);
    } else if ((buttons & PAD_LEFT_SHOULDER) != 0u) {
        change_weapon(g, pick_previous_weapon);
    } else if ((buttons & PAD_RIGHT_SHOULDER) != 0u) {
        change_weapon(g, pick_next_weapon);
    } else {
        set_a8(g, buttons);
    }
}

ROUTINE(drop_hyper_charge_long) {
    uint16_t own_page = g->dp;
    g->dp = 0x09D8u;
    drop_hyper_charge(g);
    g->dp = own_page;
}

ROUTINE(drop_hyper_charge) {
    if (obj8(g, PLAYER_WEAPON) == 0x12u) {
        set_obj8(g, PLAYER_HYPER_STEP, 0u);
        set_obj8(g, PLAYER_SHOT_CONTROL, obj8(g, PLAYER_SHOT_CONTROL) & 0x79u);
        set_obj8(g, PLAYER_FIRST_SHOT_READY, 0u);
        set_obj8(g, PLAYER_SECOND_SHOT_READY, 0u);
        set_obj8(g, PLAYER_SABRE_READY, 0u);
        set_obj8(g, PLAYER_CHARGE_STATE, 0u);
        set_obj8(g, PLAYER_CHARGE_FLASH_LEVEL, 0u);
        set_obj8(g, PLAYER_CHARGE_FLASH_TIMER, 0u);
        set_obj8(g, PLAYER_CHARGE_TIME, 0u);
        charge_sound_off(g);
    }
}

ROUTINE(fit_charge_to_weapon) {
    if (obj8(g, PLAYER_WEAPON) == 0u) {
        if (obj8(g, PLAYER_CHARGE_TIME) >= 0xC9u) {
            set_obj8(g, PLAYER_CHARGE_TIME, 0xC9u);
            if ((ram8(g, WRAM_PROGRESS_FLAGS) & 0x80u) != 0u) {
                set_obj8(g, PLAYER_CHARGE_FLASH_STEP, 8u);
                set_obj8(g, PLAYER_SABRE_READY, 2u);
            } else if ((ram8(g, WRAM_ARMOUR) & 2u) != 0u) {
                set_obj8(g, PLAYER_CHARGE_FLASH_STEP, 4u);
            }
        }
    } else if (obj8(g, PLAYER_WEAPON) == 0x12u) {
        set_obj8(g, PLAYER_CHARGE_STATE, 0u);
        set_obj8(g, PLAYER_CHARGE_FLASH_LEVEL, 0u);
        set_obj8(g, PLAYER_CHARGE_FLASH_TIMER, 0u);
        set_obj8(g, PLAYER_CHARGE_FLASH_STEP, 0u);
    } else {
        set_obj8(g, PLAYER_SABRE_READY, 0u);
        set_obj8(g, PLAYER_CHARGE_FLASH_STEP, 0x0Cu);
    }
}

ROUTINE(check_low_health) {
    if ((ram8(g, WRAM_MAX_HEALTH) >> 2) >= obj8(g, PLAYER_HEALTH)) {
        set_obj8(g, PLAYER_LOW_HEALTH_POSE, 0x25u);
        g->c = (ram8(g, WRAM_MAX_HEALTH) >> 2) >= obj8(g, PLAYER_HEALTH);
        return;
    }
    bool flag_3 = false;
    if (obj8(g, PLAYER_LOW_HEALTH_POSE) == 0u) {
        flag_3 = (ram8(g, WRAM_MAX_HEALTH) >> 2) >= obj8(g, PLAYER_HEALTH);
    } else {
        bool flag = false;
        bool flag_2 = false;
        if (obj8(g, PLAYER_SUB_STATE) != 0u) {
            if (obj8(g, PLAYER_SUB_STATE) != 0x18u) {
                flag_2 = obj8(g, PLAYER_SUB_STATE) >= 0x18u;
            } else if (obj8(g, PLAYER_SAVED_STATE) != 0u) {
                flag_2 = obj8(g, PLAYER_SUB_STATE) >= 0x18u;
            } else {
                flag = obj8(g, PLAYER_SUB_STATE) >= 0x18u;
                set_obj8(g, PLAYER_STEP, 0u);
                flag_2 = flag;
            }
            set_obj8(g, PLAYER_LOW_HEALTH_POSE, 0u);
            flag_3 = flag_2;
            g->c = flag_3;
            return;
        }
        flag = (ram8(g, WRAM_MAX_HEALTH) >> 2) >= obj8(g, PLAYER_HEALTH);
        set_obj8(g, PLAYER_STEP, 0u);
        flag_2 = flag;
        set_obj8(g, PLAYER_LOW_HEALTH_POSE, 0u);
        flag_3 = flag_2;
    }
    g->c = flag_3;
}

ROUTINE(spawn_weapon_aura) {
    g->y = 0x0016u;
    queue_uploads_long(g);
    uint16_t second = g->y;
    find_effect_slot(g);
    uint16_t value = 0u;
    if (!g->z) {
        value = g->a;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x10u);
        set_near8(g, g->x + OBJ_PARAM, 0x22u);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, PLAYER_ATTR) & 0x70u);
        set_ram8(g, 0x1839Bu, 0x30u);
        set_ram8(g, 0x1829Bu, 0x10u);
        set_near16(g, g->x + OBJ_X, obj16(g, PLAYER_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, PLAYER_Y));
        value = near16(g, g->x + OBJ_Y);
    }
    g->a = value;
    g->x = (uint8_t)g->x;
    g->y = (uint8_t)second;
}

ROUTINE(set_water_gravity) {
    g->x = 0x40u;
    compare_water_level(g);
    if (g->z) {
        return;
    }
    if (!g->c) {
        g->x = 0x20u;
    }
    set_obj8(g, PLAYER_Y_ACCEL, (uint8_t)g->x);
}

ROUTINE(compare_water_level) {
    bool flag = false;
    bool flag_2 = false;
    if (ram16(g, WRAM_WATER_LEVEL) == 0u) {
        flag = g->c;
        flag_2 = ram16(g, WRAM_WATER_LEVEL) == 0u;
    } else {
        flag = ram16(g, WRAM_WATER_LEVEL) >= obj16(g, PLAYER_Y);
        flag_2 = ram16(g, WRAM_WATER_LEVEL) == obj16(g, PLAYER_Y);
    }
    g->a = ram16(g, WRAM_WATER_LEVEL);
    g->c = flag;
    g->z = flag_2;
}

ROUTINE(check_water_line) {
    uint16_t second = g->y;
    if (ram16(g, WRAM_WATER_LEVEL) != 0u) {
        uint8_t value = 0u;
        if (ram16(g, WRAM_WATER_LEVEL) >= obj16(g, PLAYER_Y)) {
            if (ram16(g, WRAM_WATER_LEVEL) >= obj16(g, PLAYER_LAST_Y)) {
                return;
            }
            value = 1u;
        } else {
            if (ram16(g, WRAM_WATER_LEVEL) < obj16(g, PLAYER_LAST_Y)) {
                return;
            }
            set_obj8(g, PLAYER_DRIP_TIMER, 0x20u);
            value = 0u;
        }
        set_ram8(g, 0u, value);
        find_effect_slot(g);
        uint16_t slot = g->x;
        if (g->z) {
            play_sound_centred(g, 0x14u);
            set_near8(g, slot, near8(g, slot) + 1u);
            set_near8(g, slot + OBJ_TYPE, 0x0Cu);
            set_near8(g, slot + OBJ_PARAM, ram8(g, 0u));
            set_near16(g, slot + OBJ_X, obj16(g, PLAYER_X));
            set_near16(g, slot + OBJ_Y, ram16(g, WRAM_WATER_LEVEL));
        }
        g->x = (uint8_t)slot;
        g->y = (uint8_t)second;
    }
}

static void splash_on_entering(Game *g) {
    uint16_t fall;
    find_effect_slot(g);
    if (!g->z) {
        return;
    }
    play_sound_centred(g, SOUND_SPLASH);
    activate_slot(g);
    set_field8(g, g->x, OBJ_TYPE, SPLASH_EFFECT);
    g->y = 1u;
    fall = (uint16_t)(obj16(g, PLAYER_Y) - obj16(g, PLAYER_LAST_Y));
    if (fall == 0u || (fall & 0x8000u) == 0u) {
        set_obj8(g, PLAYER_DRIP_TIMER, 0x20u);
        g->y = 0u;
    }
    set_field8(g, g->x, OBJ_PARAM, (uint8_t)g->y);
    set_field16(g, g->x, OBJ_X, obj16(g, PLAYER_X));
    set_field16(g, g->x, OBJ_Y, (uint16_t)((obj8(g, PLAYER_PROBE_Y) + obj16(g, PLAYER_Y)) & 0xFFF0u));
}

static uint8_t probe_at(Game *g, uint8_t across, uint8_t down) {
    set_obj8(g, PLAYER_PROBE_X, across);
    set_obj8(g, PLAYER_PROBE_Y, down);
    player_probe(g);
    return (uint8_t)g->a;
}

ROUTINE(check_water_tile) {
    set_obj8(g, PLAYER_WATER_HISTORY, (uint8_t)(obj8(g, PLAYER_WATER_HISTORY) << 1));
    if (probe_at(g, 0u, 8u) == WATER_TILE_SURFACE && obj8(g, PLAYER_HEALTH) != 0u) {
        set_bits(g, PLAYER_WATER_HISTORY, 1u);
        if ((obj8(g, PLAYER_WATER_HISTORY) & 2u) == 0u) {
            splash_on_entering(g);
        }
    }
    narrow_indexes(g);
}

ROUTINE(splash_at_feet) {
    set_obj8(g, PLAYER_SHALLOW_HISTORY, obj8(g, PLAYER_SHALLOW_HISTORY) << 1);
    set_obj8(g, PLAYER_PROBE_X, 0u);
    set_obj8(g, PLAYER_PROBE_Y, 8u);
    player_probe(g);
    uint16_t second = g->y;
    if ((uint8_t)g->a == 0x30u && obj8(g, PLAYER_HEALTH) != 0u) {
        set_obj8(g, PLAYER_SHALLOW_HISTORY, obj8(g, PLAYER_SHALLOW_HISTORY) | 1u);
        if ((obj8(g, PLAYER_SHALLOW_HISTORY) & 2u) == 0u) {
            find_effect_slot(g);
            if (g->z) {
                set_near8(g, g->x, near8(g, g->x) + 1u);
                set_near8(g, g->x + OBJ_TYPE, 0x10u);
                set_near8(g, g->x + OBJ_PARAM, 0x12u);
                set_near8(g, g->x + OBJ_ATTR, obj8(g, PLAYER_ATTR) & 0x30u);
                set_near16(g, g->x + OBJ_X, obj16(g, PLAYER_X));
                set_near16(g, g->x + OBJ_Y, ((obj8(g, PLAYER_PROBE_Y) + obj16(g, PLAYER_Y)) & 0xFFF0u) + 8u);
                play_sound_centred(g, 0x14u);
            }
            g->y = (uint8_t)second;
            return;
        }
    }
    g->y = (uint8_t)g->y;
}

static void spawn_head_splash(Game *g) {
    if (!new_effect(g, SPLASH_ON_BODY, HEAD_SPLASH)) {
        return;
    }
    uint16_t slot = g->x;
    uint16_t left = obj16(g, PLAYER_X) & 0xFFF0u;
    bool left_wet = (obj8(g, PLAYER_WATERFALL_HISTORY) & IN_WATERFALL) != 0u;
    set_field8(g, slot, OBJ_ATTR, obj8(g, PLAYER_ATTR) & 0x30u);
    set_field16(g, slot, OBJ_X, left);
    set_field16(g, slot, OBJ_Y, obj16(g, PLAYER_Y) - 8u);
    bool right_wet = probe_at(g, (obj8(g, PLAYER_X) & 7u) + 8u, obj8(g, PLAYER_PROBE_Y)) == WATERFALL_TILE;
    if (right_wet) {
        set_field8(g, slot, OBJ_ATTR, field8(g, slot, OBJ_ATTR) | 0x40u);
    }
    if (left_wet != right_wet) {
        set_field16(g, slot, OBJ_X, left + 0x10u);
    }
    play_sound_centred(g, SOUND_SPLASH);
}

ROUTINE(splash_on_head) {
    set_obj8(g, PLAYER_WATERFALL_HISTORY, obj8(g, PLAYER_WATERFALL_HISTORY) << 1);
    bool wet = probe_at(g, 0u, 0xF8u) == WATERFALL_TILE;
    if (obj8(g, PLAYER_HEALTH) == 0u) {
        return;
    }
    if (wet) {
        set_bits(g, PLAYER_WATERFALL_HISTORY, IN_WATERFALL);
    }
    bool was_wet = (obj8(g, PLAYER_WATERFALL_HISTORY) & WAS_IN_WATERFALL) != 0u;
    if (wet != was_wet) {
        spawn_head_splash(g);
    }
}

static void spawn_drop(Game *g) {
    set_field8(g, g->x, OBJ_TYPE, SPLASH_EFFECT);
    set_field8(g, g->x, OBJ_PARAM, 2u);
    random(g);
    set_field16(g, g->x, OBJ_X, (uint16_t)((g->a & 0x0Fu) + obj16(g, PLAYER_X) - 8u));
    random(g);
    set_field16(g, g->x, OBJ_Y, (uint16_t)((g->a & 0x07u) + obj16(g, PLAYER_Y) + 8u));
}

ROUTINE(spawn_drips) {
    uint8_t timer = obj8(g, PLAYER_DRIP_TIMER);
    if (timer != 0u) {
        timer--;
        set_obj8(g, PLAYER_DRIP_TIMER, timer);
        if ((timer & 3u) == 0u) {
            for (g->y = 3u; g->y != 0u; g->y--) {
                find_effect_slot(g);
                if (!g->z) {
                    break;
                }
                activate_slot(g);
                spawn_drop(g);
            }
        }
    }
    narrow_indexes(g);
}

ROUTINE(spawn_breath) {
    uint8_t wet = obj8(g, PLAYER_UNDERWATER);
    set_a8(g, wet);
    if (wet != 0u) {
        uint8_t health = obj8(g, PLAYER_HEALTH);
        set_a8(g, health);
        if (health != 0u) {
            uint8_t timer = (uint8_t)(obj8(g, PLAYER_BUBBLE_TIMER) + 1u);
            set_obj8(g, PLAYER_BUBBLE_TIMER, timer);
            set_a8(g, timer);
            if (timer >= 0x3Cu) {
                find_effect_slot(g);
                if (g->z) {
                    uint32_t across;
                    uint16_t height;
                    activate_slot(g);
                    set_field8(g, g->x, OBJ_TYPE, SPLASH_EFFECT);
                    set_field8(g, g->x, OBJ_PARAM, 3u);
                    across = (uint32_t)(facing_right(g) ? 0x0007u : 0xFFF9u) + obj16(g, PLAYER_X);
                    set_field16(g, g->x, OBJ_X, (uint16_t)across);
                    height = (uint16_t)(obj16(g, PLAYER_Y) + 0xFFFAu + (across >> 16));
                    set_field16(g, g->x, OBJ_Y, height);
                    set_a8(g, (uint8_t)height);
                }
                set_obj8(g, PLAYER_BUBBLE_TIMER, 0u);
            }
        }
    }
    narrow_indexes(g);
}

ROUTINE(spawn_dash_dust) {
    uint16_t x = 0u;
    uint16_t slot = g->x;
    uint16_t second_2 = g->y;
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if ((obj8(g, PLAYER_UNDERWATER) & 1u) != 0u) {
        value = high_byte(g->a);
        value_2 = obj8(g, PLAYER_UNDERWATER);
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    } else if ((obj8(g, PLAYER_SHALLOW_HISTORY) & 1u) != 0u) {
        value = high_byte(g->a);
        value_2 = obj8(g, PLAYER_SHALLOW_HISTORY);
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    } else if (obj8(g, PLAYER_DUST_COUNT) >= 6u) {
        value = high_byte(g->a);
        value_2 = obj8(g, PLAYER_DUST_COUNT);
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    } else if ((ram8(g, WRAM_FRAME_COUNTER) & 3u) != 0u) {
        value = high_byte(g->a);
        value_2 = ram8(g, WRAM_FRAME_COUNTER);
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    } else {
        g->c = obj8(g, PLAYER_DUST_COUNT) >= 6u;
        compare_water_level(g);
        if (!g->z && !g->c) {
            value = high_byte(g->a);
            value_2 = (uint8_t)g->a;
            index = slot;
            index_2 = second_2;
        } else {
            check_dust_floor(g);
            uint16_t second = g->y;
            if (g->z) {
                value = high_byte(g->a);
                value_2 = (uint8_t)g->a;
                index = slot;
                index_2 = (uint8_t)g->y;
            } else {
                find_effect_slot(g);
                if (!g->z) {
                    value = high_byte(g->a);
                    value_2 = (uint8_t)g->a;
                    index = (uint8_t)g->x;
                    index_2 = second;
                } else {
                    add_obj8(g, PLAYER_DUST_COUNT, 1);
                    set_near8(g, g->x, near8(g, g->x) + 1u);
                    set_near8(g, g->x + OBJ_TYPE, 0x31u);
                    set_near8(g, g->x + OBJ_PARAM, 0u);
                    set_near8(g, g->x + OBJ_ATTR, obj8(g, PLAYER_ATTR));
                    set_near16(g, g->x + OBJ_Y, obj16(g, PLAYER_Y) + 0x000Fu);
                    x = obj16(g, PLAYER_X);
                    set_near16(g, g->x + OBJ_X, x);
                    value = high_byte(x);
                    value_2 = x;
                    index = (uint8_t)g->x;
                    index_2 = second;
                }
            }
        }
    }
    g->a = (value << 8) | value_2;
    g->x = index;
    g->y = index_2;
}

ROUTINE(check_dust_floor) {
    set_obj8(g, PLAYER_PROBE_X, 0u);
    set_obj8(g, PLAYER_PROBE_Y, 0x22u);
    probe_terrain_long(g);
    g->z = (uint8_t)g->a == QUICKSAND_TILE;
    if (!g->z) {
        set_obj8(g, PLAYER_PROBE_Y, 0x10u);
        probe_terrain_long(g);
        g->z = (uint8_t)g->a == QUICKSAND_TILE;
    }
}

ROUTINE(spawn_player_state_flash) {
    uint8_t character = obj8(g, PLAYER_CHARACTER);
    uint8_t index = 0u;
    if (character != 0u) {
        index = (uint8_t)g->x;
    } else {
        set_ram8(g, 0u, (uint8_t)g->a);
        find_effect_slot(g);
        if (!g->z) {
            index = (uint8_t)g->x;
        } else {
            set_near8(g, g->x, near8(g, g->x) + 1u);
            set_near8(g, g->x + OBJ_TYPE, 0x0Bu);
            set_near8(g, g->x + OBJ_ATTR, obj8(g, PLAYER_LOOK) | obj8(g, PLAYER_FACING));
            set_near8(g, g->x + OBJ_PARAM, ram8(g, 0u));
            index = (uint8_t)g->x;
        }
    }
    g->x = index;
    g->y = character;
}

ROUTINE(fade_palette_white) {
    uint16_t index = 0x01FEu;
    uint16_t value = 0u;
    uint16_t value_2 = 0u;
    uint16_t value_3 = 0u;
    uint16_t value_4 = 0u;
    do {
        set_ram16(g, 0u, ram16(g, WRAM_PALETTE + index));
        set_ram16(g, 2u, 0u);
        uint8_t value_5 = ram8(g, WRAM_PALETTE + index) & 0x1Fu;
        if (value_5 == 0x1Fu) {
            value = value_5;
        } else {
            value_4 = value_5 + 1u;
            value = value_4;
        }
        set_ram16(g, 2u, value);
        if ((ram16(g, 0u) & 0x03E0u) == 0x03E0u) {
            value_2 = ram16(g, 0u) & 0x03E0u;
        } else {
            value_2 = (ram16(g, 0u) & 0x03E0u) + 0x0020u;
        }
        set_ram16(g, 2u, ram16(g, 2u) | value_2);
        if ((ram16(g, 0u) & 0x7C00u) == 0x7C00u) {
            value_3 = ram16(g, 0u) & 0x7C00u;
        } else {
            value_3 = (ram16(g, 0u) & 0x7C00u) + 0x0400u;
        }
        set_ram16(g, 2u, ram16(g, 2u) | value_3);
        set_ram16(g, WRAM_PALETTE + index, ram16(g, 2u));
        index = index - 2u;
    } while ((index & 0x8000u) == 0u);
    add_ram8(g, WRAM_PALETTE_DIRTY, 1);
    g->a = ram16(g, 2u);
    g->x = (uint8_t)index;
    g->y = (uint8_t)g->y;
}

ROUTINE(set_palette_1) {
    set_obj8(g, DRAW_LAYER, 2u);
}

static uint8_t box_byte(Game *g, uint16_t box, uint16_t at) {
    return mem8(g, 0x060000u + (uint16_t)(box + at));
}

ROUTINE(probe_spikes_ahead) {
    uint16_t box = obj16(g, PLAYER_HITBOX);
    uint8_t reach = (uint8_t)(box_byte(g, box, 7u) + 8u);
    if ((obj8(g, PLAYER_NEXT_FACING) & FACING_RIGHT) == 0u) {
        reach = (uint8_t)(0u - reach);
    }
    set_obj8(g, PLAYER_PROBE_X, (uint8_t)(reach + box_byte(g, box, 5u)));
    set_obj8(g, PLAYER_PROBE_Y, (uint8_t)(box_byte(g, box, 6u) + box_byte(g, box, 8u) - box_byte(g, box, 9u)));
    g->x = box;
    player_probe(g);
    narrow_indexes(g);
}

ROUTINE(apply_push_speed) {
    set_ram16(g, 0u, 0u);
    if ((obj16(g, PLAYER_PUSH_X_SPEED) & 0x8000u) != 0u) {
        add_ram16(g, 0u, -1);
    }
    uint16_t x_sub = obj16(g, PLAYER_X_SUB);
    set_obj16(g, PLAYER_X_SUB, obj16(g, PLAYER_PUSH_X_SPEED) + x_sub);
    uint8_t value = (obj8(g, PLAYER_X + 1u) + ram8(g, 0u)) + (((uint32_t)obj16(g, PLAYER_PUSH_X_SPEED) + x_sub > 0xFFFFu) ? 1u : 0u);
    set_obj8(g, PLAYER_X + 1u, value);
    g->a = (high_byte(obj16(g, PLAYER_X_SUB)) << 8) | value;
}

ROUTINE(check_up_dash_held) {
    if ((obj8(g, PLAYER_SHOT_FLAGS) & 0x40u) == 0u) {
        g->z = (obj8(g, PLAYER_PAD_HELD + 1u) & 8u) == 0u;
        return;
    }
    uint8_t value = 0u;
    if ((obj8(g, PLAYER_FACING) & 0x40u) != 0u) {
        value = 2u;
    } else {
        value = 1u;
    }
    if ((obj8(g, PLAYER_PAD_HELD + 1u) & value) != 0u) {
        g->z = true;
        return;
    }
    g->z = (obj8(g, PLAYER_PAD_HELD) & 0x80u) == 0u;
}

ROUTINE(check_dash_held) {
    if ((obj8(g, PLAYER_SHOT_FLAGS) & 0x40u) == 0u) {
        uint8_t value = 0u;
        if ((obj8(g, PLAYER_FACING) & 0x40u) != 0u) {
            value = 1u;
        } else {
            value = 2u;
        }
        g->z = (obj8(g, PLAYER_PAD_HELD + 1u) & value) == 0u;
        return;
    }
    uint8_t value_2 = 0u;
    if ((obj8(g, PLAYER_FACING) & 0x40u) != 0u) {
        value_2 = 2u;
    } else {
        value_2 = 1u;
    }
    if ((obj8(g, PLAYER_PAD_HELD + 1u) & value_2) != 0u) {
        g->z = true;
        return;
    }
    g->z = (obj8(g, PLAYER_PAD_HELD) & 0x80u) == 0u;
}

ROUTINE(player_collide_long) {
    player_collide(g);
}

ROUTINE(player_collide) {
    uint16_t own_page = g->dp;
    g->dp = 0x09D8u;
    uint8_t index = 0u;
    if (obj8(g, PLAYER_TERRAIN_OFF) != 0u) {
        index = (uint8_t)g->y;
    } else {
        collide_terrain(g);
        if (((uint16_t)((obj16(g, PLAYER_Y) + 0x0010u) - ram16(g, WRAM_CAMERA_MIN_Y)) & 0x8000u) != 0u) {
            add_obj16(g, PLAYER_Y, 16);
        }
        index = (uint8_t)g->y;
    }
    g->dp = own_page;
    g->y = index;
}

ROUTINE(player_probe) {
    if (obj8(g, PLAYER_SHOT_FLAGS) & 0x10u) {
        set_a8(g, 0u);
        g->z = true;
        return;
    }
    probe_terrain_long(g);
}

ROUTINE(spawn_wall_kick_spark) {
    if (new_effect(g, 0x10u, 0x0Eu)) {
        uint16_t side = facing_right(g) ? 0x000Eu : 0xFFF2u;
        set_field8(g, g->x, OBJ_ATTR, (uint8_t)((obj8(g, PLAYER_ATTR) & 0xF1u) | 0x04u));
        set_field16(g, g->x, OBJ_X, (uint16_t)(side + obj16(g, PLAYER_X)));
        g->y = obj8(g, PLAYER_WALL_KICK_KIND);
        set_field16(g, g->x, OBJ_Y,
                    (uint16_t)(signed_byte(rom8(g, SPAWN_WALL_KICK_SPARK_DATA + g->y)) + obj16(g, PLAYER_Y)));
    }
    narrow_indexes(g);
}

ROUTINE(set_standing_hitbox) {
    uint16_t value = 0u;
    if (obj8(g, PLAYER_CHARACTER) == 0u) {
        value = (uint16_t)RIDE_ARMOUR_DISMOUNT_PLAYER_PLAYER_HITBOX;
    } else {
        value = (uint16_t)X_CAPTURED_SWITCH_TO_ZERO_PLAYER_HITBOX;
    }
    set_obj16(g, PLAYER_HITBOX, value);
    g->a = value;
    g->y = obj8(g, PLAYER_CHARACTER);
}

ROUTINE(set_dash_hitbox) {
    uint16_t value = 0u;
    if (obj8(g, PLAYER_CHARACTER) == 0u) {
        value = (uint16_t)SET_DASH_HITBOX_HITBOX;
    } else {
        value = (uint16_t)SET_DASH_HITBOX_DATA;
    }
    set_obj16(g, PLAYER_HITBOX, value);
    g->a = value;
    g->y = obj8(g, PLAYER_CHARACTER);
}

ROUTINE(spawn_hurt_flash) {
    find_effect_slot(g);
    if (g->z) {
        set_field8(g, g->x, OBJ_ACTIVE, (uint8_t)(field8(g, g->x, OBJ_ACTIVE) - 1u));
        set_field8(g, g->x, OBJ_TYPE, 0x10u);
        set_field8(g, g->x, OBJ_PARAM, 0x11u);
        set_field8(g, g->x, OBJ_ATTR, obj8(g, PLAYER_ATTR));
        put_at_player(g);
    }
    narrow_indexes(g);
}

ROUTINE(spawn_hyper_charge_aura) {
    uint16_t second = g->y;
    set_ram8(g, 0u, 0u);
    find_shot_effect_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) - 1u);
        set_near8(g, g->x + OBJ_TYPE, 7u);
        set_near8(g, g->x + OBJ_PARAM, ram8(g, 0u));
    }
    g->y = (uint8_t)second;
}

ROUTINE(spawn_heal_glow) {
    uint16_t second = g->y;
    set_ram8(g, 0u, 1u);
    find_shot_effect_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) - 1u);
        set_near8(g, g->x + OBJ_TYPE, 7u);
        set_near8(g, g->x + OBJ_PARAM, ram8(g, 0u));
    }
    g->y = (uint8_t)second;
}

ROUTINE(load_palette_of_weapon_long) {
    set_ram8(g, 4u, (uint8_t)g->a);
    load_palette_of_weapon(g);
}

ROUTINE(load_weapon_palette_long) {
    load_weapon_palette(g);
}

ROUTINE(load_weapon_palette) {
    set_ram8(g, 4u, ram8(g, WRAM_PLAYER_WEAPON));
    load_palette_of_weapon(g);
}

ROUTINE(load_palette_of_weapon) {
    bool carry = g->c;
    bool flag = false;
    uint16_t index = 0u;
    uint16_t index_2 = 0u;
    if (ram8(g, WRAM_PLAYER_CHARACTER) == 0u) {
        g->a = ram8(g, 4u) + 0x0100u;
        g->y = g->a;
        load_palette_set(g);
        if (ram8(g, 4u) != 0u && ram8(g, 4u) != 0x12u) {
            flag = ram8(g, 4u) >= 0x12u;
            index = g->x;
            index_2 = g->y;
        } else {
            uint8_t value = ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS) & 0xF0u;
            if (value != 0xF0u) {
                flag = value >= 0xF0u;
                index = g->x;
                index_2 = g->y;
            } else {
                g->y = 0x01B8u;
                load_palette_set(g);
                flag = value >= 0xF0u;
                index = g->x;
                index_2 = g->y;
            }
        }
    } else {
        g->y = 0x00D0u;
        load_palette_set(g);
        flag = carry;
        index = g->x;
        index_2 = g->y;
    }
    set_ram8(g, WRAM_PALETTE_DIRTY, 0u);
    add_ram8(g, WRAM_SPRITE_PALETTE_DIRTY, 1);
    g->x = (uint8_t)index;
    g->y = (uint8_t)index_2;
    g->c = flag;
}

ROUTINE(check_ladder) {
    if (obj8(g, PLAYER_CHARACTER) == 0u) {
        set_obj8(g, PLAYER_PROBE_Y, 0u);
    } else {
        set_obj8(g, PLAYER_PROBE_Y, 4u);
    }
    set_obj8(g, PLAYER_PROBE_X, 0u);
    player_probe(g);
    bool flag = false;
    uint8_t index = 0u;
    if ((uint8_t)g->a == 0x12u) {
        index = (uint8_t)g->y;
        flag = (uint8_t)g->a == 0x12u;
    } else {
        set_obj8(g, PLAYER_PROBE_X, 8u);
        player_probe(g);
        if ((uint8_t)g->a == 0x12u) {
            index = (uint8_t)g->y;
            flag = (uint8_t)g->a == 0x12u;
        } else {
            set_obj8(g, PLAYER_PROBE_X, 0xF8u);
            player_probe(g);
            index = (uint8_t)g->y;
            flag = (uint8_t)g->a == 0x12u;
        }
    }
    set_obj8(g, PLAYER_LADDER_OFFSET, obj8(g, PLAYER_PROBE_X));
    g->y = index;
    g->z = flag;
}

ROUTINE(hold_fire_for_parasitic_bomb) {
    if (ram8(g, WRAM_PLAYER_SUB_STATE) != 0x2Cu && obj8(g, PLAYER_WEAPON) == 4u && obj8(g, PLAYER_CHARGE_STATE) != 0u && obj8(g, PLAYER_CHARGE_FLASH_LEVEL) == 1u) {
        if ((obj8(g, PLAYER_PAD_HELD + 1u) & obj8(g, PLAYER_CHARGE_FLASH_LEVEL)) != 0u || ram8(g, WRAM_RETURNING_FROM_PAUSE) == 0u) {
            bool flag = false;
            if (obj8(g, PLAYER_POD_COUNT) == 0u) {
                flag = obj8(g, PLAYER_CHARGE_FLASH_LEVEL) >= 1u;
            } else {
                g->c = obj8(g, PLAYER_CHARGE_FLASH_LEVEL) >= 1u;
                check_keep_holding_charge_long(g);
                if (g->z) {
                    return;
                }
                flag = g->c;
            }
            if (obj8(g, PLAYER_POD_COUNT) != 0u || (ram8(g, WRAM_WEAPON_ENERGY + 2u) & 0x3Fu) == 0u) {
                return;
            }
            bool flag_2 = flag;
            uint16_t index = 0u;
            for (;;) {
                g->c = flag_2;
                find_shot_slot(g);
                if (!g->z) {
                    break;
                }
                add_obj8(g, PLAYER_SHOT_COUNT, 1);
                add_obj8(g, PLAYER_POD_COUNT, 1);
                add_obj8(g, PLAYER_BIG_SHOT_COUNT, 1);
                set_near8(g, g->x, near8(g, g->x) + 1u);
                set_near8(g, g->x + OBJ_TYPE, 0x11u);
                set_near8(g, g->x + OBJ_PARAM, index);
                if (((uint16_t)(index - 3u) & 0x8000u) == 0u) {
                    break;
                }
                flag_2 = (uint16_t)(index + 1u) >= 4u;
                index = index + 1u;
            }
            play_sound_centred(g, 3u);
        }
        set_obj8(g, PLAYER_FIRST_SHOT_READY, 0u);
        set_obj8(g, PLAYER_SECOND_SHOT_READY, 0u);
        set_obj8(g, PLAYER_SABRE_READY, 0u);
        set_obj8(g, PLAYER_CHARGE_STATE, 0u);
        set_obj8(g, PLAYER_CHARGE_FLASH_LEVEL, 0u);
        set_obj8(g, PLAYER_CHARGE_FLASH_TIMER, 0u);
        load_weapon_palette(g);
    }
}

ROUTINE(hold_fire_for_tornado_fang) {
    bool flag_5 = false;
    if (obj8(g, PLAYER_SUB_STATE) == 0x2Cu) {
        flag_5 = obj8(g, PLAYER_SUB_STATE) >= 0x2Cu;
    } else if (obj8(g, PLAYER_WEAPON) != 0x10u) {
        flag_5 = obj8(g, PLAYER_WEAPON) >= 0x10u;
    } else if (obj8(g, PLAYER_SHOT_COUNT) != 0u) {
        flag_5 = obj8(g, PLAYER_WEAPON) >= 0x10u;
    } else if (obj8(g, PLAYER_CHARGE_STATE) == 0u) {
        flag_5 = obj8(g, PLAYER_WEAPON) >= 0x10u;
    } else {
        if (obj8(g, PLAYER_CHARGE_FLASH_LEVEL) == 1u) {
            bool flag = false;
            if ((obj8(g, PLAYER_PAD_HELD + 1u) & obj8(g, PLAYER_CHARGE_FLASH_LEVEL)) != 0u || ram8(g, WRAM_RETURNING_FROM_PAUSE) == 0u) {
                bool flag_2 = false;
                if (obj8(g, PLAYER_DRILL_COUNT) == 0u) {
                    flag_2 = obj8(g, PLAYER_CHARGE_FLASH_LEVEL) >= 1u;
                } else {
                    g->c = obj8(g, PLAYER_CHARGE_FLASH_LEVEL) >= 1u;
                    check_keep_holding_charge_long(g);
                    if (g->z) {
                        flag_5 = g->c;
                        g->c = flag_5;
                        return;
                    }
                    flag_2 = g->c;
                }
                if (obj8(g, PLAYER_DRILL_COUNT) != 0u) {
                    flag_5 = flag_2;
                } else {
                    if ((ram8(g, WRAM_WEAPON_ENERGY + 14u) & 0x3Fu) != 0u) {
                        bool flag_3 = false;
                        bool flag_4 = false;
                        if (obj8(g, PLAYER_SUB_STATE) == 0x68u) {
                            flag_3 = obj8(g, PLAYER_SUB_STATE) >= 0x68u;
                        } else {
                            if (obj8(g, PLAYER_SUB_STATE) != 0x6Au) {
                                flag_4 = obj8(g, PLAYER_SUB_STATE) >= 0x6Au;
                                g->c = flag_4;
                                find_shot_slot(g);
                                if (g->z) {
                                    add_obj8(g, PLAYER_SHOT_COUNT, 1);
                                    add_obj8(g, PLAYER_DRILL_COUNT, 1);
                                    set_near8(g, g->x, near8(g, g->x) + 1u);
                                    set_near8(g, g->x + OBJ_TYPE, 0x17u);
                                    set_near8(g, g->x + OBJ_PARAM, 0u);
                                }
                                show_shoot_pose(g);
                                flag = g->c;
                                set_obj8(g, PLAYER_FIRST_SHOT_READY, 0u);
                                set_obj8(g, PLAYER_SECOND_SHOT_READY, 0u);
                                set_obj8(g, PLAYER_SABRE_READY, 0u);
                                set_obj8(g, PLAYER_CHARGE_STATE, 0u);
                                set_obj8(g, PLAYER_CHARGE_FLASH_LEVEL, 0u);
                                set_obj8(g, PLAYER_CHARGE_FLASH_TIMER, 0u);
                                g->c = flag;
                                load_weapon_palette(g);
                                return;
                            }
                            flag_3 = obj8(g, PLAYER_SUB_STATE) >= 0x6Au;
                        }
                        player_to_fall(g);
                        flag_4 = flag_3;
                        g->c = flag_4;
                        find_shot_slot(g);
                        if (g->z) {
                            add_obj8(g, PLAYER_SHOT_COUNT, 1);
                            add_obj8(g, PLAYER_DRILL_COUNT, 1);
                            set_near8(g, g->x, near8(g, g->x) + 1u);
                            set_near8(g, g->x + OBJ_TYPE, 0x17u);
                            set_near8(g, g->x + OBJ_PARAM, 0u);
                        }
                        show_shoot_pose(g);
                        flag = g->c;
                        set_obj8(g, PLAYER_FIRST_SHOT_READY, 0u);
                        set_obj8(g, PLAYER_SECOND_SHOT_READY, 0u);
                        set_obj8(g, PLAYER_SABRE_READY, 0u);
                        set_obj8(g, PLAYER_CHARGE_STATE, 0u);
                        set_obj8(g, PLAYER_CHARGE_FLASH_LEVEL, 0u);
                        set_obj8(g, PLAYER_CHARGE_FLASH_TIMER, 0u);
                        g->c = flag;
                        load_weapon_palette(g);
                        return;
                    }
                    flag_5 = flag_2;
                }
                g->c = flag_5;
                return;
            }
            flag = obj8(g, PLAYER_CHARGE_FLASH_LEVEL) >= 1u;
            set_obj8(g, PLAYER_FIRST_SHOT_READY, 0u);
            set_obj8(g, PLAYER_SECOND_SHOT_READY, 0u);
            set_obj8(g, PLAYER_SABRE_READY, 0u);
            set_obj8(g, PLAYER_CHARGE_STATE, 0u);
            set_obj8(g, PLAYER_CHARGE_FLASH_LEVEL, 0u);
            set_obj8(g, PLAYER_CHARGE_FLASH_TIMER, 0u);
            g->c = flag;
            load_weapon_palette(g);
            return;
        }
        flag_5 = obj8(g, PLAYER_CHARGE_FLASH_LEVEL) >= 1u;
    }
    g->c = flag_5;
}

ROUTINE(play_shot_sound) {
    uint8_t weapon = obj8(g, PLAYER_WEAPON);
    uint8_t level = obj8(g, PLAYER_SHOT_LEVEL);
    uint16_t x = g->x;
    uint8_t sound;
    g->y &= 0xFFu;
    if (weapon == 0u && (level == 2u || level == 6u || level == 8u)) {
        sound = level == 2u ? 4u : 5u;
    } else {
        g->x = (uint8_t)((level == 4u ? 1u : 0u) + weapon);
        sound = rom8(g, PLAY_SHOT_SOUND_DATA + g->x);
        if (sound & 0x80u) {
            set_a8(g, sound);
            g->x = x;
            return;
        }
    }
    g->x &= 0xFFu;
    play_sound_centred(g, sound);
    g->x = x;
}

ROUTINE(empty_check_combo_flag) {
    (void)g;
}

ROUTINE(empty_check_combo_input) {
    (void)g;
}

ROUTINE(player_move_x) {
    move_object_x(g);
}

ROUTINE(player_move_y) {
    move_object_y(g);
}

ROUTINE(player_move_brake) {
    move_brake_both(g);
}

ROUTINE(player_move) {
    move_object(g);
}

ROUTINE(slow_push) {
    uint16_t push = obj16(g, PLAYER_SLOPE_PUSH);
    if (push == 0u) {
        return;
    }
    if (push & 0x8000u) {
        push = (uint16_t)(push + 8u);
        if ((push & 0x8000u) == 0u) {
            push = 0u;
        }
    } else {
        push = (uint16_t)(push - 8u);
        if (push & 0x8000u) {
            push = 0u;
        }
    }
    set_obj16(g, PLAYER_SLOPE_PUSH, push);
}

ROUTINE(apply_push) {
    uint16_t push = obj16(g, PLAYER_SLOPE_PUSH);
    uint32_t low = (uint32_t)push + obj16(g, PLAYER_X_SUB);
    set_obj16(g, PLAYER_X_SUB, (uint16_t)low);
    set_obj8(g, PLAYER_X + 1u, (uint8_t)(obj8(g, PLAYER_X + 1u) + ((push & 0x8000u) ? 0xFFu : 0u) + (low >> 16)));
}

ROUTINE(slow_ice_slide) {
    set_ram16(g, 0u, obj16(g, PLAYER_X) - obj16(g, PLAYER_LAST_X));
    if (obj16(g, PLAYER_ICE_SPEED) != 0u) {
        uint16_t value = 0u;
        if ((obj16(g, PLAYER_ICE_SPEED) & 0x8000u) != 0u) {
            if ((ram16(g, 0u) & 0x8000u) == 0u) {
                uint16_t value_3 = (obj16(g, PLAYER_ICE_SPEED) + 0x0010u) + ((obj16(g, PLAYER_X) >= obj16(g, PLAYER_LAST_X)) ? 1u : 0u);
                if ((value_3 & 0x8000u) != 0u) {
                    value = value_3;
                    set_obj16(g, PLAYER_ICE_SPEED, value);
                    return;
                }
            }
        } else if (ram16(g, 0u) == 0u || (ram16(g, 0u) & 0x8000u) != 0u) {
            uint16_t value_2 = (obj16(g, PLAYER_ICE_SPEED) - 0x0010u) + ((obj16(g, PLAYER_X) >= obj16(g, PLAYER_LAST_X)) ? 1u : 0u);
            if ((value_2 & 0x8000u) == 0u) {
                value = value_2;
                set_obj16(g, PLAYER_ICE_SPEED, value);
                return;
            }
        }
        value = 0u;
        set_obj16(g, PLAYER_ICE_SPEED, value);
    }
}

ROUTINE(apply_ice_slide) {
    uint16_t x_sub = obj16(g, PLAYER_X_SUB);
    set_obj16(g, PLAYER_X_SUB, x_sub + obj16(g, PLAYER_ICE_SPEED));
    uint8_t value = 0u;
    if ((obj8(g, PLAYER_ICE_SPEED + 1u) & 0x80u) == 0u) {
        value = 0u;
    } else {
        value = 0xFFu;
    }
    uint8_t value_2 = (value + obj8(g, PLAYER_X + 1u)) + (((uint32_t)x_sub + obj16(g, PLAYER_ICE_SPEED) > 0xFFFFu) ? 1u : 0u);
    set_obj8(g, PLAYER_X + 1u, value_2);
}

ROUTINE(player_set_anim) {
    set_obj8(g, PLAYER_ANIM, (uint8_t)g->a);
    set_anim(g);
}

ROUTINE(player_step_anim) {
    step_anim(g);
}

ROUTINE(player_set_state) {
    set_obj8(g, PLAYER_SUB_STATE, (uint8_t)g->a);
    set_obj8(g, PLAYER_STEP, 0u);
}

ROUTINE(player_set_run_speed) {
    g->a = 0x0178u;
    set_obj16(g, PLAYER_RUN_SPEED, g->a);
}
