#include "helpers.h"

#define TIMER 0x34u
#define COUNT 0x3Au
#define CUT_PHASE 0x3Du
#define MIRROR 0x40u
#define GROUP_MIRROR 0x4000u

static void next_step(Game *g, uint8_t step) {
    set_a8(g, step);
    set_obj8(g, OBJ_STEP, step);
}

static bool animation_cue(const Game *g) {
    return (obj8(g, OBJ_FRAME_FLAGS) & 0x40u) != 0u;
}

static bool touching(Game *g, uint8_t sides) {
    set_a8(g, obj8(g, OBJ_TERRAIN_TOUCH) & sides);
    return (uint8_t)g->a != 0u;
}

static bool mirrored(const Game *g) {
    return (obj16(g, OBJ_GROUP) & GROUP_MIRROR) != 0u;
}

static bool negative16(uint32_t value) {
    return (value & 0x8000u) != 0u;
}

static uint16_t negate16(uint16_t value) {
    return (uint16_t)(0u - value);
}

static void hitbox(Game *g, uint32_t table) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)table);
}

static void stop_x(Game *g) {
    set_obj16(g, OBJ_X_SPEED, 0u);
}

static void stop_y(Game *g) {
    set_obj16(g, OBJ_Y_SPEED, 0u);
}

static void face_player_side(Game *g, bool turned) {
    set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) & ~MIRROR));
    if (turned) {
        set_obj8(g, OBJ_ATTR, (uint8_t)(obj8(g, OBJ_ATTR) | MIRROR));
    }
}

static bool left_of_player(const Game *g) {
    return negative16((uint32_t)obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X));
}

ROUTINE(update_unused_hornet) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: unused_hornet_intro(g); break;
    case 2u: unused_hornet_run(g); break;
    case 4u: unused_hornet_state_4(g); break;
    case 6u:
    case 8u:
    case 0x0Au: unused_hornet_resume(g); break;
    case 0x0Cu: unused_hornet_defeat(g); break;
    default: break;
    }
}

ROUTINE(unused_hornet_state_4) {
    set_obj8(g, OBJ_STATE, 0x0Cu);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(unused_hornet_resume) {
    set_obj8(g, OBJ_STATE, 2u);
}

ROUTINE(unused_hornet_intro) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: unused_hornet_lock_room(g); break;
    case 2u: unused_hornet_start(g); break;
    case 4u: unused_hornet_entrance(g); break;
    default: break;
    }
}

ROUTINE(unused_hornet_lock_room) {
    check_stage_12(g);
    if (!g->z && (ram8(g, WRAM_WEAPON_ENERGY + 2u) & 0x40u) != 0u) {
        set_obj8(g, 0x3Cu, 4u);
        unused_hornet_defeat_end(g);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
    player_enter_door(g);
    set_a8(g, 0x58u);
    sound_upload_long(g);
    uint8_t index = 0u;
    if (ram8(g, WRAM_BOSS_MUSIC_ON) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_a8(g, 0x27u);
        sound_play_song_long(g);
        index = (uint8_t)g->y;
    }
    check_stage_12(g);
    if (!g->z) {
        set_ram8(g, WRAM_SECTION_DATA, 5u);
        start_load_section_sprites_long(g);
    }
    g->y = index;
}

ROUTINE(unused_hornet_start) {
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) != 0u) {
        return;
    }
    init_object(g);
    set_obj8(g, OBJ_STATE, 0u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x3Eu, 0u);
    set_obj8(g, 0x3Eu, 0u);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR) & 0x0Eu);
    set_obj8(g, OBJ_DAMAGE, 5u);
    set_obj8(g, OBJ_HEALTH, 0u);
    set_obj8(g, OBJ_WEAKNESS, 9u);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, 0x38u, 0u);
    uint16_t value = 0u;
    if (ram8(g, WRAM_STAGE) != 0x0Cu) {
        value = 0x00D0u;
    } else {
        value = 0x00C0u;
    }
    set_ram16(g, 0u, value);
    set_obj16(g, OBJ_X, (ram16(g, WRAM_CAMERA_X) & 0x1F00u) + ram16(g, 0u));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) & 0x1F00u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)UNUSED_HORNET_START_DATA);
    set_ram16(g, WRAM_BOSS_OBJECT, g->dp);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    g->a = (high_byte(g->dp) << 8) | 3u;
    set_anim(g);
    set_obj8(g, 0x34u, 0x14u);
    set_a8(g, 0x14u);
    unused_hornet_entrance(g);
}

