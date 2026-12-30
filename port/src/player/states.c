#include "player/common.h"

#define TILE_LADDER_TOP 0x13u
#define TILE_SOLID 0x33u
#define TILE_LADDER_FOOT 0x3Bu
#define TILE_SPIKES 0x3Eu
#define TILE_DEATH 0x3Fu
#define SLIPPERY_WALL 0x36u
#define ARMOUR_LEGS_AND_BODY 0x0Au
#define CONTACT_WALL 0x80u
#define FRAME_FIRES 0x40u
#define FRAME_TAKES_NEXT_SHOT 0x10u
#define WANTS_SECOND_SHOT 0x02u
#define SHOT_COMBO_OVER 0x04u
#define ARMOUR_PIECES 0x0AE8u
#define SHOT_MUZZLE 0x3Cu
#define PLAYER_GOT_WEAPON 0x8Cu
#define LEAVE_TARGET_X 0x1E5Du
#define STAGE_CLEAR_FLAG 0x1F39u
#define SAVED_WINDOW WRAM_SAVED_WINDOW_SETTINGS
#define SAVED_HDMA (SAVED_WINDOW + 0x0Cu)
#define HDMA_PAUSE_FIRST 0x31u

static void next_step(Game *g) {
    set_obj8(g, PLAYER_STEP, 2u);
}

static void go_to_step(Game *g, uint8_t step) {
    set_obj8(g, PLAYER_STEP, step);
}

static uint8_t phase(Game *g) {
    g->x = obj8(g, PLAYER_STEP);
    return (uint8_t)g->x;
}

static void narrow_x(Game *g) {
    g->x &= 0xFFu;
}

static uint16_t ahead_of_camera(const Game *g, uint16_t across) {
    return (uint16_t)(ram16(g, WRAM_CAMERA_X) + across);
}

static uint16_t on_screen_x(const Game *g) {
    return (uint16_t)(obj16(g, PLAYER_X) - ram16(g, WRAM_CAMERA_X));
}

static uint16_t distance(uint16_t from, uint16_t to) {
    uint16_t gap = (uint16_t)(from - to);
    return (gap & 0x8000u) ? (uint16_t)(0u - gap) : gap;
}

static bool new_effect(Game *g, uint8_t type) {
    find_effect_slot(g);
    if (!g->z) {
        return false;
    }
    activate_slot(g);
    set_field8(g, g->x, OBJ_TYPE, type);
    return true;
}

ROUTINE(update_player) {
    uint16_t second = g->y;
    uint16_t own_page = g->dp;
    g->dp = 0x09D8u;
    slope_to_facing_frame(g);
    set_obj8(g, PLAYER_SLOPE, (uint8_t)g->a);
    set_obj8(g, PLAYER_SOLID_SIDES, obj8(g, PLAYER_TERRAIN_TOUCH) | obj8(g, PLAYER_CONTACT));
    set_obj8(g, PLAYER_HURT_OFF, (ram8(g, WRAM_SCENE_RUNNING) | obj8(g, PLAYER_INVULNERABLE)) | obj8(g, PLAYER_CONTACT_IMMUNE));
    set_water_gravity(g);
    g->y = (uint8_t)second;
    check_water_tile(g);
    splash_at_feet(g);
    splash_on_head(g);
    spawn_drips(g);
    set_obj16(g, PLAYER_PAD_PRESSED_COPY, obj16(g, PLAYER_PAD_PRESSED));
    uint16_t value = (obj16(g, PLAYER_SCENE_PAD_HELD) | obj16(g, PLAYER_SCENE_PAD_PRESSED)) & 0x4000u;
    if (value != 0u) {
        set_obj16(g, PLAYER_PAD_HELD, obj16(g, PLAYER_PAD_HELD) & (value ^ 0xFFFFu));
        set_obj16(g, PLAYER_PAD_PRESSED, obj16(g, PLAYER_PAD_PRESSED) & (value ^ 0xFFFFu));
        set_obj16(g, PLAYER_PAD_PRESSED_COPY, obj16(g, PLAYER_PAD_PRESSED_COPY) & (value ^ 0xFFFFu));
    }
    set_obj16(g, PLAYER_PAD_HELD, obj16(g, PLAYER_PAD_HELD) | obj16(g, PLAYER_SCENE_PAD_HELD));
    set_obj16(g, PLAYER_PAD_PRESSED, obj16(g, PLAYER_PAD_PRESSED) | obj16(g, PLAYER_SCENE_PAD_PRESSED));
    g->a = obj16(g, PLAYER_SCENE_PAD_PRESSED);
    switch_weapon(g);
    hold_fire_for_parasitic_bomb(g);
    hold_fire_for_tornado_fang(g);
    g->x = obj8(g, PLAYER_STATE);
    switch (obj8(g, PLAYER_STATE)) {
    case 0u: player_start(g); break;
    case 2u: player_run(g); break;
    default: break;
    }
    uint16_t second_2 = g->y;
    check_water_line(g);
    if (obj8(g, PLAYER_SCENE_HOLD) == 0u && obj8(g, PLAYER_SUB_STATE) != 0x6Eu && obj8(g, PLAYER_SUB_STATE) != 0x70u && obj8(g, PLAYER_SUB_STATE) != 0x72u) {
        slow_push(g);
        apply_push(g);
        slow_ice_slide(g);
        apply_ice_slide(g);
    }
    set_obj16(g, PLAYER_SCENE_PAD_HELD, 0u);
    set_obj16(g, PLAYER_SCENE_PAD_PRESSED, 0u);
    set_obj8(g, PLAYER_CONTACT, 0u);
    set_obj8(g, PLAYER_LAST_SLOPE, obj8(g, PLAYER_SLOPE));
    spawn_breath(g);
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if ((ram8(g, WRAM_RIDE_ARMOUR_FLAGS) & 0x40u) == 0u && obj8(g, PLAYER_TILE_SET) == obj8(g, PLAYER_LAST_TILE_SET) && (obj8(g, PLAYER_FRAME) & 0x7Fu) == obj8(g, PLAYER_LOADED_FRAME)) {
        index = (uint8_t)g->x;
        index_2 = second_2;
    } else {
        load_frame_tiles(g);
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    }
    set_obj8(g, PLAYER_LAST_TILE_SET, obj8(g, PLAYER_TILE_SET));
    set_obj8(g, PLAYER_LOADED_FRAME, obj8(g, PLAYER_FRAME) & 0x7Fu);
    set_obj8(g, PLAYER_SHOT_FLAGS, obj8(g, PLAYER_SHOT_FLAGS) & 0xF7u);
    set_obj8(g, OBJ_ANIM_FLAGS, 0u);
    set_obj8(g, PLAYER_ATTR, ((obj8(g, PLAYER_ATTR) & 0x0Fu) | obj8(g, PLAYER_LOOK)) | obj8(g, PLAYER_FACING));
    g->dp = own_page;
    g->x = index;
    g->y = index_2;
}

static void enter_opening_stage(Game *g) {
    if (ram8(g, WRAM_CHECKPOINT) == 0u) {
        set_obj8(g, PLAYER_SUB_STATE, 0x5Au);
        set_obj8(g, PLAYER_VISIBLE, 0u);
    } else if (ram8(g, WRAM_CHECKPOINT) == 4u) {
        if (ram8(g, WRAM_ENDING_STARTED) == 1u) {
            set_obj8(g, PLAYER_LOOK, 0x30u);
            enter_state(g, 0x7Au);
        } else {
            enter_state(g, 0x64u);
        }
    }
}

static bool enter_stage(Game *g) {
    if (ram8(g, WRAM_STAGE) == 0u) {
        enter_opening_stage(g);
        return true;
    }
    if (ram8(g, WRAM_STAGE) != 0x0Cu || ram8(g, WRAM_CHECKPOINT) != 7u) {
        return true;
    }
    set_obj8(g, PLAYER_VISIBLE, 0u);
    add_obj8(g, PLAYER_SCENE_HOLD, 1);
    set_ram8(g, WRAM_HEALTH_BAR_STATE, 4u);
    add_obj8(g, PLAYER_CHARGE_OFF, 1);
    enter_state(g, 0x18u);
    return false;
}

static void start_armour_pieces(Game *g) {
    uint8_t armour = ram8(g, WRAM_ARMOUR);
    set_obj8(g, PLAYER_SPRITE_SET, (armour & 1u) != 0u ? 0x18u : 0u);
    uint16_t slot = ARMOUR_PIECES;
    for (uint8_t piece = 0u; piece < 3u; piece++) {
        if (((armour >> (piece + 1u)) & 1u) != 0u) {
            set_field8(g, slot, OBJ_ACTIVE, field8(g, slot, OBJ_ACTIVE) + 1u);
            set_field8(g, slot, OBJ_TYPE, 0u);
            set_field8(g, slot, OBJ_STATE, 0u);
            set_field8(g, slot, OBJ_PARAM, piece);
            set_field8(g, slot, OBJ_GROUP, 0x5Du);
        }
        slot += 0x20u;
    }
    g->x = (uint8_t)slot;
    g->y = 3u;
}

static void reset_player_fields(Game *g) {
    set_ram8(g, WRAM_PLAYER_FLAGS, 0u);
    set_obj8(g, PLAYER_FIRST_SHOT_READY, 0u);
    set_obj8(g, PLAYER_SECOND_SHOT_READY, 0u);
    set_obj8(g, PLAYER_SABRE_READY, 0u);
    set_obj8(g, PLAYER_HEAL_TIMER, 0u);
    set_obj8(g, PLAYER_HEAL_TIMER + 1u, 0u);
    set_obj8(g, PLAYER_NEXT_ACTION, 0u);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, PLAYER_TILE_BASE, 0u);
    set_obj8(g, PLAYER_LOW_HEALTH_POSE, 0u);
    set_obj8(g, PLAYER_TERRAIN_OFF, 0u);
    set_obj8(g, PLAYER_REPEAT_FIRE_TIMER, 4u);
    set_obj8(g, PLAYER_X_SUB, 0u);
    set_obj8(g, PLAYER_Y_SUB, 0u);
    set_obj8(g, PLAYER_SHOOT_POSE_OFFSET, 0x50u);
    set_obj8(g, PLAYER_ACTION_ANIM_OFFSET, 0u);
    set_obj8(g, PLAYER_STATE, 2u);
    set_obj8(g, PLAYER_SUB_STATE, 0x22u);
}

static void place_at_start(Game *g) {
    place_player_at_checkpoint(g);
    set_obj16(g, PLAYER_PUSH_X_SPEED, 0u);
    set_obj16(g, PLAYER_LAST_X, obj16(g, PLAYER_X));
    set_obj16(g, PLAYER_LAST_Y, obj16(g, PLAYER_Y));
    set_obj16(g, PLAYER_MAX_FALL_SPEED, 0xFA80u);
    set_obj16(g, PLAYER_SLOPE_PUSH, 0u);
    set_obj16(g, PLAYER_ICE_SPEED, 0u);
}

ROUTINE(player_start) {
    set_obj8(g, PLAYER_CHARACTER, 0u);
    set_max_health(g);
    reset_player_fields(g);
    set_move_sprites(g);
    set_anim_here(g, 0x7Du);
    add_obj8(g, PLAYER_VISIBLE, 1);
    add_ram8(g, WRAM_WEAPON_SWITCH_OFF, 1);
    add_ram8(g, WRAM_PAUSE_OFF, 1);
    add_obj8(g, PLAYER_BIG_SHOT_COUNT, 1);
    if (!enter_stage(g)) {
        return;
    }
    set_obj8(g, PLAYER_ATTR, 2u);
    set_obj8(g, PLAYER_LOOK, rom8(g, HEART_TANK_START_LOOK + ram8(g, WRAM_STAGE)));
    set_obj8(g, PLAYER_CHARGE_FLASH_LEVEL, 0u);
    set_obj8(g, PLAYER_CHARGE_FLASH_TIMER, 0u);
    set_obj8(g, PLAYER_LAST_SLOPE, 0xFFu);
    set_obj8(g, PLAYER_CHARGE_FLASH_STEP, 0u);
    place_at_start(g);
    if (obj8(g, PLAYER_CHARACTER) != 0u) {
        g->x = 0x0030u;
        g->y = 0x00D2u;
        load_palette_set_at(g);
    }
    set_move_sprites(g);
    load_weapon_palette(g);
    set_standing_hitbox(g);
    set_obj8(g, PLAYER_INVULNERABLE, 0u);
    set_obj8(g, PLAYER_CONTACT_IMMUNE, 0u);
    set_obj8(g, PLAYER_HURT_OFF, 0u);
    set_obj8(g, PLAYER_COMBO_STEP_UNUSED, 0u);
    set_obj8(g, PLAYER_COMBO_TIMER_UNUSED, 0u);
    set_obj8(g, PLAYER_WEAPON_WAIT, 0u);
    set_obj8(g, PLAYER_SHOT_LIMIT, rom8(g, APPLY_MENU_WEAPON_PLAYER_SHOT_LIMIT + (obj8(g, PLAYER_WEAPON) >> 1)));
    set_obj8(g, PLAYER_FLOOR_SNAP_OFF, 8u);
    start_armour_pieces(g);
}

ROUTINE(player_run) {
    if (ram8(g, WRAM_STAGE_END) != 0u && (ram8(g, WRAM_STAGE_END) & 0x80u) == 0u && obj8(g, PLAYER_SUB_STATE) != 0x1Au && obj8(g, PLAYER_HEALTH) != 0u) {
        set_a8(g, 0x1Au);
        g->x = (uint8_t)g->x;
        g->y = (uint8_t)g->y;
        player_set_state(g);
        return;
    }
    if (obj8(g, PLAYER_BLINK_TIMER) != 0u) {
        set_obj8(g, PLAYER_VISIBLE, obj8(g, PLAYER_BLINK_TIMER) & 1u);
        if (obj8(g, PLAYER_SUB_STATE) != 0x18u) {
            add_obj8(g, PLAYER_BLINK_TIMER, -1);
            if (obj8(g, PLAYER_BLINK_TIMER) == 0u) {
                set_obj8(g, PLAYER_VISIBLE, 1u);
                set_obj8(g, PLAYER_INVULNERABLE, 0u);
            }
        }
    }
    if (obj8(g, PLAYER_WALL_DASH_TIMER) != 0u) {
        add_obj8(g, PLAYER_WALL_DASH_TIMER, -1);
    }
    update_hyper_charge(g);
    update_charge(g);
    check_dash_tap(g);
    check_dash_button(g);
    uint16_t second = g->y;
    check_low_health(g);
    bool flag_2 = false;
    uint8_t index_2 = 0u;
    if ((obj8(g, PLAYER_FORCED_STATE) & 0x80u) == 0u) {
        flag_2 = g->c;
        index_2 = second;
    } else {
        check_forced_state(g);
        if (g->z) {
            flag_2 = g->c;
            index_2 = second;
        } else {
            uint8_t forced_state = obj8(g, PLAYER_FORCED_STATE);
            bool flag = false;
            uint8_t index = 0u;
            if (forced_state != 0xECu) {
                set_a8(g, obj8(g, PLAYER_FORCED_STATE) & 0x7Fu);
                player_set_state(g);
                if ((obj8(g, PLAYER_SCENE_FLAGS) & 0x80u) == 0u) {
                    flag = forced_state >= 0xECu;
                    index = second;
                } else {
                    set_obj8(g, PLAYER_SCENE_FLAGS, obj8(g, PLAYER_SCENE_FLAGS) & 0x7Fu);
                    set_obj8(g, PLAYER_STEP, obj8(g, PLAYER_FORCED_STEP));
                    flag = forced_state >= 0xECu;
                    index = second;
                }
            } else {
                g->c = forced_state >= 0xECu;
                show_shoot_pose(g);
                flag = g->c;
                index = (uint8_t)g->y;
            }
            set_obj8(g, PLAYER_FORCED_STATE, 0u);
            flag_2 = flag;
            index_2 = index;
        }
    }
    g->c = flag_2;
    heal_while_standing(g);
    g->x = obj8(g, PLAYER_SUB_STATE);
    g->y = index_2;
    switch (obj8(g, PLAYER_SUB_STATE)) {
    case 0u: player_stand(g); break;
    case 2u: player_walk_start(g); break;
    case 4u: player_walk(g); break;
    case 6u: player_jump(g); break;
    case 8u: player_fall(g); break;
    case 0x0Au: player_land(g); break;
    case 0x0Cu: player_die(g); break;
    case 0x0Eu: player_hurt(g); break;
    case 0x10u: player_wall_kick(g); break;
    case 0x12u: player_wall_slide(g); break;
    case 0x14u: player_dash(g); break;
    case 0x16u: player_held_still(g); break;
    case 0x18u: player_hold_state(g); break;
    case 0x1Au: player_leave_stage(g); break;
    case 0x1Cu: player_in_grab(g); break;
    case 0x1Eu:
    case 0x46u: player_scene_wait(g); break;
    case 0x20u: player_dash_end(g); break;
    case 0x22u: player_arrive(g); break;
    case 0x24u: player_ladder_grab(g); break;
    case 0x26u: player_ladder_climb_off(g); break;
    case 0x28u: player_ladder_climb_down(g); break;
    case 0x2Au: player_ladder(g); break;
    case 0x2Cu: player_ride_armour(g); break;
    case 0x2Eu: player_no_state_2e(g); break;
    case 0x30u: player_no_state_30(g); break;
    case 0x32u: player_no_state_32(g); break;
    case 0x34u: player_teleport_out(g); break;
    case 0x36u: player_no_state_36(g); break;
    case 0x38u: player_weapon_pose(g); break;
    case 0x3Au: player_scene_walk(g); break;
    case 0x3Cu: player_no_state_3c(g); break;
    case 0x3Eu: player_no_state_3e(g); break;
    case 0x40u: player_new_power(g); break;
    case 0x42u: player_no_state_42(g); break;
    case 0x44u: player_no_state_44(g); break;
    case 0x48u: player_water_jump(g); break;
    case 0x4Au: player_first_shot(g); break;
    case 0x4Cu: player_second_shot(g); break;
    case 0x4Eu: player_air_first_shot(g); break;
    case 0x50u: player_air_second_shot(g); break;
    case 0x52u: player_no_state_52(g); break;
    case 0x54u: player_air_dash(g); break;
    case 0x56u: player_air_dash_end(g); break;
    case 0x58u: player_no_state_58(g); break;
    case 0x5Au: player_intro(g); break;
    case 0x5Cu: player_sabre(g); break;
    case 0x5Eu: player_air_sabre(g); break;
    case 0x60u: player_no_state_60(g); break;
    case 0x62u: player_no_state_62(g); break;
    case 0x64u: player_ending_walk(g); break;
    case 0x66u: player_walk_to_x(g); break;
    case 0x68u: player_up_dash(g); break;
    case 0x6Au: player_up_dash_end(g); break;
    case 0x6Cu: show_shoot_pose(g); break;
    case 0x6Eu: player_gravity_well(g); break;
    case 0x70u: player_ray_splasher(g); break;
    case 0x72u: player_triad_thunder(g); break;
    case 0x74u: player_knocked_down(g); break;
    case 0x76u: player_swap(g); break;
    case 0x78u: player_radar(g); break;
    case 0x7Au: player_ending_stand(g); break;
    default: break;
    }
    set_obj8(g, PLAYER_SHOT_CONTROL, obj8(g, PLAYER_SHOT_CONTROL) & 0xD6u);
    if (obj8(g, PLAYER_NEXT_ACTION) == 0u) {
        return;
    }
    uint8_t action = (uint8_t)(obj8(g, PLAYER_NEXT_ACTION) - 2u);
    set_obj8(g, PLAYER_NEXT_ACTION, 0u);
    g->x = action;
    switch (action) {
    case 0u: player_to_gravity_well(g); break;
    case 2u: player_to_ray_splasher(g); break;
    case 4u: player_to_triad_thunder(g); break;
    case 6u: player_to_sabre(g); break;
    default: break;
    }
}

ROUTINE(player_arrive) {
    switch (phase(g)) {
    case 0u: player_arrive_begin(g); break;
    case 2u: player_arrive_drop(g); break;
    case 4u: player_arrive_pose(g); break;
    default: break;
    }
}

ROUTINE(player_arrive_drop) {
    if (obj8(g, PLAYER_TERRAIN_OFF) != 0u) {
        count_down(g, PLAYER_TERRAIN_OFF);
    }
    if (on_floor(g)) {
        go_to_step(g, 4u);
        set_obj8(g, PLAYER_TERRAIN_OFF, 0u);
        set_anim_here(g, 0x7Eu);
        return;
    }
    player_move(g);
}

ROUTINE(player_die) {
    switch (phase(g)) {
    case 0u: player_die_begin(g); break;
    case 2u: player_die_wait(g); break;
    case 4u: player_die_fade_white(g); break;
    case 6u: player_die_done(g); break;
    default: break;
    }
}

ROUTINE(player_die_done) {
    (void)g;
}

ROUTINE(player_scene_wait) {
    switch (phase(g)) {
    case 0u: player_scene_wait_begin(g); break;
    case 2u: player_scene_wait_fall(g); break;
    case 4u: player_scene_wait_stand(g); break;
    default: break;
    }
}

ROUTINE(player_first_shot_done) {
    (void)g;
}

ROUTINE(player_second_shot) {
    switch (phase(g)) {
    case 0u: player_second_shot_begin(g); break;
    case 2u: player_second_shot_step(g); break;
    case 4u: player_second_shot_done(g); break;
    default: break;
    }
}

static uint8_t second_shot_pose(Game *g, uint8_t plain, uint8_t queued) {
    uint8_t pose = plain;
    if (obj8(g, PLAYER_MOVE_FLAGS) & 0x02u) {
        clear_bits(g, PLAYER_MOVE_FLAGS, 0x02u);
        pose = queued;
    }
    g->x = pose;
    return (uint8_t)(pose + obj8(g, PLAYER_DOUBLE_SHOT_PHASE));
}

ROUTINE(player_second_shot_begin) {
    next_step(g);
    set_bits(g, PLAYER_SHOT_FLAGS, 0x01u);
    set_anim_here(g, second_shot_pose(g, 0x36u, 0x2Au));
    set_obj8(g, PLAYER_DOUBLE_SHOT_PHASE, 0u);
    player_second_shot_step(g);
}

ROUTINE(player_second_shot_done) {
    (void)g;
}

static bool new_bike_part(Game *g, uint32_t which) {
    if (!new_effect(g, 0x14u)) {
        return false;
    }
    set_field8(g, g->x, OBJ_PARAM, ram8(g, which));
    return true;
}

ROUTINE(spawn_bike_parts) {
    if (new_bike_part(g, 0u)) {
        new_bike_part(g, 1u);
    }
    narrow_x(g);
    set_obj16(g, PLAYER_X, ahead_of_camera(g, 0xFFE0u));
    set_obj16(g, PLAYER_Y, (uint16_t)(ram16(g, WRAM_CAMERA_Y) + 0x0093u));
    set_obj16(g, PLAYER_Y_SPEED, 0x0100u);
    set_obj16(g, PLAYER_Y_ACCEL, 0x0040u);
    set_obj8(g, PLAYER_SCENE_TIMER, 2u);
}

ROUTINE(player_air_second_shot) {
    switch (phase(g)) {
    case 0u: air_second_shot_begin(g); break;
    case 2u: air_second_shot_step(g); break;
    case 4u: air_second_shot_done(g); break;
    default: break;
    }
}

ROUTINE(air_second_shot_done) {
    (void)g;
}

ROUTINE(player_no_state_52) {
    (void)g;
}

ROUTINE(player_leave_stage) {
    switch (phase(g)) {
    case 0x0u: leave_stage_begin(g); break;
    case 0x2u: leave_stage_fall(g); break;
    case 0x4u: leave_stage_walk(g); break;
    case 0x6u: leave_stage_music(g); break;
    case 0x8u: leave_stage_wait(g); break;
    case 0xAu: leave_stage_weapon(g); break;
    case 0xCu: leave_stage_pose(g); break;
    case 0xEu: leave_stage_rise(g); break;
    default: break;
    }
}

static bool skips_weapon_get(Game *g) {
    uint8_t stage = ram8(g, WRAM_STAGE);
    return ram8(g, STAGE_CLEAR_FLAG) == 0u || ram8(g, WRAM_FINAL_STAGE) == 5u || stage == 0x0Cu
        || (stage < 9u && ram8(g, WRAM_SKIP_WEAPON_GET) != 0u);
}

static void leave_centre_reached(Game *g) {
    go_to_step(g, 6u);
    if (skips_weapon_get(g)) {
        set_obj8(g, PLAYER_SCENE_TIMER, 0x20u);
        set_obj8(g, PLAYER_GOT_WEAPON, 0u);
    } else {
        set_obj8(g, PLAYER_SCENE_TIMER, 0xF8u);
        set_obj8(g, PLAYER_GOT_WEAPON, 1u);
    }
    set_anim_here(g, 0x50u);
}

ROUTINE(leave_stage_check_centre) {
    uint16_t gap = distance((uint16_t)(obj16(g, PLAYER_X) - ram16(g, LEAVE_TARGET_X)), 0x0080u);
    if (((uint16_t)(gap - 2u) & 0x8000u) == 0u) {
        leave_stage_walk_step(g);
        return;
    }
    leave_centre_reached(g);
}

ROUTINE(leave_stage_walk_step) {
    player_step_anim(g);
    player_move_x(g);
}

static void start_leave_pose(Game *g) {
    go_to_step(g, 0x0Cu);
    set_obj8(g, PLAYER_TERRAIN_OFF, 0x0Cu);
    set_anim_here(g, 0x7Fu);
}

ROUTINE(leave_stage_wait) {
    uint16_t timer = (uint16_t)(obj16(g, PLAYER_SCENE_TIMER) - 1u);
    set_obj16(g, PLAYER_SCENE_TIMER, timer);
    if (timer != 0u) {
        return;
    }
    if (skips_weapon_get(g)) {
        start_leave_pose(g);
        return;
    }
    go_to_step(g, 0x0Au);
    set_anim_here(g, 0x84u);
}

ROUTINE(player_no_state_2e) {
    (void)g;
}

ROUTINE(player_no_state_3c) {
    (void)g;
}

ROUTINE(player_no_state_30) {
    (void)g;
}

ROUTINE(player_no_state_3e) {
    (void)g;
}

ROUTINE(player_new_power) {
    switch (phase(g)) {
    case 0u: new_power_begin(g); break;
    case 2u: new_power_wait(g); break;
    case 4u: new_power_shoot(g); break;
    default: break;
    }
}

ROUTINE(ending_walk_done) {
    (void)g;
}

ROUTINE(player_no_state_32) {
    (void)g;
}

ROUTINE(player_teleport_out) {
    switch (phase(g)) {
    case 0u: teleport_out_begin(g); break;
    case 2u: teleport_out_pose(g); break;
    case 4u: teleport_out_rise(g); break;
    default: break;
    }
}

ROUTINE(player_no_state_36) {
    (void)g;
}

ROUTINE(scene_walk_step) {
    if (distance(on_screen_x(g), 0x0030u) < 2u) {
        go_to_step(g, 8u);
        set_anim_here(g, 0x50u);
        set_obj8(g, PLAYER_FACING, 0x40u);
        return;
    }
    player_move_x(g);
    player_step_anim(g);
}

ROUTINE(scene_walk_done) {
    (void)g;
}

ROUTINE(player_stand) {
    g->x = obj8(g, PLAYER_STEP);
    switch (g->x) {
    case 0u: player_stand_start(g); break;
    case 2u: player_stand_wait(g); break;
    default: break;
    }
}

ROUTINE(player_stand_start) {
    set_obj8(g, PLAYER_STEP, 2u);
    set_obj8(g, PLAYER_SHOT_FLAGS, obj8(g, PLAYER_SHOT_FLAGS) & 0xFEu);
    set_obj8(g, PLAYER_AIR_DASH_READY, obj8(g, PLAYER_AIR_DASH_READY) | 1u);
    set_obj8(g, PLAYER_SCENE_FLAGS, obj8(g, PLAYER_SCENE_FLAGS) & 0xEFu);
    set_standing_hitbox(g);
    set_state_speed(g);
    player_set_run_speed(g);
    set_move_sprites(g);
    set_a8(g, obj8(g, PLAYER_SHOOT_POSE_OFFSET) + obj8(g, PLAYER_LOW_HEALTH_POSE));
    player_set_anim(g);
}

