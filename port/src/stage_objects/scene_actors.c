#include "effects/common.h"

#define PORTRAIT_HIDDEN OBJ_X_ACCEL
#define PORTRAIT_TIME OBJ_GROUP
#define PORTRAIT_OWNER OBJ_SPAWN_FLAG
#define FLYBY_LEADER OBJ_SPAWN_FLAG

static void brightness(Game *g, int amount) {
    add_ram8(g, WRAM_FIXED_RED, amount);
    add_ram8(g, WRAM_FIXED_GREEN, amount);
    add_ram8(g, WRAM_FIXED_BLUE, amount);
}

ROUTINE(opening_portrait_x_start) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, PORTRAIT_HIDDEN, 2u);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
}

ROUTINE(opening_portrait_x_wait_white) {
    if ((ram8(g, WRAM_FIXED_RED) & 0x1Fu) == 0x1Fu) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj8(g, PORTRAIT_HIDDEN, 0u);
        set_obj8(g, PORTRAIT_TIME, 0xF0u);
        play_sound_centred(g, 2u);
        set_obj16(g, OBJ_Y_SPEED, 0x0040u);
    }
}

ROUTINE(opening_portrait_x_fade_in) {
    brightness(g, -1);
    if (!(ram8(g, WRAM_FIXED_BLUE) & 0x1Fu)) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
    }
}

ROUTINE(opening_portrait_x_rise) {
    if (obj8(g, PORTRAIT_TIME) == 0x40u) {
        opening_portrait_spawn_glint(g);
    }
    add_obj8(g, PORTRAIT_TIME, -1);
    if (obj8(g, PORTRAIT_TIME) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 8u);
        play_sound_centred(g, 6u);
        set_ram8(g, WRAM_COLOUR_SELECT, 0u);
        set_ram8(g, WRAM_COLOUR_MATH, 0x3Fu);
    }
    if (!(ram8(g, WRAM_FRAME_COUNTER) & 3u)) {
        opening_portrait_spawn_streak(g);
    }
}

ROUTINE(opening_portrait_x_done) {
    (void)g;
}

ROUTINE(opening_portrait_x_fade_out) {
    brightness(g, 1);
    if ((ram8(g, WRAM_FIXED_BLUE) & 0x1Fu) >= 0x1Fu) {
        set_obj8(g, OBJ_SUB_STATE, 0x0Au);
        set_ram8(g, WRAM_STAGE_END, 0x80u);
    }
}

ROUTINE(opening_portrait_x) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0x0u: opening_portrait_x_start(g); break;
    case 0x2u: opening_portrait_x_wait_white(g); break;
    case 0x4u: opening_portrait_x_fade_in(g); break;
    case 0x6u: opening_portrait_x_rise(g); break;
    case 0x8u: opening_portrait_x_fade_out(g); break;
    default: break;
    }
    move_object_y(g);
}

ROUTINE(opening_portrait_glint) {
    uint16_t owner = obj16(g, PORTRAIT_OWNER);
    set_obj16(g, OBJ_X, slot16(g, owner, 5u));
    set_obj16(g, OBJ_Y, slot16(g, owner, 8u));
    g->y &= 0xFFu;
    g->x = obj8(g, OBJ_SUB_STATE);
    if (g->x == 0u) {
        if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
            add_obj8(g, OBJ_SUB_STATE, 1);
            play_sound_centred(g, 0x1Du);
            start_anim(g, 7u);
        }
    } else if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(opening_portrait_streak) {
    g->x = obj8(g, OBJ_SUB_STATE);
    if (g->x == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, OBJ_LAYER, random8(g) & 2u);
        set_obj16(g, OBJ_Y, (uint16_t)(ram16(g, WRAM_CAMERA_Y) + 0xE0u));
        random(g);
        set_obj16(g, OBJ_X, (uint16_t)((g->a & 0xFFu) + ram16(g, WRAM_CAMERA_X)));
        g->x = (uint8_t)(obj8(g, OBJ_PARAM) * 2u);
        set_obj16(g, OBJ_Y_SPEED, table16(g, OPENING_PORTRAIT_START_DATA_2, g->x));
        return;
    }
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
    move_object_y(g);
}

