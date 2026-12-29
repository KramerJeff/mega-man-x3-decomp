#include "helpers.h"

ROUTINE(update_triad_bolt) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: triad_bolt_start(g); break;
    case 2u: triad_bolt_run(g); break;
    case 4u:
    case 8u: triad_bolt_break(g); break;
    case 6u: triad_bolt_pierce(g); break;
    case 0x0Au: triad_thunder_remove(g); break;
    default: break;
    }
}

ROUTINE(triad_bolt_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, OBJ_HEALTH, 0xFFu);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_SPRITE_SET, 0x0Bu);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)TRIAD_THUNDER_START_DATA);
    if ((obj8(g, OBJ_PARAM) & 0xF0u) == 0u) {
        uint16_t value = 0u;
        if ((obj8(g, OBJ_PARAM) & 0x0Fu) != 0u) {
            value = (uint16_t)TRIAD_BOLT_START_DATA_2;
        } else {
            value = (uint16_t)TRIAD_BOLT_START_DATA;
        }
        set_obj16(g, OBJ_HITBOX, value);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, 0x39u, 0u);
        play_sound_centred(g, 0x3Du);
        set_obj8(g, 0x38u, 0x1Eu);
        add_obj8(g, OBJ_INVULNERABLE, 1);
        set_obj8(g, 0x3Au, 0u);
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xBFu);
        uint8_t value_2 = 0u;
        if ((rom8(g, TRIAD_BOLT_START_DATA_4 + obj8(g, OBJ_PARAM)) & 0x80u) == 0u) {
            value_2 = rom8(g, TRIAD_BOLT_START_DATA_4 + obj8(g, OBJ_PARAM));
        } else {
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
            value_2 = rom8(g, TRIAD_BOLT_START_DATA_4 + obj8(g, OBJ_PARAM)) & 0x7Fu;
        }
        g->a = (high_byte(value) << 8) | value_2;
        set_anim(g);
        set_obj16(g, OBJ_X, rom16(g, TRIAD_BOLT_LINK_DATA_2 + (uint8_t)(obj8(g, OBJ_PARAM) << 2)) + ram16(g, WRAM_PLAYER_X));
        g->a = rom16(g, TRIAD_BOLT_LINK_DATA_3 + (uint8_t)(obj8(g, OBJ_PARAM) << 2));
        negate_if_upside_down(g);
        set_obj16(g, OBJ_Y, g->a + ram16(g, WRAM_PLAYER_Y));
        draw_on_screen(g);
        return;
    }
    play_sound_centred(g, 0x3Eu);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj8(g, 0x39u, 4u);
    set_obj8(g, 0x3Au, 0u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xBFu);
    uint8_t value_3 = 0u;
    if ((rom8(g, TRIAD_BOLT_START_DATA_5 + (obj8(g, OBJ_PARAM) & 0x0Fu)) & 0x80u) == 0u) {
        value_3 = rom8(g, TRIAD_BOLT_START_DATA_5 + (obj8(g, OBJ_PARAM) & 0x0Fu));
    } else {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x40u);
        value_3 = rom8(g, TRIAD_BOLT_START_DATA_5 + (obj8(g, OBJ_PARAM) & 0x0Fu)) & 0x7Fu;
    }
    g->a = value_3;
    set_anim(g);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0x7Fu);
    set_obj8(g, OBJ_ATTR, (ram8(g, 0x10E9u) & 0x80u) | obj8(g, OBJ_ATTR));
    set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)(rom8(g, TRIAD_BOLT_START_DATA_3 + (obj8(g, OBJ_PARAM) & 0x0Fu)) << 2)) << 2);
    g->a = rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)(rom8(g, TRIAD_BOLT_START_DATA_3 + (obj8(g, OBJ_PARAM) & 0x0Fu)) << 2)) << 2;
    negate_if_upside_down(g);
    set_obj16(g, OBJ_Y_SPEED, g->a);
    uint16_t value_4 = (obj8(g, OBJ_PARAM) & 0x0Fu) << 2;
    set_obj16(g, OBJ_X, rom16(g, TRIAD_BOLT_STRIKE_DATA + value_4) + ram16(g, WRAM_PLAYER_X));
    g->a = rom16(g, TRIAD_BOLT_STRIKE_DATA_2 + value_4);
    negate_if_upside_down(g);
    set_obj16(g, OBJ_Y, g->a + ram16(g, WRAM_PLAYER_Y));
    draw_on_screen(g);
}