ROUTINE(player_stand_wait) {
    if ((obj8(g, PLAYER_SOLID_SIDES) & 4u) == 0u) {
        player_to_fall(g);
        return;
    }
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (obj8(g, PLAYER_SHOT_LEVEL) == 0u && (obj8(g, PLAYER_PAD_PRESSED + 1u) & 0x40u) == 0u) {
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    } else {
        set_a8(g, obj8(g, PLAYER_LOW_HEALTH_POSE));
        shoot_standing(g);
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    }
    uint8_t index_3 = 0u;
    uint8_t index_4 = 0u;
    if ((obj8(g, PLAYER_PAD_PRESSED + 1u) & 0x80u) == 0u) {
        index_3 = index;
        index_4 = index_2;
    } else {
        check_ceiling(g);
        if (!g->c) {
            player_to_jump(g);
            return;
        }
        index_3 = (uint8_t)g->x;
        index_4 = (uint8_t)g->y;
    }
    if (obj8(g, PLAYER_NEXT_FACING) != 0u) {
        add_obj8(g, PLAYER_NEXT_FACING, -1);
    }
    read_facing(g);
    uint8_t index_5 = 0u;
    uint8_t index_6 = 0u;
    if (g->z) {
        index_5 = index_3;
        index_6 = index_4;
    } else {
        check_wall_ahead(g);
        uint16_t slot = g->x;
        uint16_t second = g->y;
        if (g->c) {
            index_5 = (uint8_t)g->x;
            index_6 = (uint8_t)g->y;
        } else {
            set_a8(g, 2u);
            player_set_state(g);
            if (obj8(g, PLAYER_NEXT_FACING) != 0u) {
                set_a8(g, 4u);
                player_set_state(g);
                return;
            }
            index_5 = slot;
            index_6 = second;
        }
    }
    uint8_t index_7 = 0u;
    if ((obj8(g, PLAYER_PAD_HELD + 1u) & 4u) == 0u) {
        index_7 = index_6;
    } else {
        set_obj8(g, PLAYER_PROBE_X, 0u);
        uint8_t value = 0u;
        if (obj8(g, PLAYER_CHARACTER) == 0u) {
            value = 0x18u;
        } else {
            value = 0x1Cu;
        }
        set_obj8(g, PLAYER_PROBE_Y, value);
        g->y = index_6;
        player_probe(g);
        if ((uint8_t)g->a == 0x13u) {
            set_a8(g, 0x28u);
            g->x = index_5;
            g->y = (uint8_t)g->y;
            player_set_state(g);
            return;
        }
        index_7 = (uint8_t)g->y;
    }
    uint8_t index_8 = 0u;
    if ((obj8(g, PLAYER_PAD_HELD + 1u) & 8u) == 0u) {
        index_8 = index_7;
    } else {
        g->y = index_7;
        check_ladder(g);
        if (g->z) {
            set_obj8(g, PLAYER_TIMER, 0x2Au);
            set_obj8(g, PLAYER_SLOPE_PUSH, 0u);
            set_obj8(g, PLAYER_SLOPE_PUSH + 1u, 0u);
            set_obj8(g, PLAYER_ICE_SPEED, 0u);
            set_obj8(g, PLAYER_ICE_SPEED + 1u, 0u);
            set_a8(g, 0x24u);
            g->x = index_5;
            g->y = (uint8_t)g->y;
            player_set_state(g);
            return;
        }
        index_8 = (uint8_t)g->y;
    }
    uint8_t shoot_pose_timer = obj8(g, PLAYER_SHOOT_POSE_TIMER);
    if ((shoot_pose_timer & 0x80u) == 0u) {
        add_obj8(g, PLAYER_SHOOT_POSE_TIMER, -1);
        if ((obj8(g, PLAYER_SHOOT_POSE_TIMER) & 0x80u) != 0u) {
            set_a8(g, obj8(g, PLAYER_LOW_HEALTH_POSE) + 0x50u);
            player_set_anim(g);
            set_obj8(g, PLAYER_SHOOT_POSE_OFFSET, 0x50u);
            return;
        }
    }
    g->x = shoot_pose_timer;
    g->y = index_8;
    player_step_anim(g);
}

ROUTINE(player_walk_start) {
    g->x = obj8(g, PLAYER_STEP);
    switch (g->x) {
    case 0u: player_walk_start_begin(g); break;
    case 2u: player_walk_start_wait(g); break;
    default: break;
    }
}

ROUTINE(player_walk_start_begin) {
    set_obj8(g, PLAYER_STEP, 2u);
    set_state_speed(g);
    set_obj8(g, PLAYER_TIMER, 5u);
    set_move_sprites(g);
    set_a8(g, obj8(g, PLAYER_SHOOT_POSE_OFFSET) + 0x24u);
    player_set_anim(g);
    player_walk_start_wait(g);
}

ROUTINE(player_walk_start_wait) {
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (obj8(g, PLAYER_SHOT_LEVEL) == 0u && (obj8(g, PLAYER_PAD_PRESSED + 1u) & 0x40u) == 0u) {
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    } else {
        set_a8(g, 0x24u);
        shoot_standing(g);
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    }
    uint8_t index_3 = 0u;
    uint8_t index_4 = 0u;
    if ((obj8(g, PLAYER_PAD_PRESSED + 1u) & 0x80u) == 0u) {
        index_3 = index;
        index_4 = index_2;
    } else {
        check_ceiling(g);
        if (!g->c) {
            player_to_jump(g);
            return;
        }
        index_3 = (uint8_t)g->x;
        index_4 = (uint8_t)g->y;
    }
    if ((obj8(g, PLAYER_SOLID_SIDES) & (obj8(g, PLAYER_PAD_HELD + 1u) & 3u)) != 0u) {
        g->x = index_3;
        g->y = index_4;
        player_to_stand(g);
        return;
    }
    if ((obj8(g, PLAYER_SOLID_SIDES) & 4u) == 0u) {
        g->x = index_3;
        g->y = index_4;
        player_to_fall(g);
        return;
    }
    read_facing(g);
    if (g->z) {
        g->x = index_3;
        g->y = index_4;
        player_to_stand(g);
        return;
    }
    add_obj8(g, PLAYER_TIMER, -1);
    if (obj8(g, PLAYER_TIMER) == 0u) {
        set_a8(g, 4u);
        g->x = index_3;
        g->y = index_4;
        player_set_state(g);
        return;
    }
    player_move_x(g);
    uint8_t shoot_pose_timer = obj8(g, PLAYER_SHOOT_POSE_TIMER);
    if ((shoot_pose_timer & 0x80u) == 0u) {
        add_obj8(g, PLAYER_SHOOT_POSE_TIMER, -1);
        if ((obj8(g, PLAYER_SHOOT_POSE_TIMER) & 0x80u) != 0u) {
            set_a8(g, 0x74u);
            player_set_anim(g);
            set_obj8(g, PLAYER_SHOOT_POSE_OFFSET, 0x50u);
            return;
        }
    }
    g->x = shoot_pose_timer;
    g->y = index_4;
    player_step_anim(g);
}

ROUTINE(player_walk) {
    g->x = obj8(g, PLAYER_STEP);
    switch (obj8(g, PLAYER_STEP)) {
    case 0u: player_walk_begin(g); break;
    case 2u: player_walk_step(g); break;
    default: break;
    }
}

ROUTINE(player_walk_begin) {
    set_obj8(g, PLAYER_STEP, 2u);
    player_set_run_speed(g);
    set_state_speed(g);
    set_move_sprites(g);
    set_a8(g, obj8(g, PLAYER_SHOOT_POSE_OFFSET) + 0x0Cu);
    player_set_anim(g);
    player_walk_step(g);
}

ROUTINE(player_walk_step) {
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (obj8(g, PLAYER_SHOT_LEVEL) == 0u && (obj8(g, PLAYER_PAD_PRESSED + 1u) & 0x40u) == 0u) {
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    } else {
        set_a8(g, 0x0Cu);
        shoot_while_moving(g);
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    }
    uint8_t index_3 = 0u;
    uint8_t index_4 = 0u;
    if ((obj8(g, PLAYER_PAD_PRESSED + 1u) & 0x80u) == 0u) {
        index_3 = index;
        index_4 = index_2;
    } else {
        check_ceiling(g);
        if (!g->c) {
            player_to_jump(g);
            player_jump(g);
            return;
        }
        index_3 = (uint8_t)g->x;
        index_4 = (uint8_t)g->y;
    }
    if ((obj8(g, PLAYER_SOLID_SIDES) & (obj8(g, PLAYER_PAD_HELD + 1u) & 3u)) != 0u) {
        set_obj8(g, PLAYER_NEXT_FACING, 0u);
        g->x = index_3;
        g->y = index_4;
        player_to_stand(g);
        return;
    }
    if ((obj8(g, PLAYER_SOLID_SIDES) & 4u) == 0u) {
        g->x = index_3;
        g->y = index_4;
        player_to_fall(g);
        return;
    }
    read_facing(g);
    if (g->z) {
        set_obj8(g, PLAYER_NEXT_FACING, 0x0Au);
        g->x = index_3;
        g->y = index_4;
        player_to_stand(g);
        return;
    }
    set_slope_speed(g);
    player_move_x(g);
    if ((obj8(g, PLAYER_SHOT_FLAGS) & 8u) != 0u && (ram8(g, WRAM_FRAME_COUNTER) & 1u) == 0u) {
        g->y = index_4;
        return;
    }
    set_a8(g, 0x5Cu);
    g->y = index_4;
    step_anim_or_end_shot(g);
}

ROUTINE(player_jump) {
    g->x = obj8(g, PLAYER_STEP);
    switch (g->x) {
    case 0u: player_jump_begin(g); break;
    case 2u: player_jump_rise(g); break;
    case 4u: player_jump_pause(g); break;
    default: break;
    }
}

ROUTINE(player_jump_begin) {
    set_obj8(g, PLAYER_STEP, 2u);
    set_air_speed(g);
    play_sound_centred(g, 8u);
    set_move_sprites(g);
    set_a8(g, obj8(g, PLAYER_SHOOT_POSE_OFFSET) + 1u);
    player_set_anim(g);
    player_jump_rise(g);
}

ROUTINE(player_jump_rise) {
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (obj8(g, PLAYER_SHOT_LEVEL) == 0u && (obj8(g, PLAYER_PAD_PRESSED + 1u) & 0x40u) == 0u) {
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    } else {
        set_a8(g, 1u);
        shoot_while_moving(g);
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    }
    if ((obj8(g, PLAYER_SOLID_SIDES) & 8u) != 0u) {
        g->x = index;
        g->y = index_2;
        player_to_fall(g);
        return;
    }
    set_obj8(g, PLAYER_X_SPEED, 0u);
    set_obj8(g, PLAYER_X_SPEED + 1u, 0u);
    set_obj8(g, PLAYER_X_ACCEL, 0u);
    set_air_speed(g);
    if ((obj8(g, PLAYER_Y_SPEED + 1u) & 0x80u) != 0u) {
        player_to_fall(g);
        g->y = index_2;
        player_fall(g);
        return;
    }
    if ((obj8(g, PLAYER_PAD_HELD + 1u) & 0x80u) == 0u) {
        player_to_fall(g);
        g->y = index_2;
        player_fall(g);
        return;
    }
    uint8_t index_3 = 0u;
    if ((obj8(g, PLAYER_PAD_HELD + 1u) & 8u) == 0u) {
        index_3 = index_2;
    } else {
        g->y = index_2;
        check_ladder(g);
        if (g->z) {
            set_obj8(g, PLAYER_TIMER, 0x2Au);
            set_obj8(g, PLAYER_SLOPE_PUSH, 0u);
            set_obj8(g, PLAYER_SLOPE_PUSH + 1u, 0u);
            set_obj8(g, PLAYER_ICE_SPEED, 0u);
            set_obj8(g, PLAYER_ICE_SPEED + 1u, 0u);
            set_a8(g, 0x24u);
            g->x = index;
            g->y = (uint8_t)g->y;
            player_set_state(g);
            return;
        }
        index_3 = (uint8_t)g->y;
    }
    player_move_brake(g);
    apply_push_speed(g);
    set_a8(g, 0x51u);
    g->x = index;
    g->y = index_3;
    step_anim_or_end_shot(g);
}

ROUTINE(player_jump_pause) {
    add_obj8(g, PLAYER_PAUSE_TIMER, -1);
    if (obj8(g, PLAYER_PAUSE_TIMER) == 0u) {
        set_obj8(g, PLAYER_STEP, 2u);
    }
}

ROUTINE(player_fall) {
    g->x = obj8(g, PLAYER_STEP);
    switch (g->x) {
    case 0u: player_fall_begin(g); break;
    case 2u: player_fall_step(g); break;
    default: break;
    }
}

ROUTINE(player_fall_begin) {
    set_move_sprites(g);
    set_obj8(g, PLAYER_STEP, 2u);
    if ((obj8(g, PLAYER_MOVE_FLAGS) & 4u) != 0u) {
        set_obj8(g, PLAYER_MOVE_FLAGS, obj8(g, PLAYER_MOVE_FLAGS) & 0xFBu);
        set_a8(g, 0x57u);
        player_set_anim(g);
        player_fall_step(g);
        return;
    }
    set_state_speed(g);
    set_a8(g, obj8(g, PLAYER_SHOOT_POSE_OFFSET) + 5u);
    player_set_anim(g);
    player_fall_step(g);
}

ROUTINE(player_fall_step) {
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (obj8(g, PLAYER_SHOT_LEVEL) == 0u && (obj8(g, PLAYER_PAD_PRESSED + 1u) & 0x40u) == 0u) {
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    } else {
        set_a8(g, 5u);
        shoot_while_moving(g);
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    }
    if ((obj8(g, PLAYER_SOLID_SIDES) & 4u) != 0u) {
        player_to_land(g);
        g->y = index_2;
        player_land(g);
        return;
    }
    uint8_t index_3 = 0u;
    uint8_t index_4 = 0u;
    uint8_t index_5 = 0u;
    if ((obj8(g, PLAYER_PAD_PRESSED + 1u) & 0x80u) != 0u) {
        uint8_t index_6 = 0u;
        uint8_t index_7 = 0u;
        if ((obj8(g, PLAYER_CONTACT) & 0x80u) == 0u) {
            check_ceiling(g);
            if (g->c) {
                index_3 = (uint8_t)g->x;
                index_4 = (uint8_t)g->y;
            } else {
                check_walls(g);
                uint16_t slot = g->x;
                if (g->c) {
                    if ((uint8_t)g->a == 0x3Eu) {
                        if (obj8(g, PLAYER_HURT_OFF) == 0u) {
                            set_obj8(g, PLAYER_DAMAGE, 2u);
                            damage_player_knockback(g);
                            return;
                        }
                    } else if ((uint8_t)g->a == 0x3Fu && obj8(g, PLAYER_HURT_OFF) == 0u) {
                        set_obj8(g, PLAYER_HEALTH, 0x80u);
                        set_obj8(g, PLAYER_INVULNERABLE, 0x80u);
                        set_obj8(g, PLAYER_WALL_DASH_OFF, 0u);
                        set_a8(g, 0x0Cu);
                        g->x = (uint8_t)g->x;
                        g->y = (uint8_t)g->y;
                        player_set_state(g);
                        return;
                    }
                    index_6 = (uint8_t)g->x;
                    index_7 = (uint8_t)g->y;
                    set_obj8(g, PLAYER_DASHING, 0u);
                    set_obj8(g, PLAYER_WALL_DASH_OFF, 0u);
                    set_obj8(g, PLAYER_NEXT_FACING, index_7 ^ 0x40u);
                    set_a8(g, 0x10u);
                    g->x = index_6;
                    g->y = index_7;
                    player_set_state(g);
                    return;
                }
                if (obj8(g, PLAYER_JUMP_FROM_AIR) != 0u) {
                    player_to_jump(g);
                    return;
                }
                check_water_surface(g);
                if (g->z) {
                    set_a8(g, 0x48u);
                    g->x = (uint8_t)slot;
                    g->y = (uint8_t)g->y;
                    player_set_state(g);
                    return;
                }
                index_3 = slot;
                index_4 = (uint8_t)g->y;
            }
            if (obj8(g, PLAYER_NEXT_ACTION) == 0u && (obj8(g, PLAYER_SOLID_SIDES) & (obj8(g, PLAYER_PAD_HELD + 1u) & 3u)) != 0u && obj8(g, PLAYER_CONTACT_KIND) != 0x36u) {
                player_to_wall_slide(g);
            }
            set_obj8(g, PLAYER_X_ACCEL, 0u);
            set_obj16(g, PLAYER_X_SPEED, 0u);
            set_air_speed(g);
            if (((uint16_t)(obj16(g, PLAYER_MAX_FALL_SPEED) - obj16(g, PLAYER_Y_SPEED)) & 0x8000u) == 0u) {
                set_obj16(g, PLAYER_Y_SPEED, obj16(g, PLAYER_MAX_FALL_SPEED));
            }
            player_move_brake(g);
            apply_push_speed(g);
            if ((obj8(g, PLAYER_PAD_HELD + 1u) & 8u) == 0u) {
                index_5 = index_4;
            } else {
                g->y = index_4;
                check_ladder(g);
                if (g->z) {
                    set_obj8(g, PLAYER_TIMER, 0x2Au);
                    set_obj8(g, PLAYER_SLOPE_PUSH, 0u);
                    set_obj8(g, PLAYER_SLOPE_PUSH + 1u, 0u);
                    set_obj8(g, PLAYER_ICE_SPEED, 0u);
                    set_obj8(g, PLAYER_ICE_SPEED + 1u, 0u);
                    set_a8(g, 0x24u);
                    g->x = index_3;
                    g->y = (uint8_t)g->y;
                    player_set_state(g);
                    return;
                }
                index_5 = (uint8_t)g->y;
            }
            set_a8(g, 0x55u);
            g->x = index_3;
            g->y = index_5;
            step_anim_or_end_shot(g);
            return;
        }
        set_obj8(g, PLAYER_WALL_KICK_KIND, 0u);
        add_obj8(g, PLAYER_WALL_KICK_KIND, 1);
        index_6 = index;
        index_7 = obj8(g, PLAYER_CONTACT) & 0x40u;
        set_obj8(g, PLAYER_DASHING, 0u);
        set_obj8(g, PLAYER_WALL_DASH_OFF, 0u);
        set_obj8(g, PLAYER_NEXT_FACING, index_7 ^ 0x40u);
        set_a8(g, 0x10u);
        g->x = index_6;
        g->y = index_7;
        player_set_state(g);
        return;
    }
    index_3 = index;
    index_4 = index_2;
    if (obj8(g, PLAYER_NEXT_ACTION) == 0u && (obj8(g, PLAYER_SOLID_SIDES) & (obj8(g, PLAYER_PAD_HELD + 1u) & 3u)) != 0u && obj8(g, PLAYER_CONTACT_KIND) != 0x36u) {
        player_to_wall_slide(g);
    }
    set_obj8(g, PLAYER_X_ACCEL, 0u);
    set_obj16(g, PLAYER_X_SPEED, 0u);
    set_air_speed(g);
    if (((uint16_t)(obj16(g, PLAYER_MAX_FALL_SPEED) - obj16(g, PLAYER_Y_SPEED)) & 0x8000u) == 0u) {
        set_obj16(g, PLAYER_Y_SPEED, obj16(g, PLAYER_MAX_FALL_SPEED));
    }
    player_move_brake(g);
    apply_push_speed(g);
    if ((obj8(g, PLAYER_PAD_HELD + 1u) & 8u) == 0u) {
        index_5 = index_4;
    } else {
        g->y = index_4;
        check_ladder(g);
        if (g->z) {
            set_obj8(g, PLAYER_TIMER, 0x2Au);
            set_obj8(g, PLAYER_SLOPE_PUSH, 0u);
            set_obj8(g, PLAYER_SLOPE_PUSH + 1u, 0u);
            set_obj8(g, PLAYER_ICE_SPEED, 0u);
            set_obj8(g, PLAYER_ICE_SPEED + 1u, 0u);
            set_a8(g, 0x24u);
            g->x = index_3;
            g->y = (uint8_t)g->y;
            player_set_state(g);
            return;
        }
        index_5 = (uint8_t)g->y;
    }
    set_a8(g, 0x55u);
    g->x = index_3;
    g->y = index_5;
    step_anim_or_end_shot(g);
}

ROUTINE(player_land) {
    g->x = obj8(g, PLAYER_STEP);
    switch (obj8(g, PLAYER_STEP)) {
    case 0u: player_land_begin(g); break;
    case 2u: player_land_wait(g); break;
    default: break;
    }
}

ROUTINE(player_land_begin) {
    set_obj8(g, PLAYER_AIR_DASH_READY, obj8(g, PLAYER_AIR_DASH_READY) | 1u);
    set_move_sprites(g);
    set_obj8(g, PLAYER_STEP, 2u);
    player_set_run_speed(g);
    set_obj8(g, PLAYER_TIMER, 4u);
    play_sound_centred(g, 9u);
    set_a8(g, obj8(g, PLAYER_SHOOT_POSE_OFFSET) + 0x0Au);
    player_set_anim(g);
    player_land_wait(g);
}

ROUTINE(player_land_wait) {
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (obj8(g, PLAYER_SHOT_LEVEL) == 0u && (obj8(g, PLAYER_PAD_PRESSED + 1u) & 0x40u) == 0u) {
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    } else {
        set_a8(g, 0x0Au);
        shoot_while_moving(g);
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    }
    add_obj8(g, PLAYER_TIMER, -1);
    if (obj8(g, PLAYER_TIMER) == 0u) {
        set_obj8(g, PLAYER_NEXT_FACING, 0u);
        g->x = index;
        g->y = index_2;
        player_to_stand(g);
        return;
    }
    if ((obj8(g, PLAYER_PAD_PRESSED + 1u) & 0x80u) != 0u) {
        g->x = index;
        g->y = index_2;
        player_to_jump(g);
        return;
    }
    if ((obj8(g, PLAYER_PAD_HELD + 1u) & 3u) != 0u) {
        player_to_walk(g);
        g->y = index_2;
        player_walk(g);
        return;
    }
    set_a8(g, 0x5Au);
    g->x = index;
    g->y = index_2;
    step_anim_or_end_shot(g);
}

ROUTINE(player_hurt) {
    g->x = obj8(g, PLAYER_STEP);
    switch (g->x) {
    case 0u: player_hurt_begin(g); break;
    case 2u: player_hurt_step(g); break;
    default: break;
    }
}

ROUTINE(player_hurt_begin) {
    set_obj8(g, PLAYER_STEP, 2u);
    if (obj8(g, PLAYER_WEAPON) == 0x12u) {
        set_obj8(g, PLAYER_FIRST_SHOT_READY, 0u);
        if (obj8(g, PLAYER_SECOND_SHOT_READY) == 0u) {
            set_obj8(g, PLAYER_SABRE_READY, 0u);
        }
    } else if ((obj8(g, PLAYER_SHOT_FLAGS) & 1u) != 0u) {
        set_obj8(g, PLAYER_FIRST_SHOT_READY, 0u);
    }
    clear_shooting_flag(g);
    set_obj8(g, PLAYER_FLOOR_SNAP_OFF, 8u);
    set_obj8(g, PLAYER_INVULNERABLE, 8u);
    set_obj8(g, PLAYER_CONTACT_IMMUNE, 0u);
    set_obj8(g, PLAYER_MOVE_FLAGS, obj8(g, PLAYER_MOVE_FLAGS) & 0x7Fu);
    uint8_t shot_control = obj8(g, PLAYER_SHOT_CONTROL);
    set_obj8(g, PLAYER_SHOT_CONTROL, shot_control & 0xEFu);
    if ((shot_control & 0x10u) != 0u && obj8(g, PLAYER_CHARGE_OFF) != 0u) {
        add_obj8(g, PLAYER_CHARGE_OFF, -1);
    }
    set_obj16(g, PLAYER_PUSH_X_SPEED, 0u);
    set_standing_hitbox(g);
    set_obj8(g, PLAYER_SCENE_HOLD, 0u);
    set_obj8(g, PLAYER_TERRAIN_OFF, 0u);
    set_obj8(g, PLAYER_SHOOT_POSE_TIMER, 0u);
    set_state_speed(g);
    uint8_t index = 0u;
    if ((ram8(g, WRAM_ARMOUR) & 4u) == 0u) {
        index = 0x7Au;
    } else {
        set_obj16(g, PLAYER_Y_SPEED, obj16(g, PLAYER_Y_SPEED) >> 1);
        index = 0x83u;
    }
    set_obj8(g, PLAYER_ANIM, index);
    set_move_sprites(g);
    set_a8(g, obj8(g, PLAYER_ANIM));
    player_set_anim(g);
}

ROUTINE(player_hurt_step) {
    uint16_t slot = g->x;
    if (((uint16_t)(0xFA80u - obj16(g, PLAYER_Y_SPEED)) & 0x8000u) == 0u) {
        set_obj16(g, PLAYER_Y_SPEED, 0xFA80u);
    }
    if ((obj8(g, PLAYER_FRAME_FLAGS) & 0x80u) != 0u) {
        g->a = (0xFAu << 8) | obj8(g, PLAYER_FRAME_FLAGS);
        try_start_body_armour_field(g);
        set_obj8(g, PLAYER_BLINK_TIMER, 0x3Cu);
        if ((obj8(g, PLAYER_SOLID_SIDES) & 4u) != 0u) {
            play_sound_centred(g, 9u);
            player_to_stand(g);
            return;
        }
        player_to_fall(g);
        set_obj8(g, PLAYER_STEP, 2u);
        set_a8(g, 0x55u);
        player_set_anim(g);
        return;
    }
    player_step_anim(g);
    uint8_t index = 0u;
    if ((obj8(g, PLAYER_SOLID_SIDES) & (obj8(g, PLAYER_PAD_HELD + 1u) & 3u)) == 0u) {
        index = slot;
    } else {
        read_facing(g);
        player_to_wall_slide(g);
        try_start_body_armour_field(g);
        set_obj8(g, PLAYER_BLINK_TIMER, 0x3Cu);
        set_obj8(g, PLAYER_FRAME_FLAGS, 0u);
        index = (uint8_t)g->x;
    }
    if ((obj8(g, PLAYER_SOLID_SIDES) & 4u) != 0u) {
        set_obj8(g, PLAYER_FLOOR_SNAP_OFF, 0u);
        set_obj8(g, PLAYER_Y_SPEED, 0u);
        set_obj8(g, PLAYER_Y_SPEED + 1u, 0u);
    }
    player_move_brake(g);
    set_obj8(g, PLAYER_ATTR, 2u);
    if ((obj8(g, PLAYER_FRAME_FLAGS) & 1u) == 0u || (ram8(g, WRAM_ARMOUR) & 4u) != 0u) {
        g->x = index;
        return;
    }
    set_a8(g, 0u);
    g->x = index;
    spawn_player_state_flash(g);
}

ROUTINE(player_knocked_down) {
    g->x = obj8(g, PLAYER_STEP);
    switch (obj8(g, PLAYER_STEP)) {
    case 0u: knocked_down_begin(g); break;
    case 2u: knocked_down_fly(g); break;
    case 4u: knocked_down_lie(g); break;
    default: break;
    }
}