ROUTINE(unused_hornet_entrance) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0x0u: unused_hornet_drop_begin(g); break;
    case 0x2u: unused_hornet_drop(g); break;
    case 0x4u: unused_hornet_wait_anim_end(g); break;
    case 0x6u: unused_hornet_second_anim_end(g); break;
    case 0x8u: unused_hornet_enter_pause(g); break;
    case 0xAu: unused_hornet_pose_hold(g); break;
    case 0xCu: unused_hornet_enter_pose(g); break;
    case 0xEu: unused_hornet_fill_health(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(unused_hornet_drop_begin) {
    set_obj8(g, OBJ_STEP, 2u);
    set_obj16(g, OBJ_Y_SPEED, 0xFE00u);
}

ROUTINE(unused_hornet_drop) {
    move_object(g);
    collide_terrain(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        index = (uint8_t)g->y;
    } else if (obj8(g, 0x34u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        start_anim(g, 0x0Du);
        set_obj8(g, OBJ_STEP, 8u);
        index = (uint8_t)g->y;
    }
    add_obj8(g, 0x34u, -1);
    if ((obj8(g, 0x34u) & 0x80u) != 0u) {
        add_obj8(g, 0x34u, 1);
    }
    g->y = index;
    step_anim(g);
}

ROUTINE(unused_hornet_wait_anim_end) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        start_anim(g, 2u);
        set_obj8(g, OBJ_STEP, 6u);
        index = (uint8_t)g->y;
    }
    g->y = index;
    step_anim(g);
}

ROUTINE(unused_hornet_second_anim_end) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 8u);
        start_anim(g, 0x10u);
        set_obj8(g, 0x34u, 0x14u);
        index = (uint8_t)g->y;
    }
    g->y = index;
    step_anim(g);
}

ROUTINE(unused_hornet_enter_pause) {
    add_obj8(g, 0x34u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x34u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 0x0Au);
        start_anim(g, 0x0Bu);
        set_obj8(g, 0x34u, 0x3Cu);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(unused_hornet_pose_hold) {
    add_obj8(g, 0x34u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x34u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_STEP, 0x0Cu);
        start_anim(g, 2u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(unused_hornet_enter_pose) {
    if (animation_cue(g)) {
        next_step(g, 0x0Eu);
        set_obj8(g, TIMER, 2u);
    }
    step_anim(g);
}

ROUTINE(unused_hornet_fill_health) {
    add_obj8(g, 0x34u, -1);
    uint8_t index_2 = 0u;
    if (obj8(g, 0x34u) != 0u) {
        index_2 = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x34u, 2u);
        if ((obj8(g, OBJ_HEALTH) & 0x7Fu) != 0x20u) {
            set_obj8(g, OBJ_HEALTH, ((obj8(g, OBJ_HEALTH) & 0x7Fu) + 1u) | 0x80u);
            play_sound_here(g, 0x15u);
            return;
        }
        set_obj8(g, OBJ_STATE, 2u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        player_end_scene_wait(g);
        start_anim(g, 0u);
        uint8_t index = 0u;
        if (ram8(g, WRAM_BOSS_MUSIC_ON) == 0u) {
            index = (uint8_t)g->y;
        } else {
            set_a8(g, 0x1Au);
            sound_play_song_long(g);
            index = (uint8_t)g->y;
        }
        set_obj16(g, 0x36u, ram16(g, WRAM_CAMERA_X) + 0x0010u);
        index_2 = index;
    }
    g->y = index_2;
}

ROUTINE(unused_hornet_run) {
    end_if_player_dead(g);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: unused_hornet_nothing(g); break;
    case 2u: unused_hornet_knocked_back(g); break;
    default: break;
    }
    hurt_player_on_touch(g);
    if (ram8(g, WRAM_PLAYER_HEALTH) == 0u) {
        set_obj8(g, OBJ_INVULNERABLE, 1u);
    }
    take_shot_hits(g);
    if (!g->z) {
        play_sound_here(g, 0x21u);
        set_obj8(g, 0x3Eu, ram8(g, WRAM_HIT_SHOT_TYPE));
        if ((obj8(g, OBJ_HEALTH) & 0x7Fu) == 0u) {
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xBFu);
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | ram8(g, WRAM_HIT_SIDE));
            set_obj8(g, OBJ_STATE, 0x0Cu);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            set_obj8(g, OBJ_STEP, 0u);
            set_obj8(g, 0x3Cu, 0u);
            set_obj8(g, 0x3Du, 0u);
            set_ram8(g, WRAM_SCENE_RUNNING, 1u);
            draw_on_screen(g);
            return;
        }
        set_obj8(g, 0x38u, 0x3Cu);
    }
    unused_hornet_blink(g);
    draw_on_screen(g);
}