ROUTINE(opening_portrait_run) {
    g->x = (uint8_t)(obj8(g, OBJ_PARAM) * 2u);
    switch (g->x) {
    case 0u: opening_portrait_x(g); break;
    case 2u: opening_portrait_glint(g); break;
    case 4u:
    case 6u: opening_portrait_streak(g); break;
    default: break;
    }
    step_anim(g);
    if (obj8(g, PORTRAIT_HIDDEN) == 0u) {
        draw_on_screen(g);
    }
}

ROUTINE(opening_portrait_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SPRITE_SET, 0x9Du);
    set_obj8(g, PORTRAIT_HIDDEN, 0u);
    g->x = obj8(g, OBJ_PARAM);
    set_obj8(g, OBJ_ATTR, table8(g, OPENING_PORTRAIT_START_DATA, g->x));
    start_anim(g, table8(g, OPENING_PORTRAIT_START_DATA_2, g->x));
}

ROUTINE(update_opening_portrait) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: opening_portrait_start(g); break;
    case 2u: opening_portrait_run(g); break;
    case 4u: scene_actor_remove(g); break;
    default: break;
    }
}

ROUTINE(unused_flyby_wait_for_player) {
    if ((uint16_t)(ram16(g, WRAM_PLAYER_X) + 0x100u) >= obj16(g, OBJ_X)) {
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
    start_anim(g, 6u);
    clear_obj_bits(g, OBJ_ATTR, 0x40u);
    find_effect_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        set_slot8(g, slot, OBJ_ACTIVE, (uint8_t)(slot8(g, slot, OBJ_ACTIVE) + 1u));
        set_slot8(g, slot, OBJ_TYPE, 0x44u);
        set_slot8(g, slot, OBJ_PARAM, 1u);
        set_slot16(g, slot, FLYBY_LEADER, g->dp);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    }
    set_obj16(g, OBJ_X_SPEED, 0xFC00u);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(unused_flyby_fly) {
    move_object_x(g);
    if (obj8(g, OBJ_X + 1u) & 0x80u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(unused_flyby_follow) {
    uint16_t leader = obj16(g, FLYBY_LEADER);
    g->x = leader & 0xFFu;
    g->y &= 0xFFu;
    set_obj16(g, OBJ_X, slot16(g, leader, 5u));
    set_obj16(g, OBJ_Y, slot16(g, leader, 8u));
}

ROUTINE(unused_flyby_run) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: unused_flyby_wait_for_player(g); break;
    case 2u: unused_flyby_fly(g); break;
    case 4u: unused_flyby_follow(g); break;
    default: break;
    }
    step_and_draw(g);
}

ROUTINE(unused_flyby_start) {
    uint8_t armour = ram8(g, WRAM_ARMOUR);
    if ((armour & 0x0Fu) && (armour & 0xF0u) && ram8(g, WRAM_HEART_TANKS) != 0u) {
        remove_object(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 57u));
    set_obj8(g, OBJ_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + 57u));
    set_obj8(g, OBJ_SPRITE_SET, 0x3Au);
    start_anim(g, 7u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    if (obj8(g, OBJ_PARAM) == 0u) {
        set_obj_bits(g, OBJ_ATTR, 0x40u);
        start_anim(g, 0u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
    }
    unused_flyby_run(g);
}

ROUTINE(update_unused_flyby) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: unused_flyby_start(g); break;
    case 2u: unused_flyby_run(g); break;
    case 4u: scene_actor_remove(g); break;
    default: break;
    }
}

ROUTINE(start_scene_text) {
    set_ram8(g, 0x0008u, (uint8_t)g->a);
    set_ram8(g, 0x0000u, 0x7Fu);
    set_ram8(g, 0x0002u, 0xC4u);
    set_ram8(g, 0x0004u, 0x80u);
    set_ram8(g, 0x0006u, 0x1Cu);
    open_message_window_at(g);
}

ROUTINE(opening_portrait_spawn_streak) {
    find_effect_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        set_slot8(g, slot, OBJ_ACTIVE, (uint8_t)(slot8(g, slot, OBJ_ACTIVE) + 1u));
        set_slot8(g, slot, OBJ_TYPE, 0x43u);
        g->y = (uint8_t)(obj8(g, OBJ_GROUP) - 0x78u) & 0x80u ? 3u : 2u;
        set_slot8(g, slot, OBJ_PARAM, (uint8_t)g->y);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(opening_portrait_spawn_glint) {
    find_effect_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        set_slot8(g, slot, OBJ_ACTIVE, (uint8_t)(slot8(g, slot, OBJ_ACTIVE) + 1u));
        set_slot8(g, slot, OBJ_TYPE, 0x43u);
        set_slot8(g, slot, OBJ_PARAM, 1u);
        set_slot8(g, slot, OBJ_LAYER, 0u);
        set_slot16(g, slot, OBJ_SPAWN_FLAG, g->dp);
    }
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(scene_actor_remove) {
    remove_object(g);
}

ROUTINE(dr_cain_wait_text) {
    if (!(ram8(g, WRAM_MESSAGE_STATE) & 0x80u)) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
        force_teleport_out(g);
        return;
    }
    if (ram8(g, WRAM_MESSAGE_CUE) == 2u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        start_anim(g, 1u);
    }
}