ROUTINE(knocked_down_begin) {
    set_obj8(g, PLAYER_STEP, 2u);
    clear_shooting_flag(g);
    clear_shots(g);
    reset_charge_with_sound(g);
    add_obj8(g, PLAYER_CHARGE_OFF, 1);
    load_weapon_palette(g);
    set_obj8(g, PLAYER_TIMER, 0xF0u);
    set_obj8(g, PLAYER_FLOOR_SNAP_OFF, 8u);
    set_obj8(g, PLAYER_INVULNERABLE, 8u);
    set_obj8(g, PLAYER_CONTACT_IMMUNE, 0u);
    set_obj8(g, PLAYER_BLINK_TIMER, 0x3Cu);
    set_obj8(g, PLAYER_MOVE_FLAGS, obj8(g, PLAYER_MOVE_FLAGS) & 0x7Fu);
    set_obj8(g, PLAYER_SHOT_CONTROL, obj8(g, PLAYER_SHOT_CONTROL) | 0x10u);
    set_obj8(g, PLAYER_SCENE_HOLD, 0u);
    set_obj8(g, PLAYER_TERRAIN_OFF, 0u);
    set_obj8(g, PLAYER_SHOOT_POSE_TIMER, 0u);
    g->x = 0x002Au;
    set_speed_from_table(g);
    set_standing_hitbox(g);
    set_obj16(g, PLAYER_PUSH_X_SPEED, 0u);
    set_action_sprites(g);
    set_a8(g, 0x1Du);
    player_set_anim(g);
    set_obj8(g, PLAYER_STRUGGLE_TIMER, 0u);
}

ROUTINE(knocked_down_fly) {
    uint16_t slot = g->x;
    check_knocked_down_over(g);
    if (g->c) {
        return;
    }
    if (((uint16_t)(0xFA80u - obj16(g, PLAYER_Y_SPEED)) & 0x8000u) == 0u) {
        set_obj16(g, PLAYER_Y_SPEED, 0xFA80u);
    }
    if ((obj8(g, PLAYER_SOLID_SIDES) & 4u) != 0u) {
        set_obj8(g, PLAYER_FLOOR_SNAP_OFF, 0u);
        set_obj8(g, PLAYER_Y_SPEED, 0u);
        set_obj8(g, PLAYER_Y_SPEED + 1u, 0u);
    }
    uint8_t index = 0u;
    if ((obj8(g, PLAYER_FRAME_FLAGS) & 0x80u) == 0u) {
        index = slot;
    } else {
        g->a = (0xFAu << 8) | obj8(g, PLAYER_SOLID_SIDES);
        try_start_body_armour_field(g);
        if ((obj8(g, PLAYER_SOLID_SIDES) & 4u) != 0u) {
            set_obj8(g, PLAYER_STEP, 4u);
            set_a8(g, 0x1Cu);
            player_set_anim(g);
            return;
        }
        index = (uint8_t)g->x;
    }
    player_step_anim(g);
    player_move_brake(g);
    g->x = index;
}

ROUTINE(knocked_down_lie) {
    check_knocked_down_over(g);
    if (g->c) {
        add_obj8(g, PLAYER_CHARGE_OFF, -1);
    }
    player_step_anim(g);
}

ROUTINE(check_knocked_down_over) {
    if (obj8(g, PLAYER_TIMER) != 0u) {
        check_struggle(g);
        if (g->c) {
            uint8_t timer = obj8(g, PLAYER_TIMER);
            set_obj8(g, PLAYER_TIMER, timer - 8u);
            if (timer < 8u) {
                set_obj8(g, PLAYER_TIMER, 0u);
                if (false) {
                    player_to_fall(g);
                    g->c = true;
                    return;
                }
                player_to_stand(g);
                g->c = true;
                return;
            }
        } else {
            add_obj8(g, PLAYER_TIMER, -1);
        }
        g->c = false;
        return;
    }
    set_obj8(g, PLAYER_TIMER, 0u);
    if (false) {
        player_to_fall(g);
        g->c = true;
        return;
    }
    player_to_stand(g);
    g->c = true;
}

ROUTINE(check_struggle) {
    if (obj8(g, PLAYER_STRUGGLE_TIMER) == 0u) {
        set_obj8(g, PLAYER_STRUGGLE_TIMER, 0x10u);
        set_obj8(g, PLAYER_STRUGGLE_SIDE, 0u);
    }
    if (obj8(g, PLAYER_STRUGGLE_SIDE) != 0u) {
        if ((obj8(g, PLAYER_STRUGGLE_SIDE) & 0x3Bu) != 0u) {
            set_obj8(g, PLAYER_STRUGGLE_TIMER, 0x10u);
            set_obj8(g, PLAYER_STRUGGLE_SIDE, 0u);
            g->c = true;
            return;
        }
    } else if ((obj8(g, PLAYER_PAD_PRESSED + 1u) & 3u) != 0u) {
        uint8_t value_2 = (obj8(g, PLAYER_PAD_PRESSED + 1u) & 3u) - 1u;
        uint8_t value = 0u;
        if (value_2 != 0u) {
            value = value_2;
        } else {
            value = 2u;
        }
        set_obj8(g, PLAYER_STRUGGLE_SIDE, value);
    }
    add_obj8(g, PLAYER_STRUGGLE_TIMER, -1);
    g->c = false;
}

ROUTINE(try_start_body_armour_field_long) {
    try_start_body_armour_field(g);
}

ROUTINE(try_start_body_armour_field) {
    uint16_t second = g->y;
    uint8_t index = 0u;
    if ((ram8(g, WRAM_PLAYER_FLAGS) & 0x80u) != 0u) {
        set_ram8(g, 0u, 0x40u);
    } else {
        if ((ram8(g, WRAM_PLAYER_FLAGS) & 0x20u) == 0u) {
            index = (uint8_t)g->x;
            g->x = index;
            g->y = (uint8_t)second;
            return;
        }
        set_ram8(g, 0u, 0x10u);
    }
    if ((ram8(g, WRAM_PLAYER_FLAGS) & ram8(g, 0u)) == 0u) {
        find_shot_effect_slot(g);
        if (!g->z) {
            index = (uint8_t)g->x;
        } else {
            set_near8(g, g->x, near8(g, g->x) - 1u);
            set_near8(g, g->x + OBJ_TYPE, 4u);
            set_ram8(g, WRAM_PLAYER_FLAGS, ram8(g, WRAM_PLAYER_FLAGS) | ram8(g, 0u));
            index = (uint8_t)g->x;
        }
    } else {
        set_ram8(g, WRAM_PLAYER_FLAGS, ram8(g, WRAM_PLAYER_FLAGS) & 0x5Fu);
        index = (uint8_t)g->x;
    }
    g->x = index;
    g->y = (uint8_t)second;
}

ROUTINE(player_wall_kick) {
    g->x = obj8(g, PLAYER_STEP);
    switch (g->x) {
    case 0u: player_wall_kick_begin(g); break;
    case 2u: player_wall_kick_push(g); break;
    case 4u: player_wall_kick_rise(g); break;
    case 6u: player_wall_kick_pause(g); break;
    default: break;
    }
}

ROUTINE(player_wall_kick_begin) {
    set_obj8(g, PLAYER_STEP, 2u);
    set_obj8(g, PLAYER_AIR_DASH_READY, obj8(g, PLAYER_AIR_DASH_READY) | 1u);
    set_obj8(g, PLAYER_TIMER, 4u);
    play_sound_centred(g, 8u);
    set_obj8(g, PLAYER_FACING, obj8(g, PLAYER_NEXT_FACING));
    if ((obj8(g, PLAYER_PAD_HELD) & 0x80u) != 0u) {
        set_obj8(g, PLAYER_WALL_DASH_TIMER, 0x10u);
    }
    set_obj8(g, PLAYER_PUSH_X_SPEED, 0u);
    set_obj8(g, PLAYER_PUSH_X_SPEED + 1u, 0u);
    set_move_sprites(g);
    set_obj8(g, PLAYER_ATTR, (obj8(g, PLAYER_ATTR) & 0x3Fu) | obj8(g, PLAYER_FACING));
    spawn_wall_kick_spark(g);
    set_a8(g, obj8(g, PLAYER_SHOOT_POSE_OFFSET) + 0x22u);
    player_set_anim(g);
    player_wall_kick_push(g);
}

ROUTINE(player_wall_kick_push) {
    add_obj8(g, PLAYER_TIMER, -1);
    if ((obj8(g, PLAYER_TIMER) & 0x80u) == 0u) {
        uint8_t index = 0u;
        if (obj8(g, PLAYER_SHOT_LEVEL) == 0u && (obj8(g, PLAYER_PAD_PRESSED + 1u) & 0x40u) == 0u) {
            index = (uint8_t)g->y;
        } else {
            set_a8(g, 0x22u);
            shoot_standing(g);
            index = (uint8_t)g->y;
        }
        uint8_t shoot_pose_timer = obj8(g, PLAYER_SHOOT_POSE_TIMER);
        if ((shoot_pose_timer & 0x80u) == 0u) {
            add_obj8(g, PLAYER_SHOOT_POSE_TIMER, -1);
            if ((obj8(g, PLAYER_SHOOT_POSE_TIMER) & 0x80u) != 0u) {
                set_a8(g, 0x72u);
                player_set_anim(g);
                set_obj8(g, PLAYER_SHOOT_POSE_OFFSET, 0x50u);
                return;
            }
        }
        g->x = shoot_pose_timer;
        g->y = index;
        player_step_anim(g);
        return;
    }
    set_obj8(g, PLAYER_STEP, 4u);
    set_obj8(g, PLAYER_TIMER, 8u);
    player_turn_round(g);
    set_state_speed(g);
    uint8_t index_2 = 0u;
    uint16_t value = 0u;
    if (obj8(g, PLAYER_WALL_DASH_TIMER) == 0u) {
        value = 0x0178u;
        index_2 = obj8(g, PLAYER_WALL_DASH_TIMER);
    } else if (obj8(g, PLAYER_WALL_DASH_OFF) != 0u) {
        value = 0x0178u;
        index_2 = obj8(g, PLAYER_WALL_DASH_OFF);
    } else {
        set_obj8(g, PLAYER_DASHING, 0x10u);
        value = 0x0375u;
        index_2 = 0x10u;
    }
    set_obj16(g, PLAYER_RUN_SPEED, value);
    uint16_t value_2 = 0u;
    if ((obj16(g, PLAYER_FACING_WORD) & 0x4000u) != 0u) {
        value_2 = value;
    } else {
        value_2 = 0u - value;
    }
    set_obj16(g, PLAYER_X_SPEED, value_2);
    g->a = value_2;
    g->x = index_2;
    player_turn_round(g);
}

ROUTINE(player_wall_kick_rise) {
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (obj8(g, PLAYER_SHOT_LEVEL) == 0u && (obj8(g, PLAYER_PAD_PRESSED + 1u) & 0x40u) == 0u) {
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    } else {
        set_a8(g, 0x22u);
        shoot_while_moving(g);
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    }
    if ((obj8(g, PLAYER_SOLID_SIDES) & 8u) != 0u) {
        g->x = index;
        g->y = index_2;
        player_to_fall(g);
        return;
    }
    uint8_t index_3 = 0u;
    uint8_t index_4 = 0u;
    if ((obj8(g, PLAYER_PAD_PRESSED + 1u) & 0x80u) != 0u) {
        uint8_t index_5 = 0u;
        uint8_t index_6 = 0u;
        if ((obj8(g, PLAYER_CONTACT) & 0x80u) == 0u) {
            check_ceiling(g);
            if (g->c) {
                index_3 = (uint8_t)g->x;
                index_4 = (uint8_t)g->y;
            } else {
                check_walls(g);
                if (g->c) {
                    if ((uint8_t)g->a == 0x3Eu) {
                        if (obj8(g, PLAYER_HURT_OFF) == 0u) {
                            set_obj8(g, PLAYER_DAMAGE, 2u);
                            damage_player_knockback(g);
                            return;
                        }
                    } else if ((uint8_t)g->a == 0x3Fu && obj8(g, PLAYER_HURT_OFF) == 0u) {
                        set_obj8(g, PLAYER_HEALTH, 0x80u);
                        set_obj8(g, PLAYER_INVULNERABLE, 0x80u);
                        set_obj8(g, PLAYER_WALL_DASH_OFF, 0u);
                        set_a8(g, 0x0Cu);
                        g->x = (uint8_t)g->x;
                        g->y = (uint8_t)g->y;
                        player_set_state(g);
                        return;
                    }
                    index_5 = (uint8_t)g->x;
                    index_6 = (uint8_t)g->y;
                    set_obj8(g, PLAYER_DASHING, 0u);
                    set_obj8(g, PLAYER_WALL_DASH_OFF, 0u);
                    set_obj8(g, PLAYER_NEXT_FACING, index_6 ^ 0x40u);
                    set_a8(g, 0x10u);
                    g->x = index_5;
                    g->y = index_6;
                    player_set_state(g);
                    return;
                }
                index_3 = (uint8_t)g->x;
                index_4 = (uint8_t)g->y;
            }
            add_obj8(g, PLAYER_TIMER, -1);
            if (obj8(g, PLAYER_TIMER) != 0u) {
                player_move_brake(g);
                set_a8(g, 0x72u);
                g->x = index_3;
                g->y = index_4;
                step_anim_or_end_shot(g);
                return;
            }
            if ((obj8(g, PLAYER_PAD_HELD + 1u) & 0x80u) == 0u) {
                g->x = index_3;
                g->y = index_4;
                player_to_fall(g);
                return;
            }
            set_obj8(g, PLAYER_SUB_STATE, 6u);
            set_obj8(g, PLAYER_STEP, 2u);
            set_a8(g, obj8(g, PLAYER_SHOOT_POSE_OFFSET) + 3u);
            player_set_anim(g);
            return;
        }
        set_obj8(g, PLAYER_WALL_KICK_KIND, 0u);
        add_obj8(g, PLAYER_WALL_KICK_KIND, 1);
        index_5 = index;
        index_6 = obj8(g, PLAYER_CONTACT) & 0x40u;
        set_obj8(g, PLAYER_DASHING, 0u);
        set_obj8(g, PLAYER_WALL_DASH_OFF, 0u);
        set_obj8(g, PLAYER_NEXT_FACING, index_6 ^ 0x40u);
        set_a8(g, 0x10u);
        g->x = index_5;
        g->y = index_6;
        player_set_state(g);
        return;
    }
    index_3 = index;
    index_4 = index_2;
    add_obj8(g, PLAYER_TIMER, -1);
    if (obj8(g, PLAYER_TIMER) != 0u) {
        player_move_brake(g);
        set_a8(g, 0x72u);
        g->x = index_3;
        g->y = index_4;
        step_anim_or_end_shot(g);
        return;
    }
    if ((obj8(g, PLAYER_PAD_HELD + 1u) & 0x80u) == 0u) {
        g->x = index_3;
        g->y = index_4;
        player_to_fall(g);
        return;
    }
    set_obj8(g, PLAYER_SUB_STATE, 6u);
    set_obj8(g, PLAYER_STEP, 2u);
    set_a8(g, obj8(g, PLAYER_SHOOT_POSE_OFFSET) + 3u);
    player_set_anim(g);
}

ROUTINE(player_wall_kick_pause) {
    add_obj8(g, PLAYER_PAUSE_TIMER, -1);
    if (obj8(g, PLAYER_PAUSE_TIMER) == 0u) {
        set_obj8(g, PLAYER_STEP, 4u);
    }
}

ROUTINE(player_turn_round) {
    set_obj8(g, PLAYER_FACING, obj8(g, PLAYER_FACING) ^ 0x40u);
}

ROUTINE(player_wall_slide) {
    g->x = obj8(g, PLAYER_STEP);
    switch (g->x) {
    case 0u: player_wall_slide_begin(g); break;
    case 2u: player_wall_slide_step(g); break;
    default: break;
    }
}

ROUTINE(player_wall_slide_begin) {
    set_obj8(g, PLAYER_STEP, 2u);
    set_obj8(g, PLAYER_AIR_DASH_READY, obj8(g, PLAYER_AIR_DASH_READY) | 1u);
    play_sound_centred(g, 0x12u);
    set_state_speed(g);
    set_obj8(g, PLAYER_WALL_SLIDE_DELAY, 8u);
    set_obj8(g, PLAYER_TIMER, obj8(g, PLAYER_FACING));
    player_set_run_speed(g);
    uint16_t y_speed = obj16(g, PLAYER_Y_SPEED);
    set_obj16(g, PLAYER_SAVED_Y_SPEED, y_speed);
    set_obj16(g, PLAYER_PUSH_X_SPEED, 0u);
    set_move_sprites(g);
    g->a = (high_byte(y_speed) << 8) | (uint8_t)(obj8(g, PLAYER_SHOOT_POSE_OFFSET) + 0x1Fu);
    player_set_anim(g);
    player_wall_slide_step(g);
}

ROUTINE(player_wall_slide_step) {
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (obj8(g, PLAYER_SHOT_LEVEL) == 0u && (obj8(g, PLAYER_PAD_PRESSED + 1u) & 0x40u) == 0u) {
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    } else {
        set_a8(g, 0x1Fu);
        shoot_while_moving(g);
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    }
    set_a8(g, 0x6Fu);
    g->x = index;
    g->y = index_2;
    step_anim_or_end_shot(g);
    set_ram8(g, 0u, obj8(g, PLAYER_FRAME_FLAGS) & 0x40u);
    set_obj8(g, PLAYER_FACING, obj8(g, PLAYER_TIMER) ^ ram8(g, 0u));
    set_obj8(g, PLAYER_ATTR, (obj8(g, PLAYER_ATTR) & 0x3Fu) | obj8(g, PLAYER_FACING));
    if ((obj8(g, PLAYER_PAD_PRESSED + 1u) & 0x80u) != 0u) {
        set_obj8(g, PLAYER_NEXT_FACING, obj8(g, PLAYER_TIMER));
        check_walls(g);
        if ((obj8(g, PLAYER_CONTACT) & 3u) != 0u) {
            set_obj8(g, PLAYER_WALL_KICK_KIND, 1u);
        }
        set_obj8(g, PLAYER_DASHING, 0u);
        set_obj8(g, PLAYER_WALL_DASH_OFF, 0u);
        set_obj8(g, PLAYER_NEXT_FACING, (obj8(g, PLAYER_TIMER) ^ 0x40u) ^ 0x40u);
        set_a8(g, 0x10u);
        g->x = (uint8_t)g->x;
        g->y = obj8(g, PLAYER_TIMER) ^ 0x40u;
        player_set_state(g);
        return;
    }
    if ((obj8(g, PLAYER_SOLID_SIDES) & 4u) != 0u) {
        player_to_stand(g);
        return;
    }
    if ((obj8(g, PLAYER_SOLID_SIDES) & (obj8(g, PLAYER_PAD_HELD + 1u) & 3u)) == 0u || obj8(g, PLAYER_CONTACT_KIND) == 0x36u) {
        player_to_fall(g);
        return;
    }
    bool flag = false;
    uint8_t index_3 = 0u;
    uint8_t index_4 = 0u;
    if (obj8(g, PLAYER_HURT_OFF) != 0u) {
        flag = obj8(g, PLAYER_CONTACT_KIND) >= 0x36u;
        index_3 = (uint8_t)g->x;
        index_4 = (uint8_t)g->y;
    } else {
        probe_spikes_ahead(g);
        if ((uint8_t)g->a == 0x3Eu) {
            set_obj8(g, PLAYER_DAMAGE, 2u);
            damage_player_knockback(g);
            return;
        }
        if ((uint8_t)g->a == 0x3Fu) {
            set_obj8(g, PLAYER_HEALTH, 0x80u);
            set_obj8(g, PLAYER_INVULNERABLE, 0x80u);
            set_obj8(g, PLAYER_WALL_DASH_OFF, 0u);
            set_a8(g, 0x0Cu);
            g->x = (uint8_t)g->x;
            g->y = (uint8_t)g->y;
            player_set_state(g);
            return;
        }
        flag = (uint8_t)g->a >= 0x3Fu;
        index_3 = (uint8_t)g->x;
        index_4 = (uint8_t)g->y;
    }
    set_obj8(g, PLAYER_Y_SPEED, obj8(g, PLAYER_SAVED_Y_SPEED));
    set_obj8(g, PLAYER_Y_SPEED + 1u, obj8(g, PLAYER_SAVED_Y_SPEED + 1u));
    if (obj8(g, PLAYER_WALL_SLIDE_DELAY) != 0u) {
        add_obj8(g, PLAYER_WALL_SLIDE_DELAY, -1);
        set_obj8(g, PLAYER_Y_SPEED, 0u);
        set_obj8(g, PLAYER_Y_SPEED + 1u, 0u);
    }
    player_move(g);
    uint8_t index_5 = 0u;
    uint8_t value_2 = 0u;
    uint8_t value_3 = 0u;
    if ((obj8(g, PLAYER_UNDERWATER) & 1u) != 0u) {
        value_2 = high_byte(g->a);
        value_3 = obj8(g, PLAYER_UNDERWATER);
        index_5 = index_3;
    } else if ((obj8(g, PLAYER_SHOT_CONTROL) & 8u) != 0u) {
        value_2 = high_byte(g->a);
        value_3 = obj8(g, PLAYER_SHOT_CONTROL);
        index_5 = index_3;
    } else if ((obj8(g, PLAYER_WATERFALL_HISTORY) & 1u) != 0u) {
        value_2 = high_byte(g->a);
        value_3 = obj8(g, PLAYER_WATERFALL_HISTORY);
        index_5 = index_3;
    } else if (obj8(g, PLAYER_WALL_SLIDE_DELAY) != 0u) {
        value_2 = high_byte(g->a);
        value_3 = obj8(g, PLAYER_WALL_SLIDE_DELAY);
        index_5 = index_3;
    } else if ((ram8(g, WRAM_FRAME_COUNTER) & 3u) != 0u) {
        value_2 = high_byte(g->a);
        value_3 = ram8(g, WRAM_FRAME_COUNTER);
        index_5 = index_3;
    } else {
        g->c = flag;
        compare_water_level(g);
        if (!g->z && !g->c) {
            value_2 = high_byte(g->a);
            value_3 = (uint8_t)g->a;
            index_5 = index_3;
        } else {
            find_effect_slot(g);
            uint16_t slot = g->x;
            if (!g->z) {
                value_2 = high_byte(g->a);
                value_3 = (uint8_t)g->a;
                index_5 = (uint8_t)g->x;
            } else {
                set_near8(g, slot, near8(g, slot) + 1u);
                set_near8(g, slot + OBJ_TYPE, 0x10u);
                set_near8(g, slot + OBJ_PARAM, 0x0Du);
                set_near8(g, slot + OBJ_ATTR, (obj8(g, PLAYER_ATTR) & 0xF1u) | 4u);
                set_near16(g, slot + OBJ_Y, obj16(g, PLAYER_Y) + 0x000Cu);
                random(g);
                set_ram16(g, 0u, (uint8_t)g->a & 3u);
                uint16_t value = 0u;
                if ((obj16(g, 0x4Du) & 0x4000u) != 0u) {
                    value = 0x000Cu;
                } else {
                    value = 0xFFF4u;
                }
                set_near16(g, slot + OBJ_X, (value + ram16(g, 0u)) + obj16(g, PLAYER_X));
                value_2 = high_byte(near16(g, slot + OBJ_X));
                value_3 = near16(g, slot + OBJ_X);
                index_5 = slot;
            }
        }
    }
    g->a = (value_2 << 8) | value_3;
    g->x = index_5;
    g->y = index_4;
}

ROUTINE(player_dash) {
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (obj8(g, PLAYER_STEP) != 0u) {
        index = obj8(g, PLAYER_STEP);
        index_2 = (uint8_t)g->y;
    } else {
        add_obj8(g, PLAYER_STEP, 1);
        set_obj8(g, PLAYER_Y_SPEED + 1u, 0xFFu);
        set_obj8(g, PLAYER_DUST_COUNT, 0u);
        set_state_speed(g);
        play_sound_centred(g, 0x0Au);
        set_move_sprites(g);
        set_a8(g, obj8(g, PLAYER_SHOOT_POSE_OFFSET) + 0x16u);
        player_set_anim(g);
        uint16_t slot = g->x;
        set_obj8(g, PLAYER_DASHING, 0x10u);
        set_obj16(g, PLAYER_RUN_SPEED, 0x0375u);
        set_dash_hitbox(g);
        set_obj8(g, PLAYER_DASH_TIMER, 0x20u);
        index = slot;
        index_2 = (uint8_t)g->y;
    }
    g->x = index;
    g->y = index_2;
    spawn_dash_dust(g);
    uint8_t index_3 = 0u;
    uint8_t index_4 = 0u;
    if (obj8(g, PLAYER_SHOT_LEVEL) == 0u && (obj8(g, PLAYER_PAD_PRESSED + 1u) & 0x40u) == 0u) {
        index_3 = (uint8_t)g->x;
        index_4 = (uint8_t)g->y;
    } else {
        set_a8(g, 0x16u);
        shoot_while_moving(g);
        index_3 = (uint8_t)g->x;
        index_4 = (uint8_t)g->y;
    }
    uint8_t index_5 = 0u;
    uint8_t index_6 = 0u;
    if ((obj8(g, PLAYER_PAD_PRESSED + 1u) & 0x80u) == 0u) {
        index_5 = index_3;
        index_6 = index_4;
    } else {
        check_ceiling(g);
        if (!g->c) {
            set_standing_hitbox(g);
            player_to_jump(g);
            return;
        }
        index_5 = (uint8_t)g->x;
        index_6 = (uint8_t)g->y;
    }
    if ((obj8(g, PLAYER_SOLID_SIDES) & 4u) == 0u) {
        set_standing_hitbox(g);
        g->x = index_5;
        player_to_fall(g);
        return;
    }
    uint8_t value = 0u;
    if ((obj8(g, PLAYER_FACING) & 0x40u) != 0u) {
        value = 1u;
    } else {
        value = 2u;
    }
    if ((obj8(g, PLAYER_SOLID_SIDES) & value) == 0u) {
        set_a8(g, value);
        check_dash_held(g);
        if (!g->z) {
            player_move_x(g);
            add_obj8(g, PLAYER_DASH_TIMER, -1);
            if ((obj8(g, PLAYER_DASH_TIMER) & 0x80u) == 0u) {
                uint8_t index_7 = 0u;
                uint8_t index_8 = 0u;
                if ((obj8(g, PLAYER_FRAME_FLAGS) & 0x40u) == 0u) {
                    index_7 = index_5;
                    index_8 = index_6;
                } else {
                    set_a8(g, 1u);
                    g->x = index_5;
                    spawn_player_state_flash(g);
                    index_7 = (uint8_t)g->x;
                    index_8 = (uint8_t)g->y;
                }
                set_a8(g, 0x66u);
                g->x = index_7;
                g->y = index_8;
                step_anim_or_end_shot(g);
                return;
            }
        }
    }
    set_a8(g, 0x20u);
    g->x = index_5;
    g->y = index_6;
    player_set_state(g);
}