ROUTINE(triad_bolt_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: triad_bolt_link(g); break;
    case 2u: triad_bolt_link_die_out(g); break;
    case 4u: triad_bolt_strike(g); break;
    case 6u: triad_bolt_fly(g); break;
    default: break;
    }
}

ROUTINE(triad_bolt_link) {
    check_triad_thunder_ready(g);
    if (g->c) {
        triad_bolt_break(g);
        return;
    }
    if (obj8(g, OBJ_FRAME_FLAGS) != 0u) {
        set_obj8(g, OBJ_INVULNERABLE, 0u);
    }
    add_obj8(g, 0x38u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x38u) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, 0x39u, obj8(g, OBJ_SUB_STATE));
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xBFu);
        uint8_t value = 0u;
        if ((rom8(g, TRIAD_BOLT_LINK_DATA + (obj8(g, OBJ_PARAM) & 0x0Fu)) & 0x80u) == 0u) {
            value = rom8(g, TRIAD_BOLT_LINK_DATA + (obj8(g, OBJ_PARAM) & 0x0Fu));
        } else {
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x40u);
            value = rom8(g, TRIAD_BOLT_LINK_DATA + (obj8(g, OBJ_PARAM) & 0x0Fu)) & 0x7Fu;
        }
        start_anim(g, value);
        index = (uint8_t)g->y;
    } else {
        step_anim(g);
        index = (uint8_t)g->y;
    }
    set_obj16(g, OBJ_X, rom16(g, TRIAD_BOLT_LINK_DATA_2 + (uint8_t)(obj8(g, OBJ_PARAM) << 2)) + ram16(g, WRAM_PLAYER_X));
    g->a = rom16(g, TRIAD_BOLT_LINK_DATA_3 + (uint8_t)(obj8(g, OBJ_PARAM) << 2));
    negate_if_upside_down(g);
    set_obj16(g, OBJ_Y, g->a + ram16(g, WRAM_PLAYER_Y));
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(triad_bolt_link_die_out) {
    check_triad_thunder_ready(g);
    if (g->c) {
        triad_bolt_break(g);
        return;
    }
    if (obj8(g, OBJ_FRAME_FLAGS) != 0u) {
        add_obj8(g, OBJ_INVULNERABLE, 1);
    }
    step_anim(g);
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u && obj8(g, OBJ_ANIM_TIMER) == 1u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        return;
    }
    set_obj16(g, OBJ_X, rom16(g, TRIAD_BOLT_LINK_DATA_2 + (uint8_t)(obj8(g, OBJ_PARAM) << 2)) + ram16(g, WRAM_PLAYER_X));
    g->a = rom16(g, TRIAD_BOLT_LINK_DATA_3 + (uint8_t)(obj8(g, OBJ_PARAM) << 2));
    negate_if_upside_down(g);
    set_obj16(g, OBJ_Y, g->a + ram16(g, WRAM_PLAYER_Y));
    draw_on_screen(g);
}

ROUTINE(triad_bolt_strike) {
    check_triad_thunder_ready(g);
    if (g->c) {
        triad_bolt_break(g);
        return;
    }
    step_anim(g);
    triad_bolt_set_hitbox(g);
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u && obj8(g, OBJ_ANIM_TIMER) == 1u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, 0x39u, obj8(g, OBJ_SUB_STATE));
    }
    uint16_t value = (obj8(g, OBJ_PARAM) & 0x0Fu) << 2;
    set_obj16(g, OBJ_X, rom16(g, TRIAD_BOLT_STRIKE_DATA + value) + ram16(g, WRAM_PLAYER_X));
    g->a = rom16(g, TRIAD_BOLT_STRIKE_DATA_2 + value);
    negate_if_upside_down(g);
    set_obj16(g, OBJ_Y, g->a + ram16(g, WRAM_PLAYER_Y));
    draw_on_screen(g);
}

ROUTINE(triad_bolt_fly) {
    step_anim(g);
    triad_bolt_set_hitbox(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        return;
    }
    move_object(g);
    draw_on_screen(g);
}