ROUTINE(dr_cain_nothing) {
    (void)g;
}

ROUTINE(dr_cain_idle_text) {
    if (ram8(g, WRAM_MESSAGE_CUE) != 2u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        start_anim(g, 0u);
    }
    dr_cain_nothing(g);
}

ROUTINE(dr_cain_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_ATTR, 0x39u);
    set_obj8(g, OBJ_SPRITE_SET, 0x9Fu);
    start_anim(g, 0u);
    draw_on_screen(g);
}

ROUTINE(update_dr_cain) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: dr_cain_start(g); break;
    case 2u: dr_cain_run(g); break;
    case 4u: scene_actor_remove(g); break;
    default: break;
    }
}

ROUTINE(dr_cain_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: dr_cain_choose_text(g); break;
    case 2u: dr_cain_wait_text(g); break;
    case 4u: dr_cain_idle_text(g); break;
    case 6u: dr_cain_nothing(g); break;
    default: break;
    }
    if (ram8(g, WRAM_MESSAGE_PAUSED) == 0u) {
        step_anim(g);
    }
    draw_on_screen(g);
}

ROUTINE(dr_cain_choose_text) {
    if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        player_enter_door(g);
        uint8_t result = (uint8_t)g->a;
        bool minus = g->n;
        dr_cain_choose_text_nothing(g);
        uint8_t index = 0u;
        uint8_t value = 0u;
        if (!minus) {
            value = result;
        } else {
            if ((ram8(g, WRAM_STORY_SCENES) & 0x20u) == 0u) {
                set_ram8(g, WRAM_STORY_SCENES, 0x20u);
                index = 0x18u;
                set_a8(g, index);
                start_scene_text(g);
                return;
            }
            value = ram8(g, WRAM_STORY_SCENES);
        }
        set_a8(g, value);
        count_weapons_long(g);
        if (ram8(g, 0u) != 0xFFu) {
            index = 0x13u;
        } else {
            dr_cain_choose_text_nothing(g);
            if (true) {
                index = 0x17u;
            } else {
                index = 0x37u;
            }
        }
        set_a8(g, index);
        start_scene_text(g);
    }
}

ROUTINE(update_scroll_down_until_text_ends) {
    if (obj8(g, OBJ_STATE) == 0u) {
        add_obj8(g, OBJ_STATE, 1);
    }
    if ((ram8(g, WRAM_MESSAGE_STATE) & 0x80u) == 0u) {
        set_ram8(g, WRAM_STAGE_END, 0x80u);
    }
    set_ram16(g, WRAM_CAMERA_LAST_Y, ram16(g, WRAM_CAMERA_Y));
    add_ram16(g, WRAM_CAMERA_Y, 1);
}

ROUTINE(dr_cain_choose_text_nothing) {
    (void)g;
}

ROUTINE(teleporter_spawn_platform) {
    uint16_t second = g->y;
    find_enemy_shot_slot(g);
    uint8_t index = 0u;
    if (!g->z) {
        index = second;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x19u);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        index = second;
    }
    g->y = index;
}

ROUTINE(teleporter_count_beaten_bosses) {
    uint8_t value = 0u;
    uint8_t index = 0x0Eu;
    uint8_t index_2 = (uint8_t)g->y;
    uint8_t index_3 = 0u;
    uint8_t value_2 = 0u;
    for (;;) {
        if ((ram8(g, WRAM_WEAPON_ENERGY + index) & 0x40u) == 0u) {
            value_2 = value;
            index_3 = index_2;
        } else {
            value_2 = value + 1u;
            index_3 = index_2;
        }
        index = index - 2u;
        if ((index & 0x80u) != 0u) {
            break;
        }
        value = value_2;
        index_2 = index_3;
    }
    set_a8(g, value_2);
    g->y = index_3;
}