ROUTINE(player_air_dash) {
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (obj8(g, PLAYER_STEP) != 0u) {
        index = obj8(g, PLAYER_STEP);
        index_2 = (uint8_t)g->y;
    } else {
        add_obj8(g, PLAYER_STEP, 1);
        set_obj8(g, PLAYER_Y_SPEED + 1u, 0xFFu);
        set_obj8(g, PLAYER_DUST_COUNT, 0u);
        play_sound_centred(g, 0x0Au);
        set_move_sprites(g);
        set_a8(g, obj8(g, PLAYER_SHOOT_POSE_OFFSET) + 0x16u);
        player_set_anim(g);
        uint16_t slot = g->x;
        set_obj8(g, PLAYER_DASHING, 0x40u);
        set_obj8(g, PLAYER_DASH_TIMER, 0x10u);
        set_obj16(g, PLAYER_RUN_SPEED, 0x0375u);
        uint16_t value = 0u;
        if ((obj16(g, PLAYER_FACING_WORD) & 0x4000u) != 0u) {
            value = 0x0375u;
        } else {
            value = 0xFC8Bu;
        }
        set_obj16(g, PLAYER_X_SPEED, value);
        set_dash_hitbox(g);
        index = slot;
        index_2 = (uint8_t)g->y;
    }
    if ((obj8(g, PLAYER_X_SUB) & obj8(g, PLAYER_SOLID_SIDES)) != 0u) {
        set_obj8(g, PLAYER_FLOOR_SNAP_OFF, 0u);
    }
    uint8_t index_3 = 0u;
    uint8_t index_4 = 0u;
    if (obj8(g, PLAYER_SHOT_LEVEL) == 0u && (obj8(g, PLAYER_PAD_PRESSED + 1u) & 0x40u) == 0u) {
        index_3 = index;
        index_4 = index_2;
    } else {
        set_a8(g, 0x16u);
        g->x = index;
        g->y = index_2;
        shoot_while_moving(g);
        index_3 = (uint8_t)g->x;
        index_4 = (uint8_t)g->y;
    }
    uint8_t value_2 = 0u;
    if ((obj8(g, PLAYER_FACING) & 0x40u) != 0u) {
        value_2 = 1u;
    } else {
        value_2 = 2u;
    }
    if ((obj8(g, PLAYER_SOLID_SIDES) & value_2) == 0u) {
        set_a8(g, value_2);
        check_dash_held(g);
        if (!g->z) {
            player_move_x(g);
            add_obj8(g, PLAYER_DASH_TIMER, -1);
            if ((obj8(g, PLAYER_DASH_TIMER) & 0x80u) == 0u) {
                uint8_t index_5 = 0u;
                uint8_t index_6 = 0u;
                if ((obj8(g, PLAYER_FRAME_FLAGS) & 0x40u) == 0u) {
                    index_5 = index_3;
                    index_6 = index_4;
                } else {
                    set_a8(g, 2u);
                    g->x = index_3;
                    spawn_player_state_flash(g);
                    index_5 = (uint8_t)g->x;
                    index_6 = (uint8_t)g->y;
                }
                set_a8(g, 0x66u);
                g->x = index_5;
                g->y = index_6;
                step_anim_or_end_shot(g);
                return;
            }
        }
    }
    if ((obj8(g, PLAYER_SOLID_SIDES) & 4u) != 0u) {
        set_a8(g, 0x20u);
        g->x = index_3;
        g->y = index_4;
        player_set_state(g);
        return;
    }
    set_a8(g, 0x56u);
    g->x = index_3;
    g->y = index_4;
    player_set_state(g);
}

ROUTINE(player_dash_end) {
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (obj8(g, PLAYER_STEP) != 0u) {
        index = obj8(g, PLAYER_STEP);
        index_2 = (uint8_t)g->y;
    } else {
        add_obj8(g, PLAYER_STEP, 1);
        player_set_run_speed(g);
        set_standing_hitbox(g);
        set_obj8(g, PLAYER_TIMER, 8u);
        set_move_sprites(g);
        set_a8(g, obj8(g, PLAYER_SHOOT_POSE_OFFSET) + 0x1Eu);
        player_set_anim(g);
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    }
    uint8_t index_3 = 0u;
    uint8_t index_4 = 0u;
    if (obj8(g, PLAYER_SHOT_LEVEL) == 0u && (obj8(g, PLAYER_PAD_PRESSED + 1u) & 0x40u) == 0u) {
        index_3 = index;
        index_4 = index_2;
    } else {
        set_a8(g, 0x1Eu);
        g->x = index;
        g->y = index_2;
        shoot_standing(g);
        index_3 = (uint8_t)g->x;
        index_4 = (uint8_t)g->y;
    }
    add_obj8(g, PLAYER_TIMER, -1);
    if (obj8(g, PLAYER_TIMER) == 0u) {
        set_obj8(g, PLAYER_NEXT_FACING, 0u);
        g->x = index_3;
        g->y = index_4;
        player_to_stand(g);
        return;
    }
    if ((obj8(g, PLAYER_PAD_PRESSED + 1u) & 0x80u) != 0u) {
        g->x = index_3;
        g->y = index_4;
        player_to_jump(g);
        return;
    }
    if ((obj8(g, PLAYER_PAD_HELD + 1u) & 3u) != 0u) {
        g->x = index_3;
        g->y = index_4;
        player_to_walk(g);
        return;
    }
    uint8_t shoot_pose_timer = obj8(g, PLAYER_SHOOT_POSE_TIMER);
    if ((shoot_pose_timer & 0x80u) == 0u) {
        add_obj8(g, PLAYER_SHOOT_POSE_TIMER, -1);
        if ((obj8(g, PLAYER_SHOOT_POSE_TIMER) & 0x80u) != 0u) {
            set_a8(g, 0x5Au);
            player_set_anim(g);
            set_obj8(g, PLAYER_SHOOT_POSE_OFFSET, 0x50u);
            return;
        }
    }
    g->x = shoot_pose_timer;
    g->y = index_4;
    player_step_anim(g);
}

ROUTINE(player_air_dash_end) {
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (obj8(g, PLAYER_STEP) != 0u) {
        index = obj8(g, PLAYER_STEP);
        index_2 = (uint8_t)g->y;
    } else {
        add_obj8(g, PLAYER_STEP, 1);
        set_obj16(g, PLAYER_X_SPEED, 0u);
        set_obj16(g, PLAYER_Y_SPEED, 0u);
        set_standing_hitbox(g);
        set_obj8(g, PLAYER_X_ACCEL, 0u);
        set_obj8(g, PLAYER_Y_ACCEL, 0x40u);
        set_obj8(g, PLAYER_TIMER, 8u);
        set_move_sprites(g);
        set_a8(g, obj8(g, PLAYER_SHOOT_POSE_OFFSET) + 0x1Eu);
        player_set_anim(g);
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    }
    uint8_t index_3 = 0u;
    uint8_t index_4 = 0u;
    if (obj8(g, PLAYER_SHOT_LEVEL) == 0u && (obj8(g, PLAYER_PAD_PRESSED + 1u) & 0x40u) == 0u) {
        index_3 = index;
        index_4 = index_2;
    } else {
        set_a8(g, 0x1Eu);
        g->x = index;
        g->y = index_2;
        shoot_standing(g);
        index_3 = (uint8_t)g->x;
        index_4 = (uint8_t)g->y;
    }
    add_obj8(g, PLAYER_TIMER, -1);
    if (obj8(g, PLAYER_TIMER) == 0u || (obj8(g, PLAYER_PAD_HELD + 1u) & 3u) != 0u) {
        set_obj8(g, PLAYER_NEXT_FACING, 0u);
        set_obj8(g, PLAYER_MOVE_FLAGS, obj8(g, PLAYER_MOVE_FLAGS) | 4u);
        g->x = index_3;
        g->y = index_4;
        player_to_fall(g);
        return;
    }
    player_move_brake(g);
    uint8_t shoot_pose_timer = obj8(g, PLAYER_SHOOT_POSE_TIMER);
    if ((shoot_pose_timer & 0x80u) == 0u) {
        add_obj8(g, PLAYER_SHOOT_POSE_TIMER, -1);
        if ((obj8(g, PLAYER_SHOOT_POSE_TIMER) & 0x80u) != 0u) {
            set_a8(g, 0x5Au);
            player_set_anim(g);
            set_obj8(g, PLAYER_SHOOT_POSE_OFFSET, 0x50u);
            return;
        }
    }
    g->x = shoot_pose_timer;
    g->y = index_4;
    player_step_anim(g);
}

ROUTINE(player_up_dash_end) {
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (obj8(g, PLAYER_STEP) != 0u) {
        index = obj8(g, PLAYER_STEP);
        index_2 = (uint8_t)g->y;
    } else {
        add_obj8(g, PLAYER_STEP, 1);
        set_obj16(g, PLAYER_X_SPEED, 0u);
        set_obj16(g, PLAYER_Y_SPEED, 0u);
        set_standing_hitbox(g);
        set_obj8(g, PLAYER_X_ACCEL, 0u);
        set_obj8(g, PLAYER_TIMER, 8u);
        set_action_sprites(g);
        set_a8(g, obj8(g, PLAYER_ACTION_ANIM_OFFSET) + 0x21u);
        player_set_anim(g);
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    }
    add_obj8(g, PLAYER_TIMER, -1);
    if (obj8(g, PLAYER_TIMER) != 0u && (obj8(g, PLAYER_PAD_HELD + 1u) & 3u) == 0u) {
        player_move_brake(g);
        g->x = index;
        g->y = index_2;
        player_step_anim(g);
        return;
    }
    set_obj8(g, PLAYER_NEXT_FACING, 0u);
    set_obj8(g, PLAYER_MOVE_FLAGS, obj8(g, PLAYER_MOVE_FLAGS) | 4u);
    g->x = index;
    g->y = index_2;
    player_to_fall(g);
}

ROUTINE(player_up_dash) {
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (obj8(g, PLAYER_STEP) != 0u) {
        index = obj8(g, PLAYER_STEP);
        index_2 = (uint8_t)g->y;
    } else {
        add_obj8(g, PLAYER_STEP, 1);
        set_obj8(g, PLAYER_Y_SPEED + 1u, 0xFFu);
        set_obj8(g, PLAYER_DUST_COUNT, 0u);
        set_action_sprites(g);
        set_a8(g, obj8(g, PLAYER_ACTION_ANIM_OFFSET) + 0x20u);
        player_set_anim(g);
        uint16_t slot = g->x;
        set_obj8(g, PLAYER_DASHING, 0x40u);
        set_obj8(g, PLAYER_DASH_TIMER, 0x20u);
        set_obj16(g, PLAYER_RUN_SPEED, 0x0375u);
        set_obj16(g, PLAYER_TILE_SET, (uint16_t)X_ACTION_FRAME_TILES);
        set_dash_hitbox(g);
        index = slot;
        index_2 = (uint8_t)g->y;
    }
    if ((obj8(g, PLAYER_X_SUB) & obj8(g, PLAYER_SOLID_SIDES)) != 0u) {
        set_obj8(g, PLAYER_FLOOR_SNAP_OFF, 0u);
    }
    uint8_t index_3 = 0u;
    if ((obj8(g, PLAYER_SOLID_SIDES) & 8u) != 0u) {
        index_3 = index;
    } else {
        set_a8(g, 8u);
        check_up_dash_held(g);
        if (!g->z) {
            uint8_t value = (obj8(g, PLAYER_FRAME_FLAGS) & 0x0Fu) << 1;
            set_obj16(g, PLAYER_Y_SPEED, rom16(g, PLAYER_UP_DASH_Y_SPEED + value));
            player_move_y(g);
            add_obj8(g, PLAYER_DASH_TIMER, -1);
            if ((obj8(g, PLAYER_DASH_TIMER) & 0x80u) == 0u) {
                uint8_t index_4 = 0u;
                uint8_t index_5 = 0u;
                if ((obj8(g, PLAYER_FRAME_FLAGS) & 0x40u) == 0u) {
                    index_4 = value;
                    index_5 = index_2;
                } else {
                    play_sound_centred(g, 0x0Au);
                    set_a8(g, 3u);
                    g->x = value;
                    spawn_player_state_flash(g);
                    index_4 = (uint8_t)g->x;
                    index_5 = (uint8_t)g->y;
                }
                g->x = index_4;
                g->y = index_5;
                player_step_anim(g);
                return;
            }
            index_3 = value;
        } else {
            index_3 = index;
        }
    }
    if ((obj8(g, PLAYER_SOLID_SIDES) & 4u) != 0u) {
        set_a8(g, 0x20u);
        g->x = index_3;
        g->y = index_2;
        player_set_state(g);
        return;
    }
    set_a8(g, 0x6Au);
    g->x = index_3;
    g->y = index_2;
    player_set_state(g);
}

ROUTINE(player_no_state_58) {
    (void)g;
}

ROUTINE(giga_crush_stub_1) {
    (void)g;
}

ROUTINE(giga_crush_stub_2) {
    (void)g;
}

ROUTINE(giga_crush_stub_3) {
    (void)g;
}

ROUTINE(giga_crush_stub_4) {
    (void)g;
}

ROUTINE(giga_crush_stub_5) {
    (void)g;
}

ROUTINE(giga_crush_stub_6) {
    (void)g;
}

ROUTINE(giga_crush_stub_7) {
    (void)g;
}

ROUTINE(giga_crush_stub_8) {
    (void)g;
}

ROUTINE(giga_crush_stub_9) {
    (void)g;
}

ROUTINE(giga_crush_stub_10) {
    (void)g;
}

ROUTINE(giga_crush_stub_11) {
    (void)g;
}

ROUTINE(save_layer_and_window_settings) {
    set_ram8(g, 0x1CD4Bu, ram8(g, WRAM_MAIN_LAYERS));
    save_window_settings(g);
}

ROUTINE(save_window_settings) {
    set_ram8(g, 0x1CD40u, ram8(g, WRAM_WINDOW_OBJ));
    set_ram8(g, 0x1CD41u, ram8(g, WRAM_WINDOW_BG12));
    set_ram8(g, 0x1CD4Au, ram8(g, WRAM_WINDOW_BG34));
    set_ram8(g, 0x1CD49u, ram8(g, WRAM_SUB_LAYERS));
    set_ram8(g, 0x1CD42u, ram8(g, WRAM_WINDOW_MAIN));
    set_ram8(g, 0x1CD43u, ram8(g, WRAM_COLOUR_SELECT));
    set_ram8(g, 0x1CD44u, ram8(g, WRAM_COLOUR_MATH));
    set_ram8(g, 0x1CD45u, ram8(g, WRAM_FIXED_RED));
    set_ram8(g, 0x1CD46u, ram8(g, WRAM_FIXED_GREEN));
    set_ram8(g, 0x1CD47u, ram8(g, WRAM_FIXED_BLUE));
    set_ram8(g, 0x1CD48u, ram8(g, WRAM_WINDOW_SPRITE_LOGIC));
}

ROUTINE(load_window_settings) {
    set_ram8(g, WRAM_WINDOW_OBJ, ram8(g, 0x1CD40u));
    set_ram8(g, WRAM_WINDOW_BG12, ram8(g, 0x1CD41u));
    set_ram8(g, WRAM_WINDOW_BG34, ram8(g, 0x1CD4Au));
    set_ram8(g, WRAM_COLOUR_SELECT, ram8(g, 0x1CD43u));
    set_ram8(g, WRAM_COLOUR_MATH, ram8(g, 0x1CD44u));
    set_ram8(g, WRAM_FIXED_RED, ram8(g, 0x1CD45u));
    set_ram8(g, WRAM_FIXED_GREEN, ram8(g, 0x1CD46u));
    set_ram8(g, WRAM_FIXED_BLUE, ram8(g, 0x1CD47u));
    set_ram8(g, WRAM_MAIN_LAYERS, ram8(g, 0x1CD4Bu));
    set_ram8(g, WRAM_SUB_LAYERS, ram8(g, 0x1CD49u));
    set_ram8(g, WRAM_WINDOW_MAIN, ram8(g, 0x1CD42u));
    reg_write8(g, TMW, ram8(g, 0x1CD42u));
    set_ram8(g, WRAM_WINDOW_SPRITE_LOGIC, ram8(g, 0x1CD48u));
    reg_write8(g, WOBJLOG, ram8(g, 0x1CD48u));
}

ROUTINE(empty_circle_next_line) {
    (void)g;
}

ROUTINE(hdma_pause) {
    uint8_t were_on = 0u;
    for (uint8_t channel = HDMA_PAUSE_FIRST; channel != 0u; channel = (uint8_t)(channel - 7u)) {
        uint8_t on = ram8(g, WRAM_HDMA_CHANNELS + channel);
        set_ram8(g, WRAM_HDMA_CHANNELS + channel, 0u);
        were_on = (uint8_t)((were_on << 1) | (on != 0u ? 1u : 0u));
    }
    set_ram8(g, SAVED_HDMA, (uint8_t)(were_on << 1));
}

ROUTINE(hdma_resume) {
    uint8_t were_on = ram8(g, SAVED_HDMA);
    for (uint8_t channel = HDMA_PAUSE_FIRST; channel != 0u; channel = (uint8_t)(channel - 7u)) {
        if (were_on & 0x80u) {
            add_ram8(g, WRAM_HDMA_CHANNELS + channel, 1);
        }
        were_on = (uint8_t)(were_on << 1);
    }
}

ROUTINE(player_swap) {
    g->x = obj8(g, PLAYER_STEP);
    switch (obj8(g, PLAYER_STEP)) {
    case 0u: swap_begin(g); break;
    case 2u: swap_change(g); break;
    case 4u: swap_appear(g); break;
    case 6u: swap_end(g); break;
    default: break;
    }
}

ROUTINE(swap_begin) {
    add_obj8(g, PLAYER_STEP, 1);
    add_obj8(g, PLAYER_STEP, 1);
    add_ram8(g, WRAM_PAUSE_OFF, 1);
    add_ram8(g, WRAM_WEAPON_SWITCH_OFF, 1);
    set_ram8(g, WRAM_HEALTH_BAR_STATE, 4u);
    clear_shots_keep_switch_lock(g);
    reset_charge_with_sound(g);
    load_weapon_palette(g);
    add_obj8(g, PLAYER_CHARGE_OFF, 1);
    add_obj8(g, PLAYER_SCENE_HOLD, 1);
    add_ram8(g, WRAM_FREEZE_ENEMY_SHOTS, 1);
    add_ram8(g, WRAM_FREEZE_ENEMIES, 1);
    add_ram8(g, WRAM_FREEZE_ITEMS, 1);
    add_ram8(g, WRAM_FREEZE_EFFECTS, 1);
    add_ram8(g, WRAM_FREEZE_SMALL_OBJECTS, 1);
    add_ram8(g, WRAM_FREEZE_CAMERA, 1);
    set_move_sprites(g);
    set_a8(g, 0x7Fu);
    player_set_anim(g);
}

ROUTINE(swap_change) {
    uint16_t slot = g->x;
    player_step_anim(g);
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if ((obj8(g, PLAYER_FRAME_FLAGS) & 0x80u) == 0u) {
        index = slot;
        index_2 = (uint8_t)g->y;
    } else {
        add_obj8(g, PLAYER_STEP, 1);
        add_obj8(g, PLAYER_STEP, 1);
        set_obj8(g, PLAYER_VISIBLE, 0u);
        set_obj8(g, PLAYER_TIMER, 0x1Eu);
        set_obj8(g, PLAYER_CHARACTER, obj8(g, PLAYER_CHARACTER) & 0xFDu);
        set_obj8(g, PLAYER_CHARACTER, obj8(g, PLAYER_CHARACTER) | (ram8(g, WRAM_PLAYER_FLAGS) & 2u));
        g->y = (uint8_t)(obj8(g, PLAYER_CHARACTER) + 0x5Au);
        queue_uploads_long(g);
        uint16_t second = g->y;
        if (obj8(g, PLAYER_CHARACTER) != 0u) {
            set_obj8(g, PLAYER_X_HEALTH, obj8(g, PLAYER_HEALTH));
            set_ram8(g, WRAM_MAX_HEALTH, 0x1Cu);
            set_obj8(g, PLAYER_HEALTH, 0x1Cu);
            set_ram8(g, WRAM_STAGE_FLAGS, ram8(g, WRAM_STAGE_FLAGS) | 1u);
            index = (uint8_t)g->x;
            index_2 = (uint8_t)g->y;
        } else {
            set_obj8(g, PLAYER_HEALTH, obj8(g, PLAYER_X_HEALTH));
            set_max_health(g);
            index = (uint8_t)g->x;
            index_2 = second;
        }
    }
    g->x = index;
    g->y = index_2;
}

ROUTINE(swap_appear) {
    add_obj8(g, PLAYER_TIMER, -1);
    if (obj8(g, PLAYER_TIMER) != 0u) {
        return;
    }
    add_obj8(g, PLAYER_STEP, 1);
    add_obj8(g, PLAYER_STEP, 1);
    add_obj8(g, PLAYER_VISIBLE, 1);
    set_obj8(g, PLAYER_WEAPON, 0u);
    set_move_sprites(g);
    load_weapon_palette(g);
    set_standing_hitbox(g);
    set_a8(g, 0x7Eu);
    player_set_anim(g);
    uint16_t value = 0u;
    if ((obj8(g, PLAYER_CHARACTER) & 2u) != 0u) {
        value = 0xFFFCu;
    } else {
        value = 4u;
    }
    set_obj16(g, PLAYER_Y, value + obj16(g, PLAYER_Y));
    uint16_t value_2 = obj16(g, PLAYER_Y) - 1u;
    set_obj16(g, PLAYER_LAST_Y, value_2);
    set_obj8(g, PLAYER_TERRAIN_OFF, 0u);
    set_ram8(g, WRAM_HEALTH_BAR_STATE, 0u);
    play_sound_centred(g, 0x10u);
    g->a = (high_byte(value_2) << 8) | (uint8_t)g->a;
    load_player_palette(g);
}

ROUTINE(load_player_palette) {
    g->x = 0x0030u;
    g->y = rom8(g, LOAD_PLAYER_PALETTE_DATA + (ram8(g, WRAM_PLAYER_CHARACTER) >> 1));
    load_palette_set_at(g);
}

ROUTINE(load_player_palette_long) {
    load_player_palette(g);
}

ROUTINE(swap_end) {
    player_step_anim(g);
    if ((obj8(g, PLAYER_FRAME_FLAGS) & 0x80u) == 0u) {
        return;
    }
    add_obj8(g, PLAYER_CHARGE_OFF, -1);
    add_obj8(g, PLAYER_SCENE_HOLD, -1);
    add_ram8(g, WRAM_WEAPON_SWITCH_OFF, -1);
    add_ram8(g, WRAM_PAUSE_OFF, -1);
    add_ram8(g, WRAM_FREEZE_ENEMY_SHOTS, -1);
    add_ram8(g, WRAM_FREEZE_ENEMIES, -1);
    add_ram8(g, WRAM_FREEZE_ITEMS, -1);
    add_ram8(g, WRAM_FREEZE_EFFECTS, -1);
    add_ram8(g, WRAM_FREEZE_SMALL_OBJECTS, -1);
    add_ram8(g, WRAM_FREEZE_CAMERA, -1);
    set_obj8(g, PLAYER_INVULNERABLE, 0u);
    set_obj8(g, PLAYER_SCENE_HOLD, 0u);
    if ((obj8(g, PLAYER_SOLID_SIDES) & 4u) == 0u) {
        player_to_fall(g);
        return;
    }
    player_to_stand(g);
}

ROUTINE(reset_charge_with_sound) {
    uint16_t slot = g->x;
    uint16_t second = g->y;
    set_ram8(g, WRAM_PLAYER_CHARGE_STATE, 0u);
    set_ram8(g, WRAM_PLAYER_CHARGE_FLASH_LEVEL, 0u);
    set_ram8(g, WRAM_PLAYER_CHARGE_FLASH_TIMER, 0u);
    set_ram8(g, WRAM_PLAYER_FIRST_SHOT_READY, 0u);
    set_ram8(g, WRAM_PLAYER_SECOND_SHOT_READY, 0u);
    set_ram8(g, WRAM_PLAYER_SABRE_READY, 0u);
    set_ram8(g, WRAM_PLAYER_SHOT_LEVEL, 0u);
    play_sound_centred(g, 3u);
    g->x = (uint8_t)slot;
    g->y = (uint8_t)second;
}

ROUTINE(player_radar) {
    g->x = obj8(g, PLAYER_STEP);
    switch (obj8(g, PLAYER_STEP)) {
    case 0u: radar_begin(g); break;
    case 2u:
    case 6u:
    case 0x0Au:
    case 0x0Eu:
    case 0x14u:
    case 0x20u: radar_wait(g); break;
    case 4u: radar_load_map(g); break;
    case 8u: radar_load_rays(g); break;
    case 0x0Cu: radar_open(g); break;
    case 0x10u: radar_darken_screen(g); break;
    case 0x12u: radar_pause(g); break;
    case 0x16u: radar_show_map(g); break;
    case 0x18u: radar_show_lines(g); break;
    case 0x1Au: radar_wait_for_fire(g); break;
    case 0x1Cu: radar_close(g); break;
    case 0x1Eu: radar_hide_lines(g); break;
    case 0x22u: radar_lighten_screen(g); break;
    case 0x24u: radar_end(g); break;
    default: break;
    }
}

ROUTINE(radar_begin) {
    set_obj8(g, PLAYER_FACING, obj8(g, PLAYER_FACING) | 0x40u);
    set_a8(g, 0x50u);
    player_set_anim(g);
    set_ram8(g, WRAM_COLOUR_MATH, 0x93u);
    set_ram8(g, WRAM_FIXED_RED, 0u);
    set_ram8(g, WRAM_FIXED_GREEN, 0u);
    set_ram8(g, WRAM_FIXED_BLUE, 0u);
    set_obj8(g, PLAYER_TIMER, 0x14u);
    g->y = 0x0130u;
    load_palette_set(g);
    set_ram16(g, WRAM_BG3_Y, 0u);
    set_obj16(g, PLAYER_RADAR_RAYS_ON, 0x0101u);
    set_obj16(g, PLAYER_RADAR_COLOUR, ram16(g, WRAM_PALETTE + 2u));
    set_obj16(g, PLAYER_SCENE_TIMER, ram16(g, WRAM_PALETTE + 2u) >> 1);
    set_ram16(g, WRAM_PALETTE + 2u, 0u);
    add_obj8(g, PLAYER_STEP, 1);
    add_obj8(g, PLAYER_STEP, 1);
    g->a = obj16(g, PLAYER_SCENE_TIMER);
    g->x = (uint8_t)g->x;
    g->y = (uint8_t)g->y;
}

ROUTINE(radar_wait) {
    add_obj8(g, PLAYER_TIMER, -1);
    if (obj8(g, PLAYER_TIMER) == 0u) {
        add_obj8(g, PLAYER_STEP, 1);
        add_obj8(g, PLAYER_STEP, 1);
    }
}

ROUTINE(radar_load_map) {
    set_obj8(g, PLAYER_TIMER, 0x14u);
    add_obj8(g, PLAYER_STEP, 1);
    add_obj8(g, PLAYER_STEP, 1);
    uint16_t own_page = g->dp;
    g->dp = 0u;
    set_ram8(g, WRAM_DRAW_COUNTS + 10u, 0x98u);
    start_load_graphics_set_long(g);
    g->dp = own_page;
}

ROUTINE(radar_load_rays) {
    set_obj8(g, PLAYER_TIMER, 0x14u);
    add_obj8(g, PLAYER_STEP, 1);
    add_obj8(g, PLAYER_STEP, 1);
    uint16_t own_page = g->dp;
    g->dp = 0u;
    set_ram8(g, WRAM_DRAW_COUNTS + 10u, 0xCEu);
    start_load_graphics_set_long(g);
    g->dp = own_page;
}

ROUTINE(radar_open) {
    set_a8(g, 8u);
    g->y = 0x0A93u;
    radar_spawn_ray(g);
    set_a8(g, 7u);
    g->y = 0x0A94u;
    radar_spawn_ray(g);
    set_obj8(g, PLAYER_TIMER, 0x30u);
    add_obj8(g, PLAYER_STEP, 1);
    add_obj8(g, PLAYER_STEP, 1);
}

ROUTINE(radar_darken_screen) {
    set_ram8(g, 0u, rom8(g, RADAR_DARKEN_SCREEN_DATA + ram8(g, WRAM_STAGE)));
    add_ram8(g, WRAM_FIXED_RED, 1);
    add_ram8(g, WRAM_FIXED_GREEN, 1);
    add_ram8(g, WRAM_FIXED_BLUE, 1);
    if (((uint8_t)(ram8(g, WRAM_FIXED_RED) - ram8(g, 0u)) & 0x80u) == 0u) {
        set_ram8(g, WRAM_HEALTH_BAR_STATE, 4u);
        add_obj8(g, PLAYER_STEP, 1);
        add_obj8(g, PLAYER_STEP, 1);
    }
    g->y = ram8(g, WRAM_STAGE);
}

ROUTINE(radar_pause) {
    set_obj8(g, PLAYER_RADAR_INTRO_ON, 0u);
    set_obj8(g, PLAYER_TIMER, 0x3Cu);
    add_obj8(g, PLAYER_STEP, 1);
    add_obj8(g, PLAYER_STEP, 1);
}