ROUTINE(triad_bolt_set_hitbox) {
    uint16_t value = 0u;
    if ((obj8(g, OBJ_PARAM) & 0x0Fu) != 0u) {
        if ((obj8(g, OBJ_ANIM_TIMER) & 1u) == 0u && (obj8(g, OBJ_FRAME_FLAGS) & 0x30u) != 0u) {
            value = ((uint16_t)((obj8(g, OBJ_FRAME_FLAGS) & 0x30u) - 0x0010u) >> 2) + (uint16_t)TRIAD_BOLT_SET_HITBOX_DATA_2;
        } else {
            value = ((obj8(g, OBJ_FRAME_FLAGS) & 0x7Fu) << 2) + (uint16_t)TRIAD_BOLT_SET_HITBOX_DATA;
        }
    } else {
        value = ((obj8(g, OBJ_FRAME_FLAGS) & 0x7Fu) << 2) + (uint16_t)TRIAD_BOLT_SET_HITBOX_DATA_3;
    }
    set_obj16(g, OBJ_HITBOX, value);
}

ROUTINE(triad_bolt_pierce) {
    set_obj8(g, OBJ_STATE, 2u);
    set_a8(g, 2u);
    triad_bolt_run(g);
}

ROUTINE(triad_bolt_break) {
    set_obj8(g, OBJ_STATE, 0x0Au);
    set_obj16(g, 0x3Bu, rom8(g, TRIAD_BOLT_BREAK_DATA + (uint16_t)((obj8(g, OBJ_FRAME) & 0x7Fu) - 0x000Au)));
    while (rom8(g, TRIAD_BOLT_BREAK_DATA + obj16(g, 0x3Bu)) != 0xFFu) {
        triad_bolt_spawn_spark(g);
        add_obj16(g, 0x3Bu, 1);
        add_obj16(g, 0x3Bu, 1);
        add_obj16(g, 0x3Bu, 1);
    }
}

ROUTINE(triad_bolt_spawn_spark) {
    find_effect_slot(g);
    uint16_t slot = g->x;
    if (!g->z) {
        return;
    }
    set_near8(g, slot, 0x48u);
    set_near8(g, slot + OBJ_TYPE, 0x10u);
    set_near8(g, slot + OBJ_PARAM, 0x11u);
    set_near8(g, slot + OBJ_ATTR, obj8(g, OBJ_ATTR));
    set_near8(g, slot + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
    set_near8(g, slot + OBJ_STATE, 0u);
    set_near8(g, slot + OBJ_SUB_STATE, 0x1Cu);
    uint16_t value_8 = rom8(g, TRIAD_BOLT_BREAK_DATA + obj16(g, 0x3Bu)) << 2;
    g->a = rom16(g, DIRECTION_X_SPEEDS + value_8) << 2;
    negate_if_mirrored(g);
    set_near16(g, slot + OBJ_X_SPEED, g->a);
    uint16_t value_7 = rom16(g, DIRECTION_Y_SPEEDS + value_8) << 2;
    g->a = value_7;
    negate_if_upside_down(g);
    set_near16(g, slot + OBJ_Y_SPEED, g->a);
    uint16_t value_6 = obj16(g, 0x3Bu);
    uint16_t value = 0u;
    if ((rom8(g, TRIAD_BOLT_SPAWN_SPARK_DATA + value_6) & 0x80u) == 0u) {
        value = rom8(g, TRIAD_BOLT_SPAWN_SPARK_DATA + value_6);
    } else {
        value = rom8(g, TRIAD_BOLT_SPAWN_SPARK_DATA + value_6) | 0xFF00u;
    }
    g->a = value;
    negate_if_mirrored(g);
    set_near16(g, slot + OBJ_X, g->a + obj16(g, OBJ_X));
    uint8_t value_5 = rom8(g, TRIAD_BOLT_SPAWN_SPARK_DATA_2 + value_6);
    uint16_t value_2 = 0u;
    if ((value_5 & 0x80u) == 0u) {
        value_2 = value_5;
    } else {
        uint16_t value_3 = value_5 | 0xFF00u;
        value_2 = value_3;
    }
    g->a = value_2;
    negate_if_upside_down(g);
    set_near16(g, slot + OBJ_Y, g->a + obj16(g, OBJ_Y));
    g->y = slot;
}

ROUTINE(triad_thunder_remove) {
    set_obj8(g, OBJ_PARAM, 0u);
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    remove_enemy(g);
}