ROUTINE(unused_hornet_nothing) {
    (void)g;
}

static void stop_at_wall(Game *g) {
    if (touching(g, 3u)) {
        stop_x(g);
    }
}

ROUTINE(unused_hornet_knocked_back) {
    g->x = obj8(g, OBJ_STEP);
    switch (g->x) {
    case 0u: unused_hornet_knocked_back_start(g); break;
    case 2u: unused_hornet_knocked_back_fall(g); break;
    case 4u: unused_hornet_knocked_back_land(g); break;
    default: break;
    }
}

ROUTINE(unused_hornet_knocked_back_start) {
    next_step(g, 2u);
    face_player_side(g, left_of_player(g));
    set_obj16(g, OBJ_X_SPEED, mirrored(g) ? 0xFF00u : 0x0100u);
    set_obj16(g, OBJ_Y_SPEED, 0x0221u);
    hitbox(g, UNUSED_HORNET_START_DATA);
    start_anim(g, 0x0Au);
    unused_hornet_knocked_back_fall(g);
}

ROUTINE(unused_hornet_knocked_back_fall) {
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    move_fall(g);
    collide_terrain(g);
    if (touching(g, 4u)) {
        stop_y(g);
        next_step(g, 4u);
    } else {
        stop_at_wall(g);
    }
    step_anim(g);
}

ROUTINE(unused_hornet_knocked_back_land) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        start_anim(g, 9u);
        index = (uint8_t)g->y;
    }
    g->y = index;
    step_anim(g);
}

ROUTINE(unused_hornet_defeat) {
    g->x = obj8(g, 0x3Cu);
    switch (obj8(g, 0x3Cu)) {
    case 0u: unused_hornet_defeat_start(g); break;
    case 2u: unused_hornet_defeat_explode(g); break;
    case 4u: unused_hornet_defeat_end(g); break;
    case 6u: unused_hornet_special_defeat(g); break;
    default: break;
    }
}

ROUTINE(unused_hornet_defeat_start) {
    set_obj8(g, 0x34u, 0u);
    set_obj8(g, 0x3Du, 0u);
    set_ram8(g, WRAM_FIXED_RED, 0u);
    set_ram8(g, WRAM_FIXED_GREEN, 0u);
    set_ram8(g, WRAM_FIXED_BLUE, 0u);
    set_obj8(g, 0x3Cu, 2u);
    start_anim(g, 0x0Au);
}

ROUTINE(unused_hornet_defeat_explode) {
    if ((obj8(g, 0x34u) & 0x80u) != 0u) {
        set_obj8(g, 0x3Cu, 4u);
        unused_hornet_defeat_end(g);
        return;
    }
    boss_explode(g);
    step_anim(g);
}

ROUTINE(unused_hornet_defeat_end) {
    uint16_t second = g->y;
    check_stage_12(g);
    uint8_t index = 0u;
    if (g->z) {
        end_rematch(g);
        set_ram8(g, WRAM_REMATCHES_WON, ram8(g, WRAM_REMATCHES_WON) | 1u);
        index = (uint8_t)g->y;
    } else {
        set_ram8(g, WRAM_WEAPON_ENERGY + 2u, 0xFFu);
        add_ram8(g, WRAM_STAGE_END, 1);
        index = second;
    }
    remove_object(g);
    g->y = index;
}