ROUTINE(radar_show_map) {
    set_a8(g, 9u);
    g->y = 0x0A93u;
    radar_spawn_ray(g);
    set_ram8(g, WRAM_MAIN_LAYERS, ram8(g, WRAM_MAIN_LAYERS) | 4u);
    add_obj8(g, PLAYER_STEP, 1);
    add_obj8(g, PLAYER_STEP, 1);
}

ROUTINE(radar_show_lines) {
    uint16_t second = g->y;
    brighten_radar_colour(g);
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (!g->z) {
        index = (uint8_t)g->x;
        index_2 = second;
    } else {
        add_obj8(g, PLAYER_STEP, 1);
        add_obj8(g, PLAYER_STEP, 1);
        radar_spawn_blips(g);
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    }
    g->x = index;
    g->y = index_2;
}

ROUTINE(radar_wait_for_fire) {
    if ((obj8(g, PLAYER_PAD_PRESSED + 1u) & 0x40u) != 0u) {
        add_obj8(g, PLAYER_STEP, 1);
        add_obj8(g, PLAYER_STEP, 1);
    }
    if ((ram8(g, WRAM_FRAME_COUNTER) & 1u) != 0u) {
        set_ram8(g, WRAM_PALETTE + 2u, obj8(g, PLAYER_SCENE_TIMER));
        set_ram8(g, WRAM_PALETTE + 3u, obj8(g, 0x8Cu));
    } else {
        set_ram8(g, WRAM_PALETTE + 2u, obj8(g, PLAYER_RADAR_COLOUR));
        set_ram8(g, WRAM_PALETTE + 3u, obj8(g, PLAYER_RADAR_COLOUR + 1u));
    }
    add_ram8(g, WRAM_PALETTE_DIRTY, 1);
}

ROUTINE(radar_close) {
    set_ram8(g, WRAM_PALETTE + 2u, obj8(g, PLAYER_RADAR_COLOUR));
    set_ram8(g, WRAM_PALETTE + 3u, obj8(g, PLAYER_RADAR_COLOUR + 1u));
    add_obj8(g, PLAYER_STEP, 1);
    add_obj8(g, PLAYER_STEP, 1);
    set_obj8(g, PLAYER_RADAR_RAYS_ON, 0u);
    radar_hide_lines(g);
}

ROUTINE(radar_hide_lines) {
    darken_radar_colour(g);
    if (g->z) {
        set_ram8(g, WRAM_MAIN_LAYERS, ram8(g, WRAM_MAIN_LAYERS) & 0xFBu);
        set_obj8(g, PLAYER_RADAR_INTRO_ON, 0u);
        set_obj8(g, PLAYER_TIMER, 0x1Eu);
        add_obj8(g, PLAYER_STEP, 1);
        add_obj8(g, PLAYER_STEP, 1);
    }
}

ROUTINE(radar_lighten_screen) {
    add_ram8(g, WRAM_FIXED_RED, -1);
    add_ram8(g, WRAM_FIXED_GREEN, -1);
    add_ram8(g, WRAM_FIXED_BLUE, -1);
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (ram8(g, WRAM_FIXED_RED) != 0u) {
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    } else {
        set_ram8(g, WRAM_HEALTH_BAR_STATE, 0u);
        add_obj8(g, PLAYER_STEP, 1);
        add_obj8(g, PLAYER_STEP, 1);
        g->y = 0x00A0u;
        load_palette_set(g);
        uint16_t slot = g->x;
        set_obj8(g, PLAYER_TIMER, 0x1Eu);
        radar_restore_graphics(g);
        index = slot;
        index_2 = (uint8_t)g->y;
    }
    g->x = index;
    g->y = index_2;
}

ROUTINE(radar_end) {
    add_obj8(g, PLAYER_TIMER, -1);
    if (obj8(g, PLAYER_TIMER) == 0u) {
        return;
    }
    set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 0u);
    set_ram8(g, WRAM_PAUSE_OFF, 0u);
    set_obj8(g, PLAYER_BIG_SHOT_COUNT, 0u);
    player_to_stand(g);
}

ROUTINE(radar_spawn_blips) {
    set_ram16(g, 2u, 0x0A93u);
    set_ram8(g, 0x0Cu, 0xFFu);
    set_ram8(g, 0x0Eu, 0u);
    if (ram8(g, WRAM_STAGE) == ram8(g, WRAM_RIVALS_BEATEN) || ram8(g, WRAM_STAGE) == ram8(g, WRAM_RIVALS_APPEARED)) {
        add_ram8(g, 0x0Eu, 1);
    }
    uint16_t own_page = g->dp;
    g->dp = 0u;
    uint16_t index = g->x;
    uint16_t index_2 = rom16(g, RADAR_SPAWN_BLIPS_DATA + (uint16_t)(ram8(g, WRAM_STAGE) << 1));
    uint16_t index_3 = 0u;
    for (;;) {
        set_ram16(g, 0x10u, rom16(g, RADAR_SPAWN_BLIPS_DATA_3 + index_2));
        if (rom8(g, RADAR_SPAWN_BLIPS_DATA_2 + index_2) == 0xFFu) {
            break;
        }
        set_ram8(g, 0x0Au, rom8(g, RADAR_SPAWN_BLIPS_DATA_4 + index_2));
        if ((ram8(g, 0x0Au) & mem8(g, 0x060000u + (uint32_t)ram16(g, 0x10u))) != 0u) {
            index_3 = index;
        } else {
            g->y = index_2;
            radar_spawn_blip(g);
            index_3 = g->x;
        }
        index = index_3;
        index_2 = index_2 + 6u;
    }
    g->dp = own_page;
    g->a = (rom8(g, RADAR_SPAWN_BLIPS_DATA_4 - 1u + index_2) << 8) | rom8(g, RADAR_SPAWN_BLIPS_DATA_2 + index_2);
    g->x = (uint8_t)index;
    g->y = (uint8_t)index_2;
}

ROUTINE(radar_spawn_ray) {
    uint16_t second = g->y;
    set_ram16(g, 2u, second);
    set_ram8(g, 0u, (uint8_t)g->a);
    find_effect_slot(g);
    uint16_t value = 0u;
    if (!g->z) {
        value = g->a;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x10u);
        set_near8(g, g->x + OBJ_PARAM, ram8(g, 0u));
        set_near8(g, g->x + OBJ_TILE_BASE, 0x30u);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, PLAYER_ATTR) & 0x70u);
        set_near8(g, g->x + OBJ_SUB_STATE, 0x1Eu);
        set_near8(g, g->x + OBJ_STEP, 0x1Eu);
        set_near16(g, g->x + OBJ_X, obj16(g, PLAYER_X) + 0x000Au);
        set_near16(g, g->x + OBJ_Y, obj16(g, PLAYER_Y) - 0x000Du);
        set_near16(g, g->x + OBJ_SPAWN_FLAG, ram16(g, 2u));
        value = ram16(g, 2u);
    }
    g->a = value;
    g->x = (uint8_t)g->x;
    g->y = (uint8_t)second;
}

ROUTINE(radar_spawn_blip) {
    uint16_t second = g->y;
    find_effect_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x10u);
        set_near8(g, g->x + OBJ_PARAM, rom8(g, RADAR_SPAWN_BLIP_PARAM + second));
        set_near8(g, g->x + OBJ_TILE_BASE, 0x30u);
        set_near8(g, g->x + OBJ_ATTR, ram8(g, WRAM_PLAYER_ATTR) & 0x70u);
        set_near8(g, g->x + OBJ_SUB_STATE, 0x1Eu);
        set_near8(g, g->x + OBJ_STEP, 0x1Eu);
        set_near16(g, g->x + OBJ_X, rom8(g, RADAR_SPAWN_BLIPS_DATA_2 + second) + ram16(g, WRAM_CAMERA_X));
        set_near16(g, g->x + OBJ_Y, rom8(g, RADAR_SPAWN_BLIP_DATA + second) + ram16(g, WRAM_CAMERA_Y));
        set_near16(g, g->x + OBJ_SPAWN_FLAG, ram16(g, 2u));
    }
}

ROUTINE(brighten_radar_colour) {
    set_ram16(g, 4u, obj8(g, PLAYER_RADAR_COLOUR) & 0x1Fu);
    set_ram16(g, 6u, obj16(g, PLAYER_RADAR_COLOUR) & 0x03E0u);
    set_ram16(g, 8u, obj16(g, PLAYER_RADAR_COLOUR) & 0x7C00u);
    set_ram16(g, 0u, ram16(g, WRAM_PALETTE + 2u));
    set_ram16(g, 2u, 0u);
    uint16_t index = 0u;
    uint16_t value = 0u;
    if ((ram8(g, WRAM_PALETTE + 2u) & 0x1Fu) == ram16(g, 4u)) {
        value = ram8(g, WRAM_PALETTE + 2u) & 0x1Fu;
        index = 0u;
    } else {
        value = (ram8(g, WRAM_PALETTE + 2u) & 0x1Fu) + 1u;
        index = 1u;
    }
    set_ram16(g, 2u, value);
    uint16_t index_2 = 0u;
    uint16_t value_2 = 0u;
    if ((ram16(g, 0u) & 0x03E0u) == ram16(g, 6u)) {
        value_2 = ram16(g, 0u) & 0x03E0u;
        index_2 = index;
    } else {
        value_2 = (ram16(g, 0u) & 0x03E0u) + 0x0020u;
        index_2 = index + 1u;
    }
    set_ram16(g, 2u, ram16(g, 2u) | value_2);
    uint16_t index_3 = 0u;
    uint16_t value_3 = 0u;
    if ((ram16(g, 0u) & 0x7C00u) == ram16(g, 8u)) {
        value_3 = ram16(g, 0u) & 0x7C00u;
        index_3 = index_2;
    } else {
        value_3 = (ram16(g, 0u) & 0x7C00u) + 0x0400u;
        index_3 = index_2 + 1u;
    }
    set_ram16(g, 2u, ram16(g, 2u) | value_3);
    set_ram16(g, WRAM_PALETTE + 2u, ram16(g, 2u));
    add_ram8(g, WRAM_PALETTE_DIRTY, 1);
    g->a = (ram8(g, 3u) << 8) | (uint8_t)index_3;
    g->x = (uint8_t)index_3;
    g->y = (uint8_t)g->y;
    g->z = (uint8_t)index_3 == 0u;
}

ROUTINE(darken_radar_colour) {
    set_ram16(g, 0u, ram16(g, WRAM_PALETTE + 2u));
    set_ram16(g, 2u, 0u);
    uint16_t index = 0u;
    uint16_t value = 0u;
    if ((ram8(g, WRAM_PALETTE + 2u) & 0x1Fu) == 0u) {
        value = ram8(g, WRAM_PALETTE + 2u) & 0x1Fu;
        index = 0u;
    } else {
        value = (ram8(g, WRAM_PALETTE + 2u) & 0x1Fu) - 1u;
        index = 1u;
    }
    set_ram16(g, 2u, value);
    uint16_t index_2 = 0u;
    uint16_t value_2 = 0u;
    if ((ram16(g, 0u) & 0x03E0u) == 0u) {
        value_2 = ram16(g, 0u) & 0x03E0u;
        index_2 = index;
    } else {
        value_2 = (ram16(g, 0u) & 0x03E0u) - 0x0020u;
        index_2 = index + 1u;
    }
    set_ram16(g, 2u, ram16(g, 2u) | value_2);
    uint16_t index_3 = 0u;
    uint16_t value_3 = 0u;
    if ((ram16(g, 0u) & 0x7C00u) == 0u) {
        value_3 = ram16(g, 0u) & 0x7C00u;
        index_3 = index_2;
    } else {
        value_3 = (ram16(g, 0u) & 0x7C00u) - 0x0400u;
        index_3 = index_2 + 1u;
    }
    set_ram16(g, 2u, ram16(g, 2u) | value_3);
    set_ram16(g, WRAM_PALETTE + 2u, ram16(g, 2u));
    add_ram8(g, WRAM_PALETTE_DIRTY, 1);
    g->a = (ram8(g, 3u) << 8) | (uint8_t)index_3;
    g->x = (uint8_t)index_3;
    g->y = (uint8_t)g->y;
    g->z = (uint8_t)index_3 == 0u;
}

ROUTINE(player_arrive_begin) {
    set_obj8(g, PLAYER_STEP, 2u);
    set_obj8(g, PLAYER_TERRAIN_TOUCH, 0u);
    set_obj8(g, PLAYER_CONTACT, 0u);
    set_move_sprites(g);
    set_standing_hitbox(g);
    set_obj16(g, PLAYER_X_SPEED, 0u);
    set_obj16(g, PLAYER_Y_SPEED, 0xF800u);
    if (ram8(g, WRAM_ENDING_STARTED) == 0u) {
        play_sound_centred(g, 0x10u);
    }
    g->a = 0xF87Du;
    player_set_anim(g);
}

ROUTINE(player_arrive_pose) {
    uint16_t second = g->y;
    if ((obj8(g, PLAYER_FRAME_FLAGS) & 0x80u) == 0u) {
        player_step_anim(g);
        return;
    }
    uint8_t arrive_flags = obj8(g, PLAYER_ARRIVE_FLAGS);
    set_obj8(g, PLAYER_ARRIVE_FLAGS, arrive_flags & 0x7Fu);
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if ((arrive_flags & 0x80u) == 0u) {
        reset_camera_top(g);
        index = (uint8_t)g->x;
        index_2 = second;
    } else {
        set_a8(g, 0x50u);
        player_set_anim(g);
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    }
    g->x = index;
    g->y = index_2;
    player_finish_arrival(g);
}

ROUTINE(player_die_begin) {
    set_obj8(g, PLAYER_STEP, 2u);
    set_obj8(g, PLAYER_VISIBLE, 2u);
    add_obj8(g, PLAYER_SCENE_HOLD, 1);
    set_ram16(g, WRAM_FREEZE_SHOTS, 0x0101u);
    set_ram16(g, WRAM_FREEZE_ENEMIES, 0x0101u);
    set_ram16(g, WRAM_FREEZE_EFFECTS, 0x0101u);
    set_ram8(g, WRAM_FREEZE_CAMERA, 1u);
    g->a = 0x0101u;
    load_weapon_palette(g);
    set_obj8(g, PLAYER_BLINK_TIMER, 0u);
    set_obj8(g, PLAYER_CHARGE_STATE, 0u);
    set_obj8(g, PLAYER_SCENE_TIMER, 0x1Eu);
    set_obj8(g, PLAYER_TERRAIN_OFF, 0x1Eu);
    set_obj8(g, PLAYER_VISIBLE, 0x1Eu);
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (obj8(g, PLAYER_CHARACTER) != 0u) {
        set_action_sprites(g);
        set_a8(g, 0x1Du);
        player_set_anim(g);
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    } else {
        set_move_sprites(g);
        set_a8(g, 0x7Au);
        player_set_anim(g);
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    }
    g->x = index;
    g->y = index_2;
}

ROUTINE(player_die_wait) {
    if (obj8(g, PLAYER_SCENE_TIMER) == 2u) {
        set_obj8(g, PLAYER_ATTR, obj8(g, PLAYER_ATTR) & 0xF1u);
    }
    add_obj8(g, PLAYER_SCENE_TIMER, -1);
    if (obj8(g, PLAYER_SCENE_TIMER) != 0u) {
        return;
    }
    set_obj8(g, PLAYER_STEP, 4u);
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (obj8(g, PLAYER_CHARACTER) != 0u) {
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    } else {
        g->y = 4u;
        queue_uploads_long(g);
        set_obj8(g, OBJ_ANIM_FLAGS, 0u);
        set_obj8(g, PLAYER_VISIBLE, 0u);
        set_ram8(g, 0x0AE8u, 0u);
        set_ram8(g, 0x0B08u, 0u);
        set_ram8(g, 0x0B28u, 0u);
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    }
    play_sound_centred(g, 0x0Fu);
    set_ram8(g, WRAM_FREEZE_SHOTS, 0u);
    set_ram8(g, WRAM_FREEZE_ENEMY_SHOTS, 0u);
    set_ram8(g, WRAM_FREEZE_ENEMIES, 0u);
    set_ram8(g, WRAM_FREEZE_ITEMS, 0u);
    set_ram8(g, WRAM_FREEZE_EFFECTS, 0u);
    set_ram8(g, WRAM_FREEZE_SMALL_OBJECTS, 0u);
    set_ram8(g, WRAM_FREEZE_CAMERA, 0u);
    set_obj8(g, PLAYER_NEXT_FACING, 0x3Cu);
    set_obj8(g, PLAYER_SCENE_TIMER, 0xA0u);
    set_ram8(g, 0u, 0u);
    g->x = index;
    g->y = index_2;
    spawn_death_ring(g);
}

ROUTINE(spawn_death_ring) {
    uint16_t index_2 = 0u;
    uint16_t index_3 = 0u;
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    uint16_t y = 0u;
    if (obj8(g, PLAYER_CHARACTER) != 0u) {
        value = high_byte(g->a);
        value_2 = obj8(g, PLAYER_CHARACTER);
        index_2 = g->x;
        index_3 = g->y;
    } else {
        uint16_t index = 7u;
        for (;;) {
            find_effect_slot(g);
            if (!g->z) {
                value = high_byte(g->a);
                value_2 = (uint8_t)g->a;
                index_2 = g->x;
                index_3 = index;
                break;
            }
            set_near8(g, g->x, near8(g, g->x) + 1u);
            set_near8(g, g->x + OBJ_TYPE, 0x0Eu);
            set_near8(g, g->x + OBJ_PARAM, index + ram8(g, 0u));
            set_near16(g, g->x + OBJ_X, obj16(g, PLAYER_X));
            y = obj16(g, PLAYER_Y);
            set_near16(g, g->x + OBJ_Y, y);
            index = index - 1u;
            if ((index & 0x8000u) != 0u) {
                value = high_byte(y);
                value_2 = y;
                index_2 = g->x;
                index_3 = index;
                break;
            }
        }
    }
    g->a = (value << 8) | value_2;
    g->x = (uint8_t)index_2;
    g->y = (uint8_t)index_3;
}

ROUTINE(player_die_fade_white) {
    uint16_t second = g->y;
    add_obj8(g, PLAYER_NEXT_FACING, -1);
    uint8_t index = 0u;
    if (obj8(g, PLAYER_NEXT_FACING) != 0u) {
        index = (uint8_t)g->x;
    } else {
        set_obj8(g, PLAYER_NEXT_FACING, 3u);
        fade_palette_white(g);
        index = (uint8_t)g->x;
    }
    uint8_t index_2 = 0u;
    uint8_t index_3 = 0u;
    if (obj8(g, PLAYER_SCENE_TIMER) < 1u) {
        index_2 = index;
        index_3 = second;
    } else if ((obj8(g, PLAYER_SCENE_TIMER) & 0x1Fu) != 0u) {
        index_2 = index;
        index_3 = second;
    } else {
        set_ram8(g, 0u, 8u);
        g->x = index;
        spawn_death_ring(g);
        index_2 = (uint8_t)g->x;
        index_3 = (uint8_t)g->y;
    }
    add_obj8(g, PLAYER_SCENE_TIMER, -1);
    if (obj8(g, PLAYER_SCENE_TIMER) != 0u) {
        g->x = index_2;
        g->y = index_3;
        player_die_done(g);
        return;
    }
    set_obj8(g, PLAYER_STEP, 6u);
    add_ram8(g, WRAM_DEATH_DONE, 1);
    if (obj8(g, PLAYER_CHARACTER) != 0u) {
        set_ram8(g, WRAM_DEATH_DONE, ram8(g, WRAM_DEATH_DONE) | 0x80u);
    }
    set_ram8(g, WRAM_BOSS_OBJECT, 0u);
    set_ram8(g, WRAM_BOSS_OBJECT + 1u, 0u);
    g->x = index_2;
    g->y = obj8(g, PLAYER_CHARACTER);
    player_die_done(g);
}

ROUTINE(player_held_still) {
    if (obj8(g, PLAYER_STEP) != 0u) {
        g->x = obj8(g, PLAYER_STEP);
        player_step_anim(g);
        return;
    }
    add_obj8(g, PLAYER_STEP, 1);
    set_move_sprites(g);
    set_a8(g, 0x7Bu);
    player_set_anim(g);
}

ROUTINE(player_hold_state) {
    (void)g;
}

ROUTINE(player_in_grab) {
    if (obj8(g, PLAYER_FLOOR_SNAP_OFF) != 0u) {
        player_hold_state(g);
        return;
    }
    step_anim(g);
}

ROUTINE(player_scene_wait_begin) {
    set_obj8(g, PLAYER_SHOOT_POSE_OFFSET, 0x50u);
    set_obj8(g, PLAYER_TERRAIN_OFF, 0u);
    set_move_sprites(g);
    set_standing_hitbox(g);
    if ((obj8(g, PLAYER_SOLID_SIDES) & 4u) == 0u) {
        set_obj8(g, PLAYER_STEP, 2u);
        set_a8(g, 0x57u);
        player_set_anim(g);
        set_state_speed(g);
        return;
    }
    set_obj8(g, PLAYER_STEP, 4u);
    set_obj8(g, PLAYER_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, PLAYER_DASHING, 0u);
    set_a8(g, 0x50u);
    player_set_anim(g);
}

ROUTINE(player_scene_wait_fall) {
    player_step_anim(g);
    if ((obj8(g, PLAYER_SOLID_SIDES) & 4u) == 0u) {
        player_move_brake(g);
        if (((uint16_t)(obj16(g, PLAYER_MAX_FALL_SPEED) - obj16(g, PLAYER_Y_SPEED)) & 0x8000u) == 0u) {
            set_obj16(g, PLAYER_Y_SPEED, obj16(g, PLAYER_MAX_FALL_SPEED));
        }
        g->a = obj16(g, PLAYER_MAX_FALL_SPEED);
        return;
    }
    set_obj8(g, PLAYER_STEP, 4u);
    set_obj8(g, PLAYER_FLOOR_SNAP_OFF, 0u);
    set_a8(g, 0x50u);
    player_set_anim(g);
}

ROUTINE(player_scene_wait_stand) {
    uint16_t second = g->y;
    if (obj8(g, PLAYER_SUB_STATE) != 0x46u && (obj8(g, PLAYER_SOLID_SIDES) & 4u) == 0u) {
        set_obj8(g, PLAYER_STEP, 0u);
    }
    uint8_t index_3 = 0u;
    uint8_t index_4 = 0u;
    if (ram8(g, WRAM_MESSAGE_RUNNING) != 0u && ram8(g, WRAM_MESSAGE_PAUSED) == 0u && ram8(g, WRAM_MESSAGE_CUE) == 2u) {
        uint8_t index_2 = 0u;
        if (obj8(g, PLAYER_LAST_TILE_SET) == 0x45u) {
            index_2 = (uint8_t)g->x;
        } else {
            set_move_sprites(g);
            index_2 = (uint8_t)g->x;
        }
        if (0x87u == obj8(g, PLAYER_ANIM)) {
            index_3 = index_2;
            index_4 = second;
        } else {
            set_a8(g, 0x87u);
            player_set_anim(g);
            index_3 = (uint8_t)g->x;
            index_4 = (uint8_t)g->y;
        }
    } else {
        uint8_t index = 0u;
        if (obj8(g, PLAYER_LAST_TILE_SET) == 0x45u) {
            index = (uint8_t)g->x;
        } else {
            set_move_sprites(g);
            index = (uint8_t)g->x;
        }
        if (0x50u == obj8(g, PLAYER_ANIM)) {
            index_3 = index;
            index_4 = second;
        } else {
            set_a8(g, 0x50u);
            player_set_anim(g);
            index_3 = (uint8_t)g->x;
            index_4 = (uint8_t)g->y;
        }
    }
    g->y = index_4;
    player_step_anim(g);
    g->x = index_3;
}

ROUTINE(player_water_jump) {
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (obj8(g, PLAYER_STEP) != 0u) {
        index = obj8(g, PLAYER_STEP);
        index_2 = (uint8_t)g->y;
    } else {
        add_obj8(g, PLAYER_STEP, 1);
        set_obj8(g, PLAYER_AIR_DASH_READY, obj8(g, PLAYER_AIR_DASH_READY) | 1u);
        set_obj8(g, PLAYER_TIMER, 2u);
        set_move_sprites(g);
        set_a8(g, obj8(g, PLAYER_SHOOT_POSE_OFFSET) + 0x0Au);
        player_set_anim(g);
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    }
    add_obj8(g, PLAYER_TIMER, -1);
    if (obj8(g, PLAYER_TIMER) != 0u) {
        g->x = index;
        g->y = index_2;
        return;
    }
    set_obj8(g, PLAYER_DASHING, 0u);
    g->x = index;
    g->y = index_2;
    player_to_jump(g);
}

ROUTINE(player_first_shot) {
    if ((obj8(g, PLAYER_SHOT_CONTROL) & 1u) == 0u && (obj8(g, PLAYER_PAD_PRESSED + 1u) & 0x40u) != 0u) {
        set_obj8(g, PLAYER_MOVE_FLAGS, obj8(g, PLAYER_MOVE_FLAGS) | 2u);
    }
    g->x = obj8(g, PLAYER_STEP);
    switch (obj8(g, PLAYER_STEP)) {
    case 0u: player_first_shot_begin(g); break;
    case 2u: player_first_shot_step(g); break;
    case 4u: player_first_shot_done(g); break;
    default: break;
    }
}

ROUTINE(player_first_shot_begin) {
    set_obj8(g, PLAYER_STEP, 2u);
    set_obj8(g, PLAYER_SHOT_FLAGS, obj8(g, PLAYER_SHOT_FLAGS) | 1u);
    set_move_sprites(g);
    set_a8(g, obj8(g, PLAYER_DOUBLE_SHOT_PHASE) + 0x30u);
    player_set_anim(g);
    set_obj8(g, PLAYER_DOUBLE_SHOT_PHASE, 0u);
    player_first_shot_step(g);
}

ROUTINE(player_first_shot_step) {
    uint16_t second = g->y;
    if ((obj8(g, PLAYER_PAD_PRESSED + 1u) & 0x80u) != 0u) {
        player_jump_while_shooting(g);
        player_to_air_first_shot(g);
        return;
    }
    if ((obj8(g, PLAYER_SOLID_SIDES) & 4u) == 0u) {
        player_jump_while_shooting(g);
        set_obj8(g, PLAYER_Y_SPEED, 0u);
        set_obj8(g, PLAYER_Y_SPEED + 1u, 0u);
        player_to_air_first_shot(g);
        return;
    }
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if ((obj8(g, PLAYER_FRAME_FLAGS) & 0x40u) == 0u) {
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    } else {
        find_shot_slot(g);
        uint16_t slot = g->x;
        if (!g->z) {
            index = (uint8_t)g->x;
            index_2 = second;
        } else {
            fire_first_shot(g);
            set_near8(g, slot + 0x3Cu, 0x60u);
            set_ram8(g, WRAM_PLAYER_MUZZLE, 0x60u);
            index = slot;
            index_2 = (uint8_t)g->y;
        }
    }
    if ((obj8(g, PLAYER_FRAME_FLAGS) & 0x10u) != 0u && (obj8(g, PLAYER_MOVE_FLAGS) & 2u) != 0u) {
        read_facing(g);
        set_obj8(g, PLAYER_DOUBLE_SHOT_PHASE, 0u);
        set_a8(g, 0x4Cu);
        g->x = index;
        g->y = index_2;
        player_set_state(g);
        return;
    }
    if ((obj8(g, PLAYER_FRAME_FLAGS) & 0x80u) == 0u) {
        g->x = index;
        g->y = index_2;
        player_step_anim(g);
        return;
    }
    clear_shooting_flag(g);
    g->x = index;
    g->y = index_2;
    player_to_stand(g);
}

ROUTINE(player_second_shot_step) {
    uint16_t slot_2 = g->x;
    uint16_t second = g->y;
    if ((obj8(g, PLAYER_PAD_PRESSED + 1u) & 0x80u) == 0u) {
        if ((obj8(g, PLAYER_SOLID_SIDES) & 4u) != 0u) {
            uint8_t index = 0u;
            uint8_t index_2 = 0u;
            if ((obj8(g, PLAYER_FRAME_FLAGS) & 0x40u) == 0u) {
                index = (uint8_t)g->x;
                index_2 = (uint8_t)g->y;
            } else {
                find_shot_slot(g);
                uint16_t slot = g->x;
                if (!g->z) {
                    index = (uint8_t)g->x;
                    index_2 = second;
                } else {
                    fire_second_shot(g);
                    set_near8(g, slot + 0x3Cu, 0x6Cu);
                    set_ram8(g, WRAM_PLAYER_MUZZLE, 0x6Cu);
                    index = slot;
                    index_2 = (uint8_t)g->y;
                }
            }
            if ((obj8(g, PLAYER_FRAME_FLAGS) & 0x80u) == 0u) {
                g->x = index;
                g->y = index_2;
                player_step_anim(g);
                return;
            }
            clear_shooting_flag(g);
            g->x = index;
            g->y = index_2;
            player_to_stand(g);
            return;
        }
        player_jump_while_shooting(g);
        set_obj8(g, PLAYER_Y_SPEED, 0u);
        set_obj8(g, PLAYER_Y_SPEED + 1u, 0u);
    } else {
        player_jump_while_shooting(g);
    }
    set_a8(g, 0x50u);
    g->x = (uint8_t)slot_2;
    g->y = (uint8_t)second;
    player_set_state(g);
}

ROUTINE(player_sabre) {
    g->x = obj8(g, PLAYER_STEP);
    switch (obj8(g, PLAYER_STEP)) {
    case 0u: player_sabre_begin(g); break;
    case 2u: player_sabre_step(g); break;
    case 4u: player_sabre_done(g); break;
    default: break;
    }
}

ROUTINE(player_sabre_begin) {
    set_obj8(g, PLAYER_STEP, 2u);
    set_action_sprites(g);
    set_standing_hitbox(g);
    set_a8(g, obj8(g, PLAYER_DOUBLE_SHOT_PHASE));
    player_set_anim(g);
    set_obj8(g, PLAYER_DOUBLE_SHOT_PHASE, 0u);
    set_ram8(g, WRAM_PLAYER_MUZZLE, 0u);
    player_sabre_step(g);
}

ROUTINE(player_sabre_step) {
    uint16_t slot_2 = g->x;
    uint16_t second = g->y;
    if ((obj8(g, PLAYER_FRAME_FLAGS) & 0x80u) != 0u) {
        player_to_stand(g);
        return;
    }
    if ((obj8(g, PLAYER_PAD_PRESSED + 1u) & 0x80u) == 0u) {
        if ((obj8(g, PLAYER_SOLID_SIDES) & 4u) != 0u) {
            if (obj8(g, PLAYER_WEAPON) != 0u && obj8(g, PLAYER_WEAPON) != 0x12u) {
                player_to_stand(g);
                return;
            }
            if ((obj8(g, PLAYER_FRAME_FLAGS) & 0x40u) == 0u) {
                if ((obj8(g, PLAYER_FRAME_FLAGS) & 0x80u) == 0u) {
                    player_step_anim(g);
                    return;
                }
                clear_shooting_flag(g);
                player_to_stand(g);
                return;
            }
            find_shot_slot(g);
            uint16_t slot = g->x;
            uint16_t index = 0u;
            uint16_t index_2 = 0u;
            if (!g->z) {
                index = slot;
                index_2 = second;
            } else {
                fire_sabre(g);
                set_near8(g, slot + 0x3Cu, 0u);
                set_ram8(g, WRAM_PLAYER_MUZZLE, 0u);
                index = (uint8_t)slot;
                index_2 = (uint8_t)g->y;
            }
            g->x = index;
            g->y = index_2;
            player_step_anim(g);
            return;
        }
        set_obj8(g, PLAYER_Y_SPEED, 0u);
        set_obj8(g, PLAYER_Y_SPEED + 1u, 0u);
        if (obj8(g, PLAYER_WEAPON) != 0u && obj8(g, PLAYER_WEAPON) != 0x12u) {
            player_to_fall(g);
            return;
        }
    }
    if (obj8(g, PLAYER_WEAPON) != 0u && obj8(g, PLAYER_WEAPON) != 0x12u) {
        player_to_jump(g);
        return;
    }
    set_obj8(g, PLAYER_DOUBLE_SHOT_PHASE, obj8(g, PLAYER_FRAME_FLAGS) & 0x0Fu);
    player_jump_while_slashing(g);
    set_a8(g, 0x5Eu);
    g->x = (uint8_t)slot_2;
    g->y = (uint8_t)second;
    player_set_state(g);
}

ROUTINE(player_sabre_done) {
    (void)g;
}

ROUTINE(player_intro) {
    g->x = obj8(g, PLAYER_STEP);
    switch (obj8(g, PLAYER_STEP)) {
    case 0u: intro_begin(g); break;
    case 2u:
    case 8u:
    case 0x18u:
    case 0x1Eu: intro_wait(g); break;
    case 4u: intro_spawn_flyers(g); break;
    case 6u: intro_wait_for_camera(g); break;
    case 0x0Au: intro_spawn_ship(g); break;
    case 0x0Cu: intro_wait_for_ship(g); break;
    case 0x0Eu: intro_jump_to_ship(g); break;
    case 0x10u: intro_grab_ship(g); break;
    case 0x12u: intro_ride_ship(g); break;
    case 0x14u: intro_shoot_from_ship(g); break;
    case 0x16u: intro_drop(g); break;
    case 0x1Au: intro_wait_for_scene(g); break;
    case 0x1Cu: intro_show_text(g); break;
    case 0x20u: intro_end(g); break;
    default: break;
    }
}

ROUTINE(intro_begin) {
    add_obj8(g, PLAYER_STEP, 1);
    add_obj8(g, PLAYER_STEP, 1);
    set_obj8(g, PLAYER_VISIBLE, 0u);
    add_obj8(g, PLAYER_INVULNERABLE, 1);
    add_obj8(g, PLAYER_TERRAIN_OFF, 1);
    add_obj8(g, PLAYER_BIG_SHOT_COUNT, 1);
    set_obj8(g, PLAYER_FACING, obj8(g, PLAYER_FACING) | 0x40u);
    set_ram16(g, WRAM_SCENE_VARS + 1u, ram16(g, WRAM_RANDOM_SEED));
    set_ram16(g, WRAM_RANDOM_SEED, 0x0D37u);
    set_obj16(g, PLAYER_X, ram16(g, WRAM_CAMERA_X) + 0x0020u);
    set_obj16(g, PLAYER_Y, ram16(g, WRAM_CAMERA_Y) + 0x00C0u);
    set_obj16(g, PLAYER_Y_SPEED, 0x0800u);
    set_obj16(g, PLAYER_X_SPEED, 0x0280u);
    set_obj16(g, PLAYER_Y_ACCEL, 0x0040u);
    set_ram8(g, WRAM_SECTION_DATA, 0x0Au);
    start_load_section_sprites_long(g);
    set_obj8(g, PLAYER_TIMER, 0x3Cu);
    set_a8(g, obj8(g, PLAYER_SHOOT_POSE_OFFSET) + 3u);
    player_set_anim(g);
    intro_spawn_random_flyer(g);
}

ROUTINE(intro_spawn_flyers) {
    uint16_t index = 3u;
    uint16_t index_2 = 0u;
    for (;;) {
        find_enemy_slot(g);
        if (!g->z) {
            index_2 = index;
            break;
        }
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x14u);
        set_near8(g, g->x + OBJ_PARAM, index);
        index = index - 1u;
        if ((index & 0x8000u) != 0u) {
            index_2 = index;
            break;
        }
    }
    add_obj8(g, PLAYER_STEP, 1);
    add_obj8(g, PLAYER_STEP, 1);
    g->y = index_2;
    intro_spawn_random_flyer(g);
}

ROUTINE(intro_wait_for_camera) {
    if ((int16_t)(ram16(g, WRAM_CAMERA_X) - 0x0660u) >= 0) {
        add_obj8(g, PLAYER_STEP, 1);
        add_obj8(g, PLAYER_STEP, 1);
        set_obj8(g, PLAYER_TIMER, 0x3Cu);
        set_ram8(g, WRAM_SECTION_DATA, 0x0Bu);
        start_load_section_sprites_long(g);
    }
    intro_spawn_random_flyer(g);
}

ROUTINE(intro_spawn_ship) {
    find_enemy_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x17u);
        set_ram16(g, WRAM_SCENE_VARS + 4u, g->x);
    }
    add_obj8(g, PLAYER_STEP, 1);
    add_obj8(g, PLAYER_STEP, 1);
    intro_spawn_random_flyer(g);
}

ROUTINE(intro_wait_for_ship) {
    if ((int16_t)(near16(g, ram16(g, WRAM_SCENE_VARS + 4u) + OBJ_X) - 0x0840u) >= 0) {
        set_obj16(g, PLAYER_X, ram16(g, WRAM_CAMERA_X) + 0x0020u);
        add_obj8(g, PLAYER_STEP, 1);
        add_obj8(g, PLAYER_STEP, 1);
        add_obj8(g, PLAYER_VISIBLE, 1);
    }
    g->x = ram16(g, WRAM_SCENE_VARS + 4u);
    intro_spawn_random_flyer(g);
}

ROUTINE(intro_jump_to_ship) {
    uint16_t slot = g->x;
    uint16_t second = g->y;
    move_brake_both(g);
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if ((obj8(g, PLAYER_Y_SPEED + 1u) & 0x80u) == 0u) {
        index = slot;
        index_2 = second;
    } else if ((int16_t)(obj16(g, PLAYER_Y) - 0x0170u) < 0) {
        index = slot;
        index_2 = second;
    } else {
        set_obj8(g, PLAYER_FACING, obj8(g, PLAYER_FACING) | 0x40u);
        g->a = (obj8(g, PLAYER_Y + 1u) << 8) | (uint8_t)(obj8(g, PLAYER_SHOOT_POSE_OFFSET) + 0x1Fu);
        player_set_anim(g);
        add_obj8(g, PLAYER_STEP, 1);
        add_obj8(g, PLAYER_STEP, 1);
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    }
    g->x = index;
    g->y = index_2;
    intro_spawn_random_flyer(g);
}

ROUTINE(intro_grab_ship) {
    if ((obj8(g, PLAYER_FRAME_FLAGS) & 0x80u) != 0u) {
        add_obj8(g, PLAYER_STEP, 1);
        add_obj8(g, PLAYER_STEP, 1);
        set_obj8(g, PLAYER_TIMER, 0x3Cu);
    }
    uint16_t scene_vars = ram16(g, WRAM_SCENE_VARS + 4u);
    set_obj16(g, PLAYER_X, near16(g, scene_vars + OBJ_X) - 0x0020u);
    set_obj16(g, PLAYER_Y, near16(g, scene_vars + OBJ_Y) - 0x0010u);
    step_anim(g);
    g->x = scene_vars;
    intro_spawn_random_flyer(g);
}

ROUTINE(intro_ride_ship) {
    add_obj8(g, PLAYER_TIMER, -1);
    if (obj8(g, PLAYER_TIMER) == 0u) {
        add_obj8(g, PLAYER_STEP, 1);
        add_obj8(g, PLAYER_STEP, 1);
    }
    uint16_t scene_vars = ram16(g, WRAM_SCENE_VARS + 4u);
    set_obj16(g, PLAYER_X, near16(g, scene_vars + OBJ_X) - 0x0020u);
    set_obj16(g, PLAYER_Y, near16(g, scene_vars + OBJ_Y) - 0x0010u);
    step_anim(g);
    g->x = scene_vars;
    intro_spawn_random_flyer(g);
}

ROUTINE(intro_shoot_from_ship) {
    uint8_t index = 0u;
    if ((ram8(g, WRAM_FRAME_COUNTER) & 7u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_a8(g, 0x21u);
        shoot_standing(g);
        index = (uint8_t)g->y;
    }
    uint16_t index_2 = 0u;
    if (ram16(g, WRAM_CAMERA_X) != 0x0920u) {
        if (ram16(g, WRAM_CAMERA_X) != 0x0A00u && (int16_t)(ram16(g, WRAM_CAMERA_X) - 0x0A00u) < 0) {
            index_2 = index;
        } else {
            add_obj16(g, PLAYER_STEP, 1);
            add_obj16(g, PLAYER_STEP, 1);
            set_obj16(g, PLAYER_X_SPEED, 0u);
            set_obj16(g, PLAYER_X_SPEED + 1u, 0u);
            set_obj16(g, PLAYER_Y_SPEED, 0u);
            set_obj16(g, PLAYER_Y_SPEED + 1u, 0u);
            set_obj16(g, PLAYER_TERRAIN_OFF, 0u);
            g->a = (obj16(g, PLAYER_SHOOT_POSE_OFFSET) + 0x1805u) + ((ram16(g, WRAM_CAMERA_X) >= 0x0A00u) ? 1u : 0u);
            set_obj16(g, PLAYER_ANIM, g->a);
            player_set_anim(g);
            index_2 = g->y;
        }
    } else {
        add_ram8(g, WRAM_VEHICLE_ACTIVE, 1);
        set_ram8(g, WRAM_VEHICLE_TYPE, 1u);
        set_ram8(g, WRAM_VEHICLE_STATE, 0u);
        set_ram8(g, WRAM_VEHICLE_SUB_STATE, 0u);
        set_ram8(g, WRAM_VEHICLE_STEP, 0u);
        index_2 = index;
    }
    uint16_t scene_vars = ram16(g, WRAM_SCENE_VARS + 4u);
    set_obj16(g, PLAYER_X, near16(g, scene_vars + OBJ_X) - 0x0020u);
    set_obj16(g, PLAYER_Y, near16(g, scene_vars + OBJ_Y) - 0x0010u);
    g->y = index_2;
    step_anim(g);
    g->x = scene_vars;
    intro_spawn_random_flyer(g);
}

ROUTINE(intro_drop) {
    set_a8(g, 0x55u);
    step_anim_or_end_shot(g);
    uint16_t slot = g->x;
    uint16_t second = g->y;
    move_brake_both(g);
    if (((uint16_t)(0xFA80u - obj16(g, PLAYER_Y_SPEED)) & 0x8000u) == 0u) {
        set_obj16(g, PLAYER_Y_SPEED, 0xFA80u);
    }
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if ((obj8(g, PLAYER_SOLID_SIDES) & 4u) == 0u) {
        value = 0xFAu;
        value_2 = obj8(g, PLAYER_SOLID_SIDES);
        index = slot;
        index_2 = second;
    } else {
        add_obj8(g, PLAYER_STEP, 1);
        add_obj8(g, PLAYER_STEP, 1);
        g->a = (0xFAu << 8) | obj8(g, PLAYER_SHOOT_POSE_OFFSET);
        player_set_anim(g);
        set_obj8(g, PLAYER_TIMER, 0x3Cu);
        value = high_byte(g->a);
        value_2 = 0x3Cu;
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    }
    g->a = (value << 8) | value_2;
    g->y = index_2;
    step_anim(g);
    g->x = index;
}

ROUTINE(intro_wait_for_scene) {
    if (ram8(g, WRAM_VEHICLE_ACTIVE) == 0u) {
        add_obj8(g, PLAYER_STEP, 1);
        add_obj8(g, PLAYER_STEP, 1);
        set_obj8(g, PLAYER_TIMER, 0x14u);
        set_ram8(g, WRAM_DRAW_COUNTS + 10u, 0xDCu);
        uint16_t own_page = g->dp;
        g->dp = 0u;
        start_load_graphics_set_long(g);
        g->dp = own_page;
    }
}

ROUTINE(intro_show_text) {
    add_obj8(g, PLAYER_TIMER, -1);
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (obj8(g, PLAYER_TIMER) != 0u) {
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    } else {
        find_effect_slot(g);
        uint16_t slot = g->x;
        if (g->z) {
            set_near8(g, slot, near8(g, slot) + 1u);
            set_near8(g, slot + OBJ_TYPE, 0x0Au);
            set_near8(g, slot + OBJ_PARAM, 1u);
        }
        set_obj8(g, PLAYER_TIMER, 0xDCu);
        set_ram8(g, WRAM_HEALTH_BAR_STATE, 0u);
        set_ram8(g, WRAM_SECTION_DATA, 0u);
        start_load_section_sprites_long(g);
        add_obj8(g, PLAYER_STEP, 1);
        add_obj8(g, PLAYER_STEP, 1);
        g->x = (uint8_t)slot;
        g->y = 0x00AEu;
        load_palette_set(g);
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    }
    g->x = index;
    g->y = index_2;
}

ROUTINE(intro_wait) {
    add_obj8(g, PLAYER_TIMER, -1);
    if (obj8(g, PLAYER_TIMER) == 0u) {
        add_obj8(g, PLAYER_STEP, 1);
        add_obj8(g, PLAYER_STEP, 1);
    }
}

ROUTINE(intro_end) {
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) != 0u) {
        return;
    }
    set_obj8(g, PLAYER_INVULNERABLE, 0u);
    set_obj8(g, PLAYER_TERRAIN_OFF, 0u);
    set_obj8(g, PLAYER_BIG_SHOT_COUNT, 0u);
    set_ram8(g, WRAM_PAUSE_OFF, 0u);
    set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 0u);
    set_ram8(g, WRAM_RANDOM_SEED, ram8(g, WRAM_SCENE_VARS + 1u));
    set_ram8(g, WRAM_RANDOM_SEED + 1u, ram8(g, WRAM_SCENE_VARS + 2u));
    player_to_stand(g);
}

ROUTINE(intro_spawn_random_flyer) {
    opening_spawn_random_flyer(g);
    random(g);
    if (((uint8_t)g->a & 0x17u) == 0u) {
        play_sound_here(g, 0x23u);
    }
}

ROUTINE(player_ending_walk) {
    g->x = obj8(g, PLAYER_STEP);
    switch (obj8(g, PLAYER_STEP)) {
    case 0u: ending_walk_begin(g); break;
    case 2u: ending_walk_step_1(g); break;
    case 4u: ending_walk_step_2(g); break;
    case 6u: ending_walk_step_3(g); break;
    case 8u: ending_walk_step_4(g); break;
    case 0x0Au: ending_walk_step_5(g); break;
    case 0x0Cu: ending_walk_done(g); break;
    default: break;
    }
}

ROUTINE(ending_walk_begin) {
    set_obj8(g, PLAYER_STEP, 2u);
    set_obj8(g, PLAYER_INVULNERABLE, 2u);
    set_obj8(g, PLAYER_TERRAIN_OFF, 2u);
    set_obj8(g, PLAYER_BIG_SHOT_COUNT, 2u);
    set_a8(g, 0x5Cu);
    player_set_anim(g);
}

ROUTINE(ending_walk_step_1) {
    player_step_anim(g);
}

ROUTINE(ending_walk_step_2) {
    player_step_anim(g);
}

ROUTINE(ending_walk_step_3) {
    player_step_anim(g);
}

ROUTINE(ending_walk_step_4) {
    player_step_anim(g);
}

ROUTINE(ending_walk_step_5) {
    player_step_anim(g);
}

ROUTINE(player_ending_stand) {
    set_move_sprites(g);
    set_obj8(g, PLAYER_FLOOR_SNAP_OFF, 0u);
    set_a8(g, 0x50u);
    player_set_anim(g);
    set_a8(g, 0x1Cu);
    player_set_state(g);
}

ROUTINE(player_no_state_62) {
    (void)g;
}

ROUTINE(player_empty_1) {
    (void)g;
}

ROUTINE(player_no_state_60) {
    (void)g;
}

ROUTINE(player_jump_while_shooting) {
    set_obj8(g, PLAYER_DOUBLE_SHOT_PHASE, obj8(g, PLAYER_FRAME_FLAGS) & 7u);
    player_jump_while_slashing(g);
}

ROUTINE(player_jump_while_slashing) {
    set_obj8(g, PLAYER_FLOOR_SNAP_OFF, 8u);
    set_obj8(g, PLAYER_Y_ACCEL, 0x40u);
    set_obj16(g, PLAYER_Y_SPEED, 0x0553u);
    player_set_run_speed(g);
}

ROUTINE(player_set_flame_dash) {
    set_obj16(g, 0x5Cu, 0x0475u);
    uint16_t value = 0u;
    if ((obj16(g, 0x68u) & 0x4000u) != 0u) {
        value = 0x0475u;
    } else {
        value = 0xFB8Bu;
    }
    set_obj16(g, OBJ_X_SPEED, value);
    set_dash_hitbox(g);
}

ROUTINE(player_air_first_shot) {
    if ((obj8(g, PLAYER_SHOT_CONTROL) & 1u) == 0u && (obj8(g, PLAYER_PAD_PRESSED + 1u) & 0x40u) != 0u) {
        set_obj8(g, PLAYER_MOVE_FLAGS, obj8(g, PLAYER_MOVE_FLAGS) | 2u);
    }
    g->x = obj8(g, PLAYER_STEP);
    switch (obj8(g, PLAYER_STEP)) {
    case 0u: air_first_shot_begin(g); break;
    case 2u: air_first_shot_step(g); break;
    case 4u: air_first_shot_pause(g); break;
    default: break;
    }
}

ROUTINE(air_first_shot_begin) {
    set_obj8(g, PLAYER_STEP, 2u);
    set_obj8(g, PLAYER_SHOT_FLAGS, obj8(g, PLAYER_SHOT_FLAGS) | 1u);
    set_obj8(g, PLAYER_TERRAIN_OFF, 0u);
    set_obj8(g, PLAYER_Y_ACCEL, 0x40u);
    set_move_sprites(g);
    set_a8(g, obj8(g, PLAYER_DOUBLE_SHOT_PHASE) + 0x43u);
    player_set_anim(g);
    set_obj8(g, PLAYER_SCENE_FLAGS, obj8(g, PLAYER_SCENE_FLAGS) & 0xFDu);
    set_obj8(g, PLAYER_DOUBLE_SHOT_PHASE, 0u);
    air_first_shot_step(g);
}

static void keep_shot_and_stop(Game *g) {
    keep_first_shot(g);
    clear_shooting_flag(g);
}

static void kick_off_wall(Game *g) {
    uint8_t wall_side = (uint8_t)g->y;
    keep_shot_and_stop(g);
    set_obj8(g, PLAYER_DASHING, 0u);
    set_obj8(g, PLAYER_WALL_DASH_OFF, 0u);
    set_obj8(g, PLAYER_NEXT_FACING, wall_side ^ FACING_RIGHT);
    g->y = wall_side;
    enter_state(g, 0x10u);
}

static void meet_wall(Game *g) {
    uint8_t tile = (uint8_t)g->a;
    bool can_be_hurt = obj8(g, PLAYER_HURT_OFF) == 0u;
    if (tile == TILE_SPIKES && can_be_hurt) {
        set_obj8(g, PLAYER_DAMAGE, 2u);
        damage_player_knockback(g);
        clear_shooting_flag(g);
    } else if (tile == TILE_DEATH && can_be_hurt) {
        clear_shooting_flag(g);
        set_obj8(g, PLAYER_HEALTH, 0x80u);
        set_obj8(g, PLAYER_INVULNERABLE, 0x80u);
        set_obj8(g, PLAYER_WALL_DASH_OFF, 0u);
        enter_state(g, 0x0Cu);
    } else {
        kick_off_wall(g);
    }
}

static bool jump_out_of_shot(Game *g) {
    if ((obj8(g, PLAYER_CONTACT) & CONTACT_WALL) != 0u) {
        g->y = obj8(g, PLAYER_CONTACT) & FACING_RIGHT;
        set_obj8(g, PLAYER_WALL_KICK_KIND, 1u);
        kick_off_wall(g);
        return true;
    }
    check_ceiling(g);
    if (g->c) {
        return false;
    }
    check_walls(g);
    if (g->c) {
        meet_wall(g);
        return true;
    }
    if (obj8(g, PLAYER_JUMP_FROM_AIR) != 0u) {
        clear_shooting_flag(g);
        player_to_jump(g);
        return true;
    }
    check_water_surface(g);
    if (!g->z) {
        return false;
    }
    clear_shooting_flag(g);
    enter_state(g, 0x48u);
    return true;
}

static void grab_ladder_from_shot(Game *g) {
    keep_shot_and_stop(g);
    set_obj8(g, PLAYER_TIMER, 0x2Au);
    set_obj16(g, PLAYER_SLOPE_PUSH, 0u);
    set_obj16(g, PLAYER_ICE_SPEED, 0u);
    enter_state(g, 0x24u);
}

static void fire_on_shot_frame(Game *g) {
    if ((obj8(g, PLAYER_FRAME_FLAGS) & FRAME_FIRES) == 0u) {
        return;
    }
    find_shot_slot(g);
    if (!g->z) {
        return;
    }
    fire_first_shot(g);
    set_bits(g, PLAYER_SCENE_FLAGS, 2u);
    set_field8(g, g->x, SHOT_MUZZLE, 0x86u);
    set_ram8(g, WRAM_PLAYER_MUZZLE, 0x86u);
    narrow_x(g);
}

static void steer_air_shot(Game *g) {
    if ((obj8(g, PLAYER_SOLID_SIDES) & SIDE_CEILING) != 0u) {
        set_obj16(g, PLAYER_Y_SPEED, 0u);
    }
    set_obj16(g, PLAYER_X_SPEED, 0u);
    set_obj8(g, PLAYER_X_ACCEL, 0u);
    set_air_speed(g);
    if ((obj8(g, PLAYER_Y_SPEED + 1u) & 0x80u) == 0u && !held(g, PAD_JUMP)) {
        set_obj16(g, PLAYER_Y_SPEED, 0u);
    }
}

static void fall_while_shooting(Game *g) {
    player_step_anim(g);
    uint16_t fastest = obj16(g, PLAYER_MAX_FALL_SPEED);
    if (((uint16_t)(fastest - obj16(g, PLAYER_Y_SPEED)) & 0x8000u) == 0u) {
        set_obj16(g, PLAYER_Y_SPEED, fastest);
    }
    player_move_brake(g);
    apply_push_speed(g);
}

ROUTINE(air_first_shot_step) {
    if (on_floor(g)) {
        set_obj8(g, PLAYER_DOUBLE_SHOT_PHASE, obj8(g, PLAYER_FRAME_FLAGS) & 7u);
        set_obj8(g, PLAYER_FLOOR_SNAP_OFF, 0u);
        player_to_first_shot(g);
        return;
    }
    steer_air_shot(g);
    if (held(g, PAD_UP)) {
        check_ladder(g);
        if (g->z) {
            grab_ladder_from_shot(g);
            return;
        }
    }
    if (pressed(g, PAD_JUMP) && jump_out_of_shot(g)) {
        return;
    }
    if (pushes_into_wall(g) && obj8(g, PLAYER_CONTACT_KIND) != SLIPPERY_WALL) {
        keep_shot_and_stop(g);
        player_to_wall_slide(g);
        return;
    }
    fire_on_shot_frame(g);
    if ((obj8(g, PLAYER_FRAME_FLAGS) & FRAME_TAKES_NEXT_SHOT) != 0u && (obj8(g, PLAYER_MOVE_FLAGS) & WANTS_SECOND_SHOT) != 0u) {
        read_facing(g);
        enter_state(g, 0x50u);
        return;
    }
    if (frame_done(g)) {
        set_bits(g, PLAYER_MOVE_FLAGS, SHOT_COMBO_OVER);
        clear_shooting_flag(g);
        player_to_fall(g);
        return;
    }
    fall_while_shooting(g);
}

ROUTINE(air_first_shot_pause) {
    add_obj8(g, PLAYER_PAUSE_TIMER, -1);
    if (obj8(g, PLAYER_PAUSE_TIMER) == 0u) {
        set_obj8(g, PLAYER_STEP, 2u);
    }
}