ROUTINE(unused_hornet_special_defeat) {
    g->x = obj8(g, 0x3Du);
    switch (obj8(g, 0x3Du)) {
    case 0u: unused_hornet_special_defeat_start(g); break;
    case 2u: unused_hornet_special_defeat_wait(g); break;
    case 4u: unused_hornet_special_defeat_fall(g); break;
    case 6u: unused_hornet_special_defeat_pause(g); break;
    case 8u: unused_hornet_special_defeat_stagger(g); break;
    case 0x0Au: unused_hornet_special_defeat_slide(g); break;
    case 0x0Cu: unused_hornet_special_defeat_finish(g); break;
    default: break;
    }
}

ROUTINE(unused_hornet_special_defeat_start) {
    set_obj8(g, CUT_PHASE, 2u);
    start_anim(g, 0x0Au);
    set_obj16(g, OBJ_X_SPEED, negate16(obj16(g, OBJ_X_SPEED)));
    stop_y(g);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_ram8(g, WRAM_SCENE_RUNNING, 1u);
    unused_hornet_special_defeat_wait(g);
}

ROUTINE(unused_hornet_special_defeat_wait) {
    set_a8(g, obj8(g, OBJ_SUB_STATE));
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        boss_explode(g);
        return;
    }
    set_obj8(g, CUT_PHASE, 4u);
    set_ram8(g, WRAM_SCENE_RUNNING, 1u);
    unused_hornet_special_defeat_fall(g);
}

ROUTINE(unused_hornet_special_defeat_fall) {
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0xFFu);
    move_fall(g);
    collide_terrain(g);
    if (touching(g, 4u)) {
        stop_y(g);
        set_obj8(g, CUT_PHASE, 6u);
        start_anim(g, 0u);
        set_obj8(g, COUNT, 0x1Eu);
    }
    stop_at_wall(g);
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(unused_hornet_special_defeat_pause) {
    add_obj8(g, 0x3Au, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x3Au) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x3Du, 8u);
        start_anim(g, 9u);
        index = (uint8_t)g->y;
    }
    draw_on_screen(g);
    g->y = index;
}

ROUTINE(unused_hornet_special_defeat_stagger) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x3Du, 0x0Au);
        start_anim(g, 0x0Bu);
        set_obj16(g, OBJ_Y_SPEED, 0u);
        uint16_t value = 0u;
        if ((obj16(g, OBJ_GROUP) & 0x4000u) == 0u) {
            value = 0x0010u;
        } else {
            value = 0xFFF0u;
        }
        set_obj16(g, OBJ_X_SPEED, value);
        set_obj8(g, 0x3Au, 0x3Cu);
        index = (uint8_t)g->y;
    }
    g->y = index;
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(unused_hornet_special_defeat_slide) {
    add_obj8(g, 0x3Au, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x3Au) != 0u) {
        index = (uint8_t)g->y;
    } else {
        start_anim(g, 0x0Au);
        set_obj8(g, 0x3Du, 0x0Cu);
        index = (uint8_t)g->y;
    }
    move_object(g);
    g->y = index;
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(unused_hornet_special_defeat_finish) {
    if ((obj8(g, 0x34u) & 0x80u) != 0u) {
        unused_hornet_defeat_end(g);
        return;
    }
    boss_explode(g);
    move_object(g);
    step_anim(g);
}

ROUTINE(unused_hornet_blink) {
    if (obj8(g, 0x38u) != 0u) {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
        if (((ram8(g, WRAM_FRAME_COUNTER) >> 1) & 1u) != 0u) {
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
        }
        add_obj8(g, 0x38u, -1);
        if (obj8(g, 0x38u) == 0u) {
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
        }
    }
}

ROUTINE(unused_hornet_change_step_at_random) {
    add_obj8(g, COUNT, 1);
    set_a8(g, obj8(g, COUNT));
    if (obj8(g, COUNT) != 0x0Au) {
        return;
    }
    set_obj8(g, COUNT, 0u);
    random(g);
    if ((uint8_t)(g->a - 0xC0u) < 0x80u) {
        return;
    }
    next_step(g, obj8(g, OBJ_STEP) == 6u ? 0x0Au : 6u);
}