ROUTINE(air_second_shot_begin) {
    set_obj8(g, PLAYER_STEP, 2u);
    set_obj8(g, PLAYER_SHOT_FLAGS, obj8(g, PLAYER_SHOT_FLAGS) | 1u);
    set_move_sprites(g);
    set_obj8(g, PLAYER_TERRAIN_OFF, 0u);
    set_obj8(g, PLAYER_Y_ACCEL, 0x40u);
    uint8_t index = 0u;
    if ((obj8(g, PLAYER_MOVE_FLAGS) & 2u) == 0u) {
        index = 0x49u;
    } else {
        set_obj8(g, PLAYER_MOVE_FLAGS, obj8(g, PLAYER_MOVE_FLAGS) & 0xFDu);
        index = 0x3Du;
    }
    set_a8(g, index + obj8(g, PLAYER_DOUBLE_SHOT_PHASE));
    player_set_anim(g);
    set_obj8(g, PLAYER_SCENE_FLAGS, obj8(g, PLAYER_SCENE_FLAGS) & 0xF7u);
    set_obj8(g, PLAYER_DOUBLE_SHOT_PHASE, 0u);
}

ROUTINE(air_second_shot_step) {
    uint16_t second_6 = g->y;
    uint16_t slot_6 = g->x;
    if ((obj8(g, PLAYER_SOLID_SIDES) & 4u) != 0u) {
        set_obj8(g, PLAYER_DOUBLE_SHOT_PHASE, obj8(g, PLAYER_FRAME_FLAGS) & 7u);
        set_obj8(g, PLAYER_FLOOR_SNAP_OFF, 0u);
        set_a8(g, 0x4Cu);
        g->x = (uint8_t)g->x;
        g->y = (uint8_t)g->y;
        player_set_state(g);
        return;
    }
    if ((obj8(g, PLAYER_SOLID_SIDES) & 8u) != 0u) {
        set_obj8(g, PLAYER_Y_SPEED, 0u);
        set_obj8(g, PLAYER_Y_SPEED + 1u, 0u);
    }
    set_obj8(g, PLAYER_X_SPEED, 0u);
    set_obj8(g, PLAYER_X_SPEED + 1u, 0u);
    set_obj8(g, PLAYER_X_ACCEL, 0u);
    set_air_speed(g);
    if ((obj8(g, PLAYER_Y_SPEED + 1u) & 0x80u) == 0u && (obj8(g, PLAYER_PAD_HELD + 1u) & 0x80u) == 0u) {
        set_obj8(g, PLAYER_Y_SPEED, 0u);
        set_obj8(g, PLAYER_Y_SPEED + 1u, 0u);
    }
    uint8_t index = 0u;
    if ((obj8(g, PLAYER_PAD_HELD + 1u) & 8u) == 0u) {
        index = second_6;
    } else {
        check_ladder(g);
        if (g->z) {
            keep_second_shot(g);
            uint16_t slot_3 = g->x;
            uint16_t second_4 = g->y;
            clear_shooting_flag(g);
            set_obj8(g, PLAYER_TIMER, 0x2Au);
            set_obj8(g, PLAYER_SLOPE_PUSH, 0u);
            set_obj8(g, PLAYER_SLOPE_PUSH + 1u, 0u);
            set_obj8(g, PLAYER_ICE_SPEED, 0u);
            set_obj8(g, PLAYER_ICE_SPEED + 1u, 0u);
            set_a8(g, 0x24u);
            g->x = (uint8_t)slot_3;
            g->y = (uint8_t)second_4;
            player_set_state(g);
            return;
        }
        index = (uint8_t)g->y;
    }
    uint8_t index_2 = 0u;
    uint8_t index_3 = 0u;
    uint8_t index_4 = 0u;
    uint8_t index_5 = 0u;
    uint16_t slot_4 = 0u;
    if ((obj8(g, PLAYER_PAD_PRESSED + 1u) & 0x80u) != 0u) {
        uint8_t index_6 = 0u;
        uint8_t index_7 = 0u;
        if ((obj8(g, PLAYER_CONTACT) & 0x80u) == 0u) {
            check_ceiling(g);
            if (g->c) {
                index_2 = (uint8_t)g->x;
                index_3 = (uint8_t)g->y;
            } else {
                check_walls(g);
                uint16_t slot_2 = g->x;
                uint16_t second_2 = g->y;
                if (g->c) {
                    if ((uint8_t)g->a == 0x3Eu) {
                        if (obj8(g, PLAYER_HURT_OFF) == 0u) {
                            set_obj8(g, PLAYER_DAMAGE, 2u);
                            damage_player_knockback(g);
                            clear_shooting_flag(g);
                            return;
                        }
                    } else if ((uint8_t)g->a == 0x3Fu && obj8(g, PLAYER_HURT_OFF) == 0u) {
                        clear_shooting_flag(g);
                        set_obj8(g, PLAYER_HEALTH, 0x80u);
                        set_obj8(g, PLAYER_INVULNERABLE, 0x80u);
                        set_obj8(g, PLAYER_WALL_DASH_OFF, 0u);
                        set_a8(g, 0x0Cu);
                        g->x = (uint8_t)slot_2;
                        g->y = (uint8_t)second_2;
                        player_set_state(g);
                        return;
                    }
                    keep_second_shot(g);
                    uint16_t slot = g->x;
                    uint16_t second = g->y;
                    clear_shooting_flag(g);
                    index_6 = slot;
                    index_7 = second;
                    set_obj8(g, PLAYER_DASHING, 0u);
                    set_obj8(g, PLAYER_WALL_DASH_OFF, 0u);
                    set_obj8(g, PLAYER_NEXT_FACING, index_7 ^ 0x40u);
                    set_a8(g, 0x10u);
                    g->x = index_6;
                    g->y = index_7;
                    player_set_state(g);
                    return;
                }
                if (obj8(g, PLAYER_JUMP_FROM_AIR) != 0u) {
                    clear_shooting_flag(g);
                    player_to_jump(g);
                    return;
                }
                check_water_surface(g);
                uint16_t second_3 = g->y;
                if (g->z) {
                    clear_shooting_flag(g);
                    set_a8(g, 0x48u);
                    g->x = (uint8_t)slot_2;
                    g->y = (uint8_t)second_3;
                    player_set_state(g);
                    return;
                }
                index_2 = slot_2;
                index_3 = (uint8_t)g->y;
            }
            if ((obj8(g, PLAYER_SOLID_SIDES) & (obj8(g, PLAYER_PAD_HELD + 1u) & 3u)) != 0u && obj8(g, PLAYER_CONTACT_KIND) != 0x36u) {
                g->x = index_2;
                g->y = index_3;
                keep_second_shot(g);
                clear_shooting_flag(g);
                player_to_wall_slide(g);
                return;
            }
            if ((obj8(g, PLAYER_FRAME_FLAGS) & 0x40u) == 0u) {
                index_4 = index_2;
                index_5 = index_3;
            } else {
                find_shot_slot(g);
                slot_4 = g->x;
                if (!g->z) {
                    index_4 = (uint8_t)g->x;
                    index_5 = index_3;
                } else {
                    fire_second_shot(g);
                    set_obj8(g, PLAYER_SCENE_FLAGS, obj8(g, PLAYER_SCENE_FLAGS) | 8u);
                    set_near8(g, slot_4 + 0x3Cu, 0x92u);
                    set_ram8(g, WRAM_PLAYER_MUZZLE, 0x92u);
                    index_4 = slot_4;
                    index_5 = (uint8_t)g->y;
                }
            }
            if ((obj8(g, PLAYER_FRAME_FLAGS) & 0x80u) != 0u) {
                set_obj8(g, PLAYER_MOVE_FLAGS, obj8(g, PLAYER_MOVE_FLAGS) | 4u);
                clear_shooting_flag(g);
                g->x = index_4;
                g->y = index_5;
                player_to_fall(g);
                return;
            }
            g->y = index_5;
            player_step_anim(g);
            if (((uint16_t)(obj16(g, PLAYER_MAX_FALL_SPEED) - obj16(g, PLAYER_Y_SPEED)) & 0x8000u) == 0u) {
                set_obj16(g, PLAYER_Y_SPEED, obj16(g, PLAYER_MAX_FALL_SPEED));
            }
            player_move_brake(g);
            g->x = index_4;
            apply_push_speed(g);
            return;
        }
        set_obj8(g, PLAYER_WALL_KICK_KIND, 0u);
        add_obj8(g, PLAYER_WALL_KICK_KIND, 1);
        g->y = obj8(g, PLAYER_CONTACT) & 0x40u;
        keep_second_shot(g);
        uint16_t slot_5 = g->x;
        uint16_t second_5 = g->y;
        clear_shooting_flag(g);
        index_6 = slot_5;
        index_7 = second_5;
        set_obj8(g, PLAYER_DASHING, 0u);
        set_obj8(g, PLAYER_WALL_DASH_OFF, 0u);
        set_obj8(g, PLAYER_NEXT_FACING, index_7 ^ 0x40u);
        set_a8(g, 0x10u);
        g->x = index_6;
        g->y = index_7;
        player_set_state(g);
        return;
    }
    index_2 = slot_6;
    index_3 = index;
    if ((obj8(g, PLAYER_SOLID_SIDES) & (obj8(g, PLAYER_PAD_HELD + 1u) & 3u)) != 0u && obj8(g, PLAYER_CONTACT_KIND) != 0x36u) {
        g->x = index_2;
        g->y = index_3;
        keep_second_shot(g);
        clear_shooting_flag(g);
        player_to_wall_slide(g);
        return;
    }
    if ((obj8(g, PLAYER_FRAME_FLAGS) & 0x40u) == 0u) {
        index_4 = index_2;
        index_5 = index_3;
    } else {
        find_shot_slot(g);
        slot_4 = g->x;
        if (!g->z) {
            index_4 = (uint8_t)g->x;
            index_5 = index_3;
        } else {
            fire_second_shot(g);
            set_obj8(g, PLAYER_SCENE_FLAGS, obj8(g, PLAYER_SCENE_FLAGS) | 8u);
            set_near8(g, slot_4 + 0x3Cu, 0x92u);
            set_ram8(g, WRAM_PLAYER_MUZZLE, 0x92u);
            index_4 = slot_4;
            index_5 = (uint8_t)g->y;
        }
    }
    if ((obj8(g, PLAYER_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, PLAYER_MOVE_FLAGS, obj8(g, PLAYER_MOVE_FLAGS) | 4u);
        clear_shooting_flag(g);
        g->x = index_4;
        g->y = index_5;
        player_to_fall(g);
        return;
    }
    g->y = index_5;
    player_step_anim(g);
    if (((uint16_t)(obj16(g, PLAYER_MAX_FALL_SPEED) - obj16(g, PLAYER_Y_SPEED)) & 0x8000u) == 0u) {
        set_obj16(g, PLAYER_Y_SPEED, obj16(g, PLAYER_MAX_FALL_SPEED));
    }
    player_move_brake(g);
    g->x = index_4;
    apply_push_speed(g);
}

ROUTINE(player_air_sabre) {
    g->x = obj8(g, PLAYER_STEP);
    switch (obj8(g, PLAYER_STEP)) {
    case 0u: air_sabre_begin(g); break;
    case 2u: air_sabre_step(g); break;
    case 4u: air_sabre_done(g); break;
    default: break;
    }
}

ROUTINE(air_sabre_begin) {
    set_obj8(g, PLAYER_STEP, 2u);
    set_obj8(g, PLAYER_TERRAIN_OFF, 0u);
    set_obj8(g, PLAYER_Y_ACCEL, 0x40u);
    set_action_sprites(g);
    set_standing_hitbox(g);
    if (obj8(g, PLAYER_CHARACTER) == 0u) {
        set_obj8(g, PLAYER_TILE_SET, 0x34u);
        set_obj8(g, PLAYER_TILE_SET + 1u, 0xD3u);
    } else {
        set_obj8(g, PLAYER_TILE_SET, 0x47u);
        set_obj8(g, PLAYER_TILE_SET + 1u, 0xDBu);
    }
    set_a8(g, obj8(g, PLAYER_DOUBLE_SHOT_PHASE) + 0x0Eu);
    player_set_anim(g);
    set_obj8(g, PLAYER_DOUBLE_SHOT_PHASE, 0u);
    set_ram8(g, WRAM_PLAYER_MUZZLE, 7u);
}

ROUTINE(air_sabre_step) {
    if ((obj8(g, PLAYER_SOLID_SIDES) & 4u) != 0u) {
        set_obj8(g, PLAYER_DOUBLE_SHOT_PHASE, obj8(g, PLAYER_FRAME_FLAGS) & 0x0Fu);
        set_obj8(g, PLAYER_FLOOR_SNAP_OFF, 0u);
        if (obj8(g, PLAYER_WEAPON) != 0u && obj8(g, PLAYER_WEAPON) != 0x12u) {
            player_to_stand(g);
            return;
        }
        player_to_sabre(g);
        return;
    }
    if ((obj8(g, PLAYER_SOLID_SIDES) & 8u) != 0u) {
        set_obj8(g, PLAYER_Y_SPEED, 0u);
        set_obj8(g, PLAYER_Y_SPEED + 1u, 0u);
        if (obj8(g, PLAYER_WEAPON) != 0u && obj8(g, PLAYER_WEAPON) != 0x12u) {
            player_to_fall(g);
            return;
        }
    }
    set_obj8(g, PLAYER_X_SPEED, 0u);
    set_obj8(g, PLAYER_X_SPEED + 1u, 0u);
    set_obj8(g, PLAYER_X_ACCEL, 0u);
    set_air_speed(g);
    if ((obj8(g, PLAYER_Y_SPEED + 1u) & 0x80u) == 0u && (obj8(g, PLAYER_PAD_HELD + 1u) & 0x80u) == 0u) {
        set_obj8(g, PLAYER_Y_SPEED, 0u);
        set_obj8(g, PLAYER_Y_SPEED + 1u, 0u);
    }
    check_ceiling(g);
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    uint8_t index_3 = 0u;
    uint8_t index_4 = 0u;
    uint16_t slot = 0u;
    if (g->c) {
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    } else {
        check_walls(g);
        uint16_t slot_2 = g->x;
        uint16_t second = g->y;
        if (!g->c) {
            if (obj8(g, PLAYER_JUMP_FROM_AIR) != 0u) {
                player_to_jump(g);
                return;
            }
            index = (uint8_t)g->x;
            index_2 = (uint8_t)g->y;
        } else {
            if ((uint8_t)g->a == 0x3Eu) {
                if (obj8(g, PLAYER_HURT_OFF) == 0u) {
                    set_obj8(g, PLAYER_DAMAGE, 2u);
                    damage_player_knockback(g);
                    clear_shooting_flag(g);
                    return;
                }
            } else {
                if ((uint8_t)g->a != 0x3Fu) {
                    index = (uint8_t)g->x;
                    index_2 = (uint8_t)g->y;
                    if (obj8(g, PLAYER_WEAPON) != 0u && obj8(g, PLAYER_WEAPON) != 0x12u) {
                        g->x = index;
                        g->y = index_2;
                        player_to_fall(g);
                        return;
                    }
                    if ((obj8(g, PLAYER_FRAME_FLAGS) & 0x40u) == 0u) {
                        index_3 = index;
                        index_4 = index_2;
                    } else {
                        find_shot_slot(g);
                        slot = g->x;
                        if (!g->z) {
                            index_3 = (uint8_t)g->x;
                            index_4 = index_2;
                        } else {
                            g->y = index_2;
                            fire_sabre(g);
                            set_near8(g, slot + 0x3Cu, 7u);
                            set_ram8(g, WRAM_PLAYER_MUZZLE, 7u);
                            index_3 = slot;
                            index_4 = (uint8_t)g->y;
                        }
                    }
                    if ((obj8(g, PLAYER_FRAME_FLAGS) & 0x80u) != 0u) {
                        set_obj8(g, PLAYER_MOVE_FLAGS, obj8(g, PLAYER_MOVE_FLAGS) | 4u);
                        g->x = index_3;
                        g->y = index_4;
                        player_to_fall(g);
                        return;
                    }
                    g->y = index_4;
                    player_step_anim(g);
                    if (((uint16_t)(obj16(g, PLAYER_MAX_FALL_SPEED) - obj16(g, PLAYER_Y_SPEED)) & 0x8000u) == 0u) {
                        set_obj16(g, PLAYER_Y_SPEED, obj16(g, PLAYER_MAX_FALL_SPEED));
                    }
                    player_move_brake(g);
                    g->x = index_3;
                    apply_push_speed(g);
                    return;
                }
                if (obj8(g, PLAYER_HURT_OFF) == 0u) {
                    clear_shooting_flag(g);
                    set_obj8(g, PLAYER_HEALTH, 0x80u);
                    set_obj8(g, PLAYER_INVULNERABLE, 0x80u);
                    set_obj8(g, PLAYER_WALL_DASH_OFF, 0u);
                    set_a8(g, 0x0Cu);
                    g->x = (uint8_t)slot_2;
                    g->y = (uint8_t)second;
                    player_set_state(g);
                    return;
                }
            }
            index = (uint8_t)g->x;
            index_2 = (uint8_t)g->y;
        }
    }
    if (obj8(g, PLAYER_WEAPON) != 0u && obj8(g, PLAYER_WEAPON) != 0x12u) {
        g->x = index;
        g->y = index_2;
        player_to_fall(g);
        return;
    }
    if ((obj8(g, PLAYER_FRAME_FLAGS) & 0x40u) == 0u) {
        index_3 = index;
        index_4 = index_2;
    } else {
        find_shot_slot(g);
        slot = g->x;
        if (!g->z) {
            index_3 = (uint8_t)g->x;
            index_4 = index_2;
        } else {
            g->y = index_2;
            fire_sabre(g);
            set_near8(g, slot + 0x3Cu, 7u);
            set_ram8(g, WRAM_PLAYER_MUZZLE, 7u);
            index_3 = slot;
            index_4 = (uint8_t)g->y;
        }
    }
    if ((obj8(g, PLAYER_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, PLAYER_MOVE_FLAGS, obj8(g, PLAYER_MOVE_FLAGS) | 4u);
        g->x = index_3;
        g->y = index_4;
        player_to_fall(g);
        return;
    }
    g->y = index_4;
    player_step_anim(g);
    if (((uint16_t)(obj16(g, PLAYER_MAX_FALL_SPEED) - obj16(g, PLAYER_Y_SPEED)) & 0x8000u) == 0u) {
        set_obj16(g, PLAYER_Y_SPEED, obj16(g, PLAYER_MAX_FALL_SPEED));
    }
    player_move_brake(g);
    g->x = index_3;
    apply_push_speed(g);
}

ROUTINE(air_sabre_done) {
    (void)g;
}

ROUTINE(keep_first_shot) {
    uint8_t index = 0u;
    if ((obj8(g, PLAYER_SCENE_FLAGS) & 2u) != 0u) {
        index = (uint8_t)g->x;
    } else {
        uint8_t first_shot_ready = obj8(g, PLAYER_FIRST_SHOT_READY);
        if (first_shot_ready == 0u) {
            index = first_shot_ready;
        } else {
            uint8_t value = 0u;
            if (obj8(g, PLAYER_CHARACTER) != 0u) {
                value = rom8(g, KEEP_FIRST_SHOT_SHOT_LEVEL + first_shot_ready);
            } else {
                value = 6u;
            }
            set_obj8(g, PLAYER_SHOT_LEVEL, value);
            set_obj8(g, PLAYER_FIRST_SHOT_READY, 0u);
            set_obj8(g, PLAYER_SHOT_TILE_OFFSET, 8u);
            index = first_shot_ready;
        }
    }
    g->x = index;
}

ROUTINE(keep_second_shot) {
    uint8_t index = 0u;
    if ((obj8(g, PLAYER_SCENE_FLAGS) & 8u) != 0u) {
        index = (uint8_t)g->x;
    } else {
        uint8_t second_shot_ready = obj8(g, PLAYER_SECOND_SHOT_READY);
        if (second_shot_ready != 0u) {
            uint8_t value = 0u;
            if (obj8(g, PLAYER_CHARACTER) != 0u) {
                value = 8u;
            } else {
                value = rom8(g, KEEP_FIRST_SHOT_SHOT_LEVEL + second_shot_ready);
            }
            set_obj8(g, PLAYER_SHOT_LEVEL, value);
            set_obj8(g, PLAYER_SECOND_SHOT_READY, 0u);
            set_obj8(g, PLAYER_SHOT_TILE_OFFSET, 0u);
            g->x = second_shot_ready;
            charge_reset_unless_sabre(g);
            return;
        }
        index = second_shot_ready;
    }
    g->x = index;
}

ROUTINE(keep_sabre) {
    if ((obj8(g, 0xA5u) & 8u) != 0u) {
        return;
    }
    if (obj8(g, 0xB7u) == 0u) {
        return;
    }
    set_obj8(g, 0x59u, 0x20u);
    set_obj8(g, 0xB7u, 0u);
    set_obj8(g, 0xA9u, 0u);
    charge_reset(g);
}

ROUTINE(fire_first_shot) {
    uint16_t slot = g->x;
    uint8_t value = (obj8(g, PLAYER_CHARACTER) << 1) + obj8(g, PLAYER_FIRST_SHOT_READY);
    set_near8(g, slot + OBJ_TYPE, rom8(g, FIRE_FIRST_SHOT_TYPE + value));
    set_ram8(g, WRAM_SHOT_FIRED, rom8(g, FIRE_FIRST_SHOT_TYPE + value) + 1u);
    set_obj8(g, PLAYER_FIRST_SHOT_READY, 0u);
    set_near8(g, slot + OBJ_TILE_BASE, 8u);
    set_near8(g, slot + OBJ_LAYER, 0u);
    set_near8(g, slot + OBJ_PARAM, obj8(g, PLAYER_CHARACTER));
    play_sound_centred(g, 5u);
    set_near8(g, slot, near8(g, slot) + 1u);
    add_obj8(g, PLAYER_SHOT_COUNT, 1);
    g->a = (uint8_t)g->a;
    g->y = value;
}

ROUTINE(fire_second_shot) {
    uint16_t slot = g->x;
    set_near8(g, slot + OBJ_TILE_BASE, 0u);
    set_obj8(g, PLAYER_DOUBLE_SHOT_PHASE, 0u);
    set_near8(g, slot + OBJ_LAYER, 4u);
    uint8_t value = (obj8(g, PLAYER_CHARACTER) << 1) + obj8(g, PLAYER_SECOND_SHOT_READY);
    set_near8(g, slot + OBJ_TYPE, rom8(g, FIRE_SECOND_SHOT_TYPE + value));
    set_ram8(g, WRAM_SHOT_FIRED, rom8(g, FIRE_SECOND_SHOT_TYPE + value) + 1u);
    set_obj8(g, PLAYER_SECOND_SHOT_READY, 0u);
    g->a = ram8(g, WRAM_SHOT_FIRED);
    g->y = value;
    charge_reset_unless_sabre(g);
    set_near8(g, slot + OBJ_PARAM, obj8(g, PLAYER_CHARACTER));
    play_sound_centred(g, 5u);
    set_near8(g, slot, near8(g, slot) + 1u);
    add_obj8(g, PLAYER_SHOT_COUNT, 1);
}

ROUTINE(fire_sabre) {
    uint16_t slot = g->x;
    set_near8(g, slot + OBJ_TILE_BASE, 0u);
    set_obj8(g, PLAYER_DOUBLE_SHOT_PHASE, 0u);
    set_near8(g, slot + OBJ_LAYER, 4u);
    set_near8(g, slot + OBJ_TYPE, 2u);
    set_near8(g, slot + OBJ_PARAM, obj8(g, PLAYER_CHARACTER));
    set_obj8(g, PLAYER_SABRE_READY, 0u);
    charge_reset(g);
    set_near8(g, slot, near8(g, slot) + 1u);
    add_obj8(g, PLAYER_SHOT_COUNT, 1);
}

ROUTINE(clear_shooting_flag) {
    set_obj8(g, PLAYER_SHOT_FLAGS, obj8(g, PLAYER_SHOT_FLAGS) & 0xFEu);
}

ROUTINE(leave_stage_begin) {
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, ram16(g, WRAM_CAMERA_Y));
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_Y, ram16(g, WRAM_CAMERA_Y));
    set_ram16(g, WRAM_CAMERA_WINDOW_TOP, 0xFFE0u);
    set_ram16(g, WRAM_CAMERA_WINDOW_LEFT, 0xFFE0u);
    set_ram16(g, WRAM_CAMERA_WINDOW_BOTTOM, 0x0120u);
    set_ram16(g, WRAM_CAMERA_WINDOW_RIGHT, 0x0120u);
    add_obj8(g, PLAYER_INVULNERABLE, 1);
    load_weapon_palette(g);
    uint16_t slot = g->x;
    play_sound_centred(g, 3u);
    set_obj8(g, PLAYER_CHARGE_FLASH_LEVEL, 0u);
    if ((obj8(g, PLAYER_SOLID_SIDES) & 4u) == 0u) {
        set_obj8(g, PLAYER_STEP, 2u);
        set_state_speed(g);
        set_a8(g, 0x57u);
        player_set_anim(g);
        return;
    }
    set_obj8(g, PLAYER_STEP, 4u);
    uint8_t index_2 = 0u;
    if (ram8(g, WRAM_STAGE) == 0u) {
        index_2 = slot;
    } else {
        uint8_t index = 0u;
        if ((int16_t)((obj16(g, PLAYER_X) - ram16(g, WRAM_CAMERA_X)) - 0x0080u) >= 0) {
            index = 0u;
        } else {
            index = 0x40u;
        }
        set_obj8(g, PLAYER_FACING, index);
        index_2 = index;
    }
    uint16_t value = 0u;
    if ((obj16(g, PLAYER_FACING_WORD) & 0x4000u) != 0u) {
        value = 0x0178u;
    } else {
        value = 0xFE88u;
    }
    set_obj16(g, PLAYER_X_SPEED, value);
    set_obj16(g, PLAYER_TILE_SET, (uint16_t)X_MOVE_FRAME_TILES);
    g->x = index_2;
    set_move_sprites(g);
    g->a = (high_byte((uint16_t)X_MOVE_FRAME_TILES) << 8) | (uint8_t)g->a;
}

ROUTINE(leave_stage_fall) {
    if ((obj8(g, PLAYER_TERRAIN_TOUCH) & 4u) == 0u) {
        player_move_brake(g);
        return;
    }
    set_obj8(g, PLAYER_STEP, 0u);
    set_obj8(g, PLAYER_FLOOR_SNAP_OFF, 0u);
}

ROUTINE(leave_stage_walk) {
    set_obj8(g, PLAYER_STEP, 6u);
    if (ram8(g, WRAM_BOSS_MUSIC_ON) != 0u && ram8(g, WRAM_FINAL_STAGE) != 5u && (ram8(g, WRAM_STAGE) != 0x0Cu && (ram8(g, WRAM_STAGE) >= 9u || ram8(g, WRAM_SKIP_WEAPON_GET) == 0u))) {
        set_obj8(g, PLAYER_SCENE_TIMER, 0xF8u);
        set_obj8(g, 0x8Cu, 0u);
    } else {
        set_obj8(g, PLAYER_SCENE_TIMER, 0x20u);
        set_obj8(g, 0x8Cu, 0u);
    }
    set_a8(g, 0x50u);
    player_set_anim(g);
}

ROUTINE(leave_stage_music) {
    set_obj8(g, PLAYER_STEP, 8u);
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (ram8(g, WRAM_BOSS_MUSIC_ON) == 0u) {
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    } else if (ram8(g, WRAM_FINAL_STAGE) == 5u) {
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    } else if (ram8(g, WRAM_STAGE) == 0x0Cu) {
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    } else if (ram8(g, WRAM_STAGE) < 9u && ram8(g, WRAM_SKIP_WEAPON_GET) != 0u) {
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    } else {
        set_a8(g, 0x24u);
        sound_play_song_long(g);
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    }
    g->x = index;
    g->y = index_2;
}

ROUTINE(leave_stage_weapon) {
    if ((obj8(g, PLAYER_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, PLAYER_STEP, 0x0Cu);
        set_obj8(g, PLAYER_TERRAIN_OFF, 0x0Cu);
        set_a8(g, 0x7Fu);
        player_set_anim(g);
        return;
    }
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if ((obj8(g, PLAYER_FRAME_FLAGS) & 1u) == 0u) {
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    } else {
        play_sound_centred(g, 0x1Du);
        spawn_weapon_aura(g);
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    }
    g->x = index;
    g->y = index_2;
    player_step_anim(g);
}

ROUTINE(leave_stage_pose) {
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if ((obj8(g, PLAYER_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    } else {
        set_obj8(g, PLAYER_STEP, 0x0Eu);
        add_obj8(g, PLAYER_TERRAIN_OFF, 1);
        play_sound_centred(g, 0x11u);
        set_obj16(g, PLAYER_X_SPEED, 0u);
        set_obj16(g, PLAYER_Y_SPEED, 0x0AA6u);
        g->a = 0x0A7Du;
        player_set_anim(g);
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    }
    g->y = index_2;
    player_step_anim(g);
    g->x = index;
}

ROUTINE(leave_stage_rise) {
    uint16_t slot = g->x;
    uint16_t second = g->y;
    player_move(g);
    check_far_off_screen(g);
    if (!g->c) {
        return;
    }
    set_ram8(g, WRAM_STAGE_END, 0xFFu);
    set_a8(g, 0x18u);
    player_set_state(g);
    g->x = (uint8_t)slot;
    g->y = (uint8_t)second;
}

ROUTINE(player_ladder_grab) {
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (obj8(g, PLAYER_STEP) != 0u) {
        index = obj8(g, PLAYER_STEP);
        index_2 = (uint8_t)g->y;
    } else {
        add_obj8(g, PLAYER_STEP, 1);
        set_move_sprites(g);
        uint16_t value = 0u;
        if ((obj8(g, PLAYER_LADDER_OFFSET) & 0x80u) == 0u) {
            value = obj8(g, PLAYER_LADDER_OFFSET);
        } else {
            value = obj8(g, PLAYER_LADDER_OFFSET) | 0xFF00u;
        }
        set_obj16(g, PLAYER_X, value + obj16(g, PLAYER_X));
        set_obj16(g, PLAYER_X, (obj16(g, PLAYER_X) & 0xFFF0u) + 8u);
        set_obj16(g, PLAYER_PUSH_X_SPEED, 0u);
        set_obj8(g, PLAYER_SHOOT_POSE_TIMER, 0u);
        g->a = (high_byte(obj16(g, PLAYER_X)) << 8) | 0x76u;
        player_set_anim(g);
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    }
    if ((obj8(g, PLAYER_FRAME_FLAGS) & 0x80u) != 0u) {
        set_a8(g, obj8(g, PLAYER_TIMER));
        g->x = index;
        g->y = index_2;
        player_set_state(g);
        return;
    }
    uint8_t shoot_pose_timer = obj8(g, PLAYER_SHOOT_POSE_TIMER);
    if ((shoot_pose_timer & 0x80u) == 0u) {
        add_obj8(g, PLAYER_SHOOT_POSE_TIMER, -1);
        if ((obj8(g, PLAYER_SHOOT_POSE_TIMER) & 0x80u) != 0u) {
            set_a8(g, 0x76u);
            player_set_anim(g);
            set_obj8(g, PLAYER_SHOOT_POSE_OFFSET, 0x50u);
            return;
        }
    }
    g->x = shoot_pose_timer;
    g->y = index_2;
    player_step_anim(g);
}

ROUTINE(player_ladder_climb_off) {
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (obj8(g, PLAYER_STEP) != 0u) {
        index = obj8(g, PLAYER_STEP);
        index_2 = (uint8_t)g->y;
    } else {
        add_obj8(g, PLAYER_STEP, 1);
        set_obj16(g, PLAYER_Y, (obj16(g, PLAYER_Y) & 0xFFF0u) - 7u);
        set_obj16(g, PLAYER_Y_SPEED, 0x0200u);
        set_obj8(g, PLAYER_SHOOT_POSE_TIMER, 0u);
        set_obj8(g, PLAYER_TIMER, 4u);
        g->a = 0x0277u;
        player_set_anim(g);
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    }
    if (obj8(g, PLAYER_TIMER) != 0u) {
        add_obj8(g, PLAYER_TIMER, -1);
        g->x = index;
        g->y = index_2;
        player_move_y(g);
        return;
    }
    set_obj8(g, PLAYER_Y_SPEED, 0u);
    set_obj8(g, PLAYER_Y_SPEED + 1u, 0u);
    if ((obj8(g, PLAYER_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, PLAYER_TERRAIN_OFF, 0u);
        g->x = index;
        g->y = index_2;
        player_to_stand(g);
        return;
    }
    uint8_t shoot_pose_timer = obj8(g, PLAYER_SHOOT_POSE_TIMER);
    if ((shoot_pose_timer & 0x80u) == 0u) {
        add_obj8(g, PLAYER_SHOOT_POSE_TIMER, -1);
        if ((obj8(g, PLAYER_SHOOT_POSE_TIMER) & 0x80u) != 0u) {
            set_a8(g, 0x77u);
            player_set_anim(g);
            set_obj8(g, PLAYER_SHOOT_POSE_OFFSET, 0x50u);
            return;
        }
    }
    g->x = shoot_pose_timer;
    g->y = index_2;
    player_step_anim(g);
}

ROUTINE(player_ladder_climb_down) {
    uint8_t index = 0u;
    if (obj8(g, PLAYER_STEP) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, PLAYER_STEP, 1);
        set_obj16(g, PLAYER_X, (obj16(g, PLAYER_X) & 0xFFF0u) + 8u);
        set_obj8(g, PLAYER_SHOOT_POSE_TIMER, 0u);
        g->a = (high_byte(obj16(g, PLAYER_X)) << 8) | 0x78u;
        player_set_anim(g);
        index = (uint8_t)g->y;
    }
    if ((obj8(g, PLAYER_FRAME_FLAGS) & 0x80u) != 0u) {
        add_obj16(g, PLAYER_Y, 24);
        player_to_ladder_climb(g);
        g->y = index;
        player_ladder(g);
        return;
    }
    uint8_t shoot_pose_timer = obj8(g, PLAYER_SHOOT_POSE_TIMER);
    if ((shoot_pose_timer & 0x80u) == 0u) {
        add_obj8(g, PLAYER_SHOOT_POSE_TIMER, -1);
        if ((obj8(g, PLAYER_SHOOT_POSE_TIMER) & 0x80u) != 0u) {
            set_a8(g, 0x78u);
            player_set_anim(g);
            set_obj8(g, PLAYER_SHOOT_POSE_OFFSET, 0x50u);
            return;
        }
    }
    g->x = shoot_pose_timer;
    g->y = index;
    player_step_anim(g);
}

static uint8_t probe_below(Game *g, uint8_t distance_down) {
    set_obj8(g, PLAYER_PROBE_Y, distance_down);
    player_probe(g);
    return (uint8_t)g->a;
}

static void start_climbing(Game *g) {
    add_obj8(g, PLAYER_STEP, 1);
    add_obj8(g, PLAYER_TERRAIN_OFF, 1);
    set_obj8(g, PLAYER_SOLID_SIDES, 0u);
    set_obj8(g, PLAYER_TERRAIN_TOUCH, 0u);
    set_obj8(g, PLAYER_CONTACT, 0u);
    set_state_speed(g);
    player_set_run_speed(g);
    posed_anim(g, 0x29u);
}

static bool head_is_blocked(Game *g) {
    if (!held(g, PAD_UP)) {
        return false;
    }
    set_obj8(g, PLAYER_PROBE_X, 0u);
    return probe_below(g, 0xEAu) >= TILE_SOLID;
}

static void choose_climb_speed(Game *g) {
    set_obj16(g, PLAYER_Y_SPEED, 0u);
    if (!head_is_blocked(g)) {
        uint16_t speed = held(g, PAD_UP) && !held(g, PAD_DOWN) ? 0x0178u : 0xFE88u;
        if (held(g, PAD_UP | PAD_DOWN)) {
            set_obj16(g, PLAYER_Y_SPEED, speed);
        }
        g->x = (uint8_t)speed;
    }
    g->a = ram16(g, WRAM_ARMOUR) & ARMOUR_LEGS_AND_BODY;
    if (g->a == ARMOUR_LEGS_AND_BODY) {
        set_obj16(g, PLAYER_Y_SPEED, obj16(g, PLAYER_Y_SPEED) << 1);
    }
}

static bool leave_ladder(Game *g) {
    uint8_t tile = probe_below(g, obj8(g, PLAYER_CHARACTER) != 0u ? 4u : 0u);
    if (tile == TILE_LADDER_TOP && held(g, PAD_UP)) {
        enter_state(g, 0x26u);
        return true;
    }
    if (tile == 0u || pressed(g, PAD_JUMP)) {
        set_obj8(g, PLAYER_TERRAIN_OFF, 0u);
        player_to_fall(g);
        return true;
    }
    if (probe_below(g, 0x10u) == TILE_LADDER_FOOT) {
        set_obj8(g, PLAYER_TERRAIN_OFF, 0u);
        player_to_stand(g);
        return true;
    }
    return false;
}

static void end_pose_or_step(Game *g, uint8_t number) {
    g->x = obj8(g, PLAYER_SHOOT_POSE_TIMER);
    if ((g->x & 0x80u) == 0u && (count_down(g, PLAYER_SHOOT_POSE_TIMER) & 0x80u) != 0u) {
        set_anim_here(g, number);
        set_obj8(g, PLAYER_SHOOT_POSE_OFFSET, 0x50u);
        set_a8(g, 0x50u);
        return;
    }
    set_a8(g, number);
    player_step_anim(g);
}

ROUTINE(player_ladder) {
    g->x = obj8(g, PLAYER_STEP);
    if (g->x == 0u) {
        start_climbing(g);
    }
    if (wants_shot(g)) {
        read_facing(g);
        shoot_in_place(g, 0x29u);
    }
    choose_climb_speed(g);
    if (leave_ladder(g)) {
        return;
    }
    if ((obj8(g, PLAYER_SHOOT_POSE_TIMER) & 0x80u) != 0u) {
        if (obj8(g, PLAYER_Y_SPEED + 1u) == 0u) {
            set_a8(g, 0u);
            return;
        }
        player_move_y(g);
    }
    end_pose_or_step(g, 0x79u);
}

ROUTINE(player_ride_armour) {
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (obj8(g, PLAYER_STEP) != 0u) {
        index = obj8(g, PLAYER_STEP);
        index_2 = (uint8_t)g->y;
    } else {
        add_obj8(g, PLAYER_STEP, 1);
        set_obj8(g, PLAYER_SHOT_CONTROL, obj8(g, PLAYER_SHOT_CONTROL) & 0xFBu);
        set_obj8(g, PLAYER_HYPER_STEP, 0u);
        set_a8(g, obj8(g, PLAYER_SCENE_ANIM));
        player_set_anim(g);
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    }
    g->x = index;
    g->y = index_2;
    player_step_anim(g);
}

ROUTINE(new_power_begin) {
    set_obj8(g, PLAYER_STEP, 2u);
    set_obj8(g, PLAYER_WEAPON, 0u);
    set_obj8(g, PLAYER_CHARGE_STATE, 0u);
    set_obj8(g, PLAYER_SHOT_LEVEL, 0u);
    set_obj8(g, PLAYER_CHARGE_FLASH_TIMER, 0u);
    set_obj8(g, PLAYER_CHARGE_FLASH_LEVEL, 0u);
    set_obj8(g, PLAYER_FIRST_SHOT_READY, 0u);
    set_obj8(g, PLAYER_SECOND_SHOT_READY, 0u);
    set_obj8(g, PLAYER_SABRE_READY, 0u);
    set_ram8(g, WRAM_WEAPON_BAR_STATE, 4u);
    play_sound_centred(g, 3u);
    set_obj8(g, PLAYER_SHOT_LIMIT, 3u);
    g->x = 0x0030u;
    g->y = 0x0040u;
    load_palette_set_at(g);
    load_weapon_palette(g);
    clear_shots(g);
    set_obj8(g, PLAYER_SCENE_TIMER, 0x0Au);
    set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 0x0Au);
    set_ram8(g, WRAM_PAUSE_OFF, 0x0Au);
    set_move_sprites(g);
    set_a8(g, 0x50u);
    player_set_anim(g);
}

ROUTINE(new_power_wait) {
    add_obj8(g, PLAYER_SCENE_TIMER, -1);
    if (obj8(g, PLAYER_SCENE_TIMER) == 0u) {
        set_obj8(g, PLAYER_STEP, 4u);
        set_obj8(g, PLAYER_SCENE_TIMER, 0xC8u);
    }
}

ROUTINE(new_power_shoot) {
    add_obj8(g, PLAYER_SCENE_TIMER, -1);
    if (obj8(g, PLAYER_SCENE_TIMER) == 0u) {
        set_ram8(g, WRAM_WEAPON_SWITCH_OFF, 0u);
        set_ram8(g, WRAM_PAUSE_OFF, 0u);
        set_a8(g, 0x1Eu);
        player_set_state(g);
        return;
    }
    set_a8(g, 0u);
    shoot_standing(g);
    uint8_t shoot_pose_timer = obj8(g, PLAYER_SHOOT_POSE_TIMER);
    if ((shoot_pose_timer & 0x80u) == 0u) {
        add_obj8(g, PLAYER_SHOOT_POSE_TIMER, -1);
        if ((obj8(g, PLAYER_SHOOT_POSE_TIMER) & 0x80u) != 0u) {
            set_a8(g, 0x50u);
            player_set_anim(g);
            set_obj8(g, PLAYER_SHOOT_POSE_OFFSET, 0x50u);
            return;
        }
    }
    g->x = shoot_pose_timer;
    player_step_anim(g);
}

ROUTINE(player_no_state_42) {
    (void)g;
}

ROUTINE(player_no_state_44) {
    (void)g;
}

ROUTINE(player_empty_2) {
    (void)g;
}

ROUTINE(teleport_out_begin) {
    set_obj8(g, PLAYER_STEP, 2u);
    set_move_sprites(g);
    set_a8(g, 0x7Fu);
    player_set_anim(g);
}

ROUTINE(teleport_out_pose) {
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if ((obj8(g, PLAYER_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    } else {
        set_obj8(g, PLAYER_STEP, 4u);
        set_obj8(g, PLAYER_TERRAIN_OFF, 4u);
        set_obj8(g, PLAYER_INVULNERABLE, 4u);
        play_sound_centred(g, 0x11u);
        set_obj16(g, PLAYER_X_SPEED, 0u);
        set_obj16(g, PLAYER_Y_SPEED, 0x0AA6u);
        set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, ram16(g, WRAM_CAMERA_X));
        set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, ram16(g, WRAM_CAMERA_X));
        set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, ram16(g, WRAM_CAMERA_Y));
        set_ram16(g, WRAM_CAMERA_TARGET_MAX_Y, ram16(g, WRAM_CAMERA_Y));
        g->a = (ram8(g, WRAM_CAMERA_Y + 1u) << 8) | 0x7Du;
        player_set_anim(g);
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    }
    g->y = index_2;
    player_step_anim(g);
    g->x = index;
}

ROUTINE(teleport_out_rise) {
    uint16_t slot = g->x;
    uint16_t second = g->y;
    player_move_y(g);
    check_far_off_screen(g);
    if (!g->c) {
        return;
    }
    uint8_t message_flags = ram8(g, WRAM_MESSAGE_FLAGS + 1u);
    set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, message_flags & 0xDFu);
    if ((message_flags & 0x20u) == 0u) {
        set_ram8(g, WRAM_STAGE_END, 0xFFu);
    }
    set_a8(g, 0x18u);
    player_set_state(g);
    g->x = (uint8_t)slot;
    g->y = (uint8_t)second;
}

ROUTINE(player_weapon_pose) {
    if (obj8(g, PLAYER_STEP) == 0u) {
        add_obj8(g, PLAYER_STEP, 1);
        set_a8(g, 0x84u);
        player_set_anim(g);
        return;
    }
    if ((obj8(g, PLAYER_FRAME_FLAGS) & 0x80u) != 0u) {
        g->x = obj8(g, PLAYER_STEP);
        player_to_stand(g);
        return;
    }
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if ((obj8(g, PLAYER_FRAME_FLAGS) & 1u) == 0u) {
        index = obj8(g, PLAYER_STEP);
        index_2 = (uint8_t)g->y;
    } else {
        play_sound_centred(g, 0x1Du);
        spawn_weapon_aura(g);
        index = (uint8_t)g->x;
        index_2 = (uint8_t)g->y;
    }
    g->x = index;
    g->y = index_2;
    player_step_anim(g);
}

ROUTINE(player_scene_walk) {
    g->x = obj8(g, PLAYER_STEP);
    switch (obj8(g, PLAYER_STEP)) {
    case 0u: scene_walk_begin(g); break;
    case 2u: scene_walk_fall(g); break;
    case 4u: scene_walk_turn(g); break;
    case 6u: scene_walk_step(g); break;
    case 8u: scene_walk_done(g); break;
    default: break;
    }
}

ROUTINE(scene_walk_begin) {
    set_obj8(g, PLAYER_SHOOT_POSE_OFFSET, 0x50u);
    if ((obj8(g, PLAYER_SOLID_SIDES) & 4u) != 0u) {
        set_obj8(g, PLAYER_STEP, 4u);
        return;
    }
    set_obj8(g, PLAYER_STEP, 2u);
    set_a8(g, 0x57u);
    player_set_anim(g);
    set_state_speed(g);
}

ROUTINE(scene_walk_fall) {
    if ((obj8(g, PLAYER_SOLID_SIDES) & 4u) == 0u) {
        player_move_brake(g);
        return;
    }
    set_obj8(g, PLAYER_STEP, 4u);
}

ROUTINE(scene_walk_turn) {
    set_obj8(g, PLAYER_STEP, 6u);
    set_obj8(g, PLAYER_FLOOR_SNAP_OFF, 0u);
    set_a8(g, 0x5Cu);
    player_set_anim(g);
    uint16_t index = 0u;
    if ((uint16_t)(obj16(g, PLAYER_X) - ram16(g, WRAM_CAMERA_X)) < 0x0030u) {
        index = 0x0178u;
    } else {
        index = 0xFE88u;
    }
    set_obj16(g, PLAYER_X_SPEED, index);
    uint8_t value = 0u;
    if ((obj8(g, PLAYER_X_SPEED + 1u) & 0x80u) != 0u) {
        value = 0u;
    } else {
        value = 0x40u;
    }
    set_obj8(g, PLAYER_FACING, value);
    g->a = (high_byte((uint16_t)(obj16(g, PLAYER_X) - ram16(g, WRAM_CAMERA_X))) << 8) | value;
    g->x = (uint8_t)index;
    g->y = (uint8_t)g->y;
}

ROUTINE(player_walk_to_x) {
    g->x = obj8(g, PLAYER_STEP);
    switch (obj8(g, PLAYER_STEP)) {
    case 0u: walk_to_x_begin(g); break;
    case 2u: scene_walk_fall(g); break;
    case 4u: walk_to_x_turn(g); break;
    case 6u: walk_to_x_step(g); break;
    case 8u: walk_to_x_wait(g); break;
    default: break;
    }
}

ROUTINE(walk_to_x_begin) {
    set_obj8(g, PLAYER_SHOOT_POSE_OFFSET, 0x50u);
    set_move_sprites(g);
    if ((obj8(g, PLAYER_SOLID_SIDES) & 4u) != 0u) {
        set_obj8(g, PLAYER_STEP, 4u);
        return;
    }
    set_obj8(g, PLAYER_STEP, 2u);
    set_a8(g, 0x57u);
    player_set_anim(g);
    g->x = 0x00AEu;
    set_speed_from_table(g);
}

ROUTINE(walk_to_x_turn) {
    set_obj8(g, PLAYER_STEP, 6u);
    set_obj8(g, PLAYER_FLOOR_SNAP_OFF, 0u);
    set_a8(g, 0x5Cu);
    player_set_anim(g);
    uint16_t index = 0u;
    if (obj16(g, PLAYER_X) < obj16(g, PLAYER_WALK_TARGET_X)) {
        index = 0x0178u;
    } else {
        index = 0xFE88u;
    }
    set_obj16(g, PLAYER_X_SPEED, index);
    uint8_t value = 0u;
    if ((obj8(g, PLAYER_X_SPEED + 1u) & 0x80u) != 0u) {
        value = 0u;
    } else {
        value = 0x40u;
    }
    set_obj8(g, PLAYER_FACING, value);
    g->a = (obj8(g, PLAYER_X + 1u) << 8) | value;
    g->x = (uint8_t)index;
    g->y = (uint8_t)g->y;
}

ROUTINE(walk_to_x_step) {
    uint16_t value = 0u;
    if (((uint16_t)(obj16(g, PLAYER_X) - obj16(g, PLAYER_WALK_TARGET_X)) & 0x8000u) == 0u) {
        value = obj16(g, PLAYER_X) - obj16(g, PLAYER_WALK_TARGET_X);
    } else {
        value = 0u - (obj16(g, PLAYER_X) - obj16(g, PLAYER_WALK_TARGET_X));
    }
    if (value < 2u) {
        set_obj8(g, PLAYER_STEP, 8u);
        g->a = (high_byte(value) << 8) | 0x50u;
        player_set_anim(g);
        set_obj8(g, PLAYER_FACING, 0x40u);
        return;
    }
    uint8_t value_2 = 0u;
    uint8_t value_3 = 0u;
    if ((obj8(g, PLAYER_SOLID_SIDES) & 4u) != 0u) {
        player_move_x(g);
        value_2 = high_byte(g->a);
        value_3 = (uint8_t)g->a;
    } else {
        set_obj8(g, PLAYER_STEP, 0u);
        value_2 = high_byte(value);
        value_3 = obj8(g, PLAYER_SOLID_SIDES);
    }
    g->a = (value_2 << 8) | value_3;
    player_step_anim(g);
}

ROUTINE(walk_to_x_wait) {
    uint16_t second = g->y;
    uint8_t index_3 = 0u;
    uint8_t index_4 = 0u;
    if (ram8(g, WRAM_MESSAGE_RUNNING) != 0u && ram8(g, WRAM_MESSAGE_PAUSED) == 0u && ram8(g, WRAM_MESSAGE_CUE) == 2u) {
        uint8_t index_2 = 0u;
        if (obj8(g, PLAYER_LAST_TILE_SET) == 0x45u) {
            index_2 = (uint8_t)g->x;
        } else {
            set_move_sprites(g);
            index_2 = (uint8_t)g->x;
        }
        if (0x87u == obj8(g, PLAYER_ANIM)) {
            index_3 = index_2;
            index_4 = second;
        } else {
            set_a8(g, 0x87u);
            player_set_anim(g);
            index_3 = (uint8_t)g->x;
            index_4 = (uint8_t)g->y;
        }
    } else {
        uint8_t index = 0u;
        if (obj8(g, PLAYER_LAST_TILE_SET) == 0x45u) {
            index = (uint8_t)g->x;
        } else {
            set_move_sprites(g);
            index = (uint8_t)g->x;
        }
        if (0x50u == obj8(g, PLAYER_ANIM)) {
            index_3 = index;
            index_4 = second;
        } else {
            set_a8(g, 0x50u);
            player_set_anim(g);
            index_3 = (uint8_t)g->x;
            index_4 = (uint8_t)g->y;
        }
    }
    g->y = index_4;
    player_step_anim(g);
    g->x = index_3;
}

ROUTINE(player_ray_splasher) {
    if (obj8(g, PLAYER_WEAPON) == 0x0Au) {
        g->x = obj8(g, PLAYER_STEP);
        switch (obj8(g, PLAYER_STEP)) {
        case 0u: raise_arm_begin(g); break;
        case 2u: raise_arm_step(g); break;
        default: break;
        }
        return;
    }
    if ((obj8(g, PLAYER_SOLID_SIDES) & 4u) != 0u) {
        player_to_stand(g);
        player_step_anim(g);
        return;
    }
    player_to_fall(g);
    player_step_anim(g);
}

ROUTINE(player_gravity_well) {
    if (obj8(g, PLAYER_WEAPON) == 0x0Cu) {
        g->x = obj8(g, PLAYER_STEP);
        switch (obj8(g, PLAYER_STEP)) {
        case 0u: gravity_well_begin(g); break;
        case 2u: gravity_well_raise_arm(g); break;
        case 4u: gravity_well_wait(g); break;
        default: break;
        }
        return;
    }
    if ((obj8(g, PLAYER_SOLID_SIDES) & 4u) != 0u) {
        player_to_stand(g);
        player_step_anim(g);
        return;
    }
    player_to_fall(g);
    player_step_anim(g);
}

ROUTINE(gravity_well_begin) {
    set_ram8(g, WRAM_PLAYER_FLAGS, ram8(g, WRAM_PLAYER_FLAGS) | 8u);
    raise_arm_begin(g);
}

ROUTINE(raise_arm_begin) {
    set_action_sprites(g);
    set_obj8(g, PLAYER_TERRAIN_OFF, 0u);
    add_obj8(g, PLAYER_STEP, 1);
    add_obj8(g, PLAYER_STEP, 1);
    uint8_t value = 0u;
    if ((obj8(g, PLAYER_SOLID_SIDES) & 4u) != 0u) {
        value = 0x23u;
    } else {
        value = 0x24u;
    }
    set_a8(g, value);
    player_set_anim(g);
    gravity_well_raise_arm(g);
}

ROUTINE(gravity_well_raise_arm) {
    if ((obj8(g, PLAYER_FRAME_FLAGS) & 0x20u) == 0u) {
        raise_arm_step(g);
        return;
    }
    add_obj8(g, PLAYER_STEP, 1);
    add_obj8(g, PLAYER_STEP, 1);
}

ROUTINE(raise_arm_step) {
    if ((obj8(g, PLAYER_FRAME_FLAGS) & 0x80u) != 0u) {
        if ((obj8(g, PLAYER_SOLID_SIDES) & 4u) == 0u) {
            player_to_fall(g);
            player_step_anim(g);
            return;
        }
        player_to_stand(g);
    }
    player_step_anim(g);
}

ROUTINE(gravity_well_wait) {
    set_a8(g, ram8(g, WRAM_PLAYER_FLAGS));
    if ((ram8(g, WRAM_PLAYER_FLAGS) & 8u) == 0u) {
        add_obj8(g, PLAYER_STEP, -2);
        player_step_anim(g);
    }
}

ROUTINE(player_triad_thunder) {
    g->x = obj8(g, PLAYER_STEP);
    switch (obj8(g, PLAYER_STEP)) {
    case 0u: triad_thunder_begin(g); break;
    case 2u: triad_thunder_fall(g); break;
    case 4u: triad_thunder_punch(g); break;
    default: break;
    }
}

ROUTINE(triad_thunder_begin) {
    set_obj8(g, PLAYER_TERRAIN_OFF, 0u);
    if ((obj8(g, PLAYER_SOLID_SIDES) & 4u) != 0u) {
        set_obj8(g, PLAYER_STEP, 4u);
        set_action_sprites(g);
        set_a8(g, 0x22u);
        player_set_anim(g);
        triad_thunder_punch(g);
        return;
    }
    set_obj8(g, PLAYER_STEP, 2u);
    set_a8(g, 0x57u);
    player_set_anim(g);
    g->x = 0x00AEu;
    set_speed_from_table(g);
}

ROUTINE(triad_thunder_fall) {
    if (obj8(g, PLAYER_JUMP_FROM_AIR) != 0u) {
        player_to_fall(g);
        return;
    }
    if ((obj8(g, PLAYER_SOLID_SIDES) & 4u) == 0u) {
        if (((uint16_t)(0xFA80u - obj16(g, PLAYER_Y_SPEED)) & 0x8000u) == 0u) {
            set_obj16(g, PLAYER_Y_SPEED, 0xFA80u);
        }
        player_move_brake(g);
        return;
    }
    set_obj8(g, PLAYER_STEP, 4u);
    set_action_sprites(g);
    set_a8(g, 0x22u);
    player_set_anim(g);
    triad_thunder_punch(g);
}

ROUTINE(triad_thunder_punch) {
    if ((obj8(g, PLAYER_FRAME_FLAGS) & 0x80u) != 0u) {
        player_to_stand(g);
    }
    player_step_anim(g);
}
