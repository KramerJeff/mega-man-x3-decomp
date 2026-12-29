#include "helpers.h"

static void (*const UPDATE_EFFECTS_HANDLERS[])(Game *) = {
    effect_type_00_nothing,
    run_blady_dust,
    run_explosion,
    run_parallax_split,
    run_cargo_flyer_part,
    run_helit_propeller,
    run_doppler_effect,
    run_gravity_well_debris,
    run_falling_part,
    run_hit_spark,
    run_ready_text,
    run_player_state_flash,
    run_water_splash,
    run_catfish_lightning,
    run_death_orb,
    run_shot_side_orb,
    run_particle,
    run_ride_choice_icon,
    run_opening_clouds,
    run_opening_ship_part,
    run_blinking_debris,
    run_shaking_chunk,
    run_static_part,
    run_bubble,
    run_wading_ripple,
    run_dr_cain_briefing,
    run_godkarmachine_jet,
    run_buffalo_effect,
    run_buffalo_effect,
    run_hornet_wings,
    run_detachable_part,
    run_launched_ring,
    run_tossed_debris,
    run_drifting_puff,
    run_goliath_overlay,
    run_black_hole,
    run_hamma_hamma_chain_link,
    run_stage_select_marker,
    run_mosquitus_rotor,
    run_caterkiller_part,
    run_rex_part,
    run_rex_part,
    run_message_window,
    run_debris,
    run_ride_armour_effect,
    run_swivel_gun_part,
    run_weaving_spark,
    run_acid_splash,
    run_sigma_stage_trigger,
    run_rising_puff,
    run_spiral_shot_orb,
    run_palette_zone,
    run_big_shot_trail,
    run_drill_arm_segment,
    run_shot_debris,
    run_shot_debris,
    run_kaiser_sigma_mouth,
    run_capsule_spark,
    run_beaten_teleporter_blocks,
    run_beaten_teleporter_blocks,
    run_beaten_teleporter_blocks,
    run_beaten_teleporter_blocks,
    run_beaten_teleporter_blocks,
    run_beaten_teleporter_blocks,
    run_beaten_teleporter_blocks,
    effect_type_41_nothing,
    effect_type_41_nothing,
    effect_type_41_nothing,
    effect_type_41_nothing,
    effect_type_41_nothing,
};

static void (*const UPDATE_SPECIAL_OBJECTS_HANDLERS[])(Game *) = {
    run_armour_overlay,
};

static void (*const UPDATE_SMALL_OBJECTS_HANDLERS[])(Game *) = {
    run_camera_zone,
    run_side_window,
    run_wall_opener,
    run_snow,
    run_action_line,
    run_drifting_sky,
    run_layer_3_parallax,
    run_water_box,
    run_water_box,
    run_cave_shade,
    small_object_type_0a_nothing,
    run_checkpoint_line,
    run_breakable_wall_set,
    run_alarm_light,
    run_water_current,
    run_maoh_backdrop,
    run_maoh_backdrop,
    run_graphics_line,
    run_graphics_line,
    run_stage_end_line,
    run_section_line,
    run_section_line,
    run_section_line_2,
    run_section_line_3,
    run_section_line_4,
    run_section_line_5,
    run_section_line_6,
    run_map_part_writer,
    run_section_line_7,
    run_section_line_8,
    run_drifting_clouds,
    run_back_layer_offset,
    run_lava_escape,
    run_rival_gate,
    small_object_type_22_nothing,
};

static void (*const RUN_SHOT_TYPE_HANDLERS[])(Game *) = {
    run_small_shot,
    run_charged_shot,
    run_sabre_slash,
    run_big_charged_shot,
    run_sabre_wave,
    run_sabre_wave_2,
    run_dash_shot,
    run_acid_burst,
    run_parasitic_bomb,
    run_triad_thunder,
    run_spinning_blade,
    run_ray_splasher,
    run_gravity_well,
    run_frost_shield,
    run_tornado_fang,
    run_ground_thunder,
    run_charged_acid_burst,
    run_charged_parasitic_bomb,
    run_charged_triad_thunder,
    run_charged_spinning_blade,
    run_charged_ray_splasher,
    run_charged_gravity_well,
    run_charged_frost_shield,
    run_charged_tornado_fang,
    run_acid_drop,
    run_ride_armour_punch_hit,
    run_ride_armour_punch_hit_2,
    run_triad_bolt,
    run_splash_ray,
    run_spiral_shot,
    run_latched_bomb,
    run_cross_shot,
    run_cross_shot,
    run_charged_frost_shield,
    run_drill_arm,
    run_hawk_missile,
    run_frog_torpedo,
    shot_type_25_nothing,
};

static void (*const RUN_SHOT_EFFECT_TYPE_HANDLERS[])(Game *) = {
    run_giga_crush_particle,
    run_charge_glow,
    run_parasitic_bomb_marker,
    run_parasitic_bomb_marker,
    run_body_armour_field,
    run_player_aura,
    run_player_aura,
    run_player_aura,
    run_particle_2,
    run_particle_2,
    run_particle_2,
};

static void (*const RUN_ENEMY_SHOT_TYPE_HANDLERS[])(Game *) = {
    run_snow_rider_shot,
    run_snow_rider_shot,
    run_notor_banger_ball,
    run_spycopter_ring,
    run_spycopter_jet,
    run_caterkiller_spike,
    run_wall_cancer_ball,
    run_drill_waying_shot,
    run_helit_missile,
    run_crablaster_shot,
    run_meta_capsule_shot,
    run_head_gunner_shot,
    run_cargo_flyer_cargo,
    run_wild_tank_mine,
    run_victoroid_shot,
    run_tombort_shot,
    run_collapsing_floor_piece,
    run_worm_seeker_claw,
    run_walk_blaster_shot,
    run_de_voux_shell,
    run_drimole_part,
    run_hamma_hamma_ball,
    run_powered_lift_debris,
    run_hanging_rock_falling,
    run_ganseki_carrier_shot,
    run_teleporter_platform,
    run_volt_kurageil_shot,
    run_press_disposer_shot,
    run_mac_shot,
    run_godkarmachine_shot,
    run_doppler_shot,
    run_byte_shot,
    run_buffalo_ice_shot,
    run_hornet_shot,
    run_beetle_shot,
    run_seahorse_acid,
    run_crawfish_shot,
    run_tiger_shot,
    run_rhino_drill,
    run_catfish_shot,
    run_mosquitus_shot,
    run_rex_shot,
    run_bit_shot,
    run_vile_shot,
    run_sigma_shot,
    run_kaiser_sigma_beam,
    run_goliath_shot,
    run_hell_crusher_drill,
    run_hotareeca_shot,
    enemy_shot_type_31_nothing,
    enemy_shot_type_31_nothing,
};

static void (*const RUN_ENEMY_TYPE_HANDLERS[])(Game *) = {
    enemy_type_00_nothing,
    run_hold_player_while_loading,
    run_animated_tiles,
    run_blady,
    run_stage_clear,
    run_carry_arm,
    run_spycopter,
    run_title_three,
    run_notor_banger,
    run_escanail,
    run_cargo_flyer,
    run_caterkiller,
    run_drill_waying,
    run_helit,
    run_wall_cancer,
    run_cargo_ambush,
    run_weapon_get_picture,
    run_crablaster,
    run_breakable_wall,
    run_breakable_wall_2,
    run_passing_carrier,
    run_unused_hornet,
    run_meta_capsule,
    run_opening_ship,
    run_head_gunner,
    run_carry_arm_2,
    run_breakable_wall_3,
    run_spiked_ball,
    run_mine_tortoise,
    run_wild_tank,
    run_victoroid,
    run_tombort,
    run_falling_ceiling,
    run_electric_barrier,
    run_atareeter,
    run_snow_rider,
    run_updraft_fan,
    run_collapsing_floor,
    run_lift_platform,
    run_worm_seeker,
    run_walk_blaster,
    run_de_voux,
    run_vault_door,
    run_drimole,
    run_genjibo,
    run_hamma_hamma,
    run_rising_fire,
    run_ride_armour_pad,
    run_hell_crusher,
    run_powered_lift,
    run_pole_spark,
    run_rolling_boulder,
    run_hanging_rock,
    run_ganseki_carrier,
    run_lowering_ceiling,
    run_gravity_well_lift,
    run_sliding_wall_block,
    run_falling_bridge,
    run_ride_armour_breakable_floor,
    run_factory_entrance_cover,
    run_quake_wall,
    run_swivel_gun,
    run_spiked_ceiling,
    run_molten_pour,
    run_escape_countdown,
    run_sliding_block_reset,
    run_hotareeca,
    run_godkarmachine_part,
    run_kaiser_sigma_part,
    run_rival_fusion,
    run_bit,
    run_byte,
    run_doppler,
    run_vile_ride_armour,
    run_volt_kurageil,
    run_box_stack,
    run_holding_pod,
    run_light_capsule,
    run_armour_piece,
    run_shurikein,
    run_maoh,
    run_rex,
    run_blizzard_buffalo,
    run_blast_hornet,
    run_crush_crawfish,
    run_tunnel_rhino,
    run_neon_tiger,
    run_toxic_seahorse,
    run_volt_catfish,
    run_gravity_beetle,
    run_press_disposer,
    run_mosquitus,
    run_light_hologram,
    run_godkarmachine,
    run_sigma,
    run_kaiser_sigma,
    run_sigma_virus_chase,
    run_vile,
    run_mac,
    run_goliath,
    run_sigma_virus_end,
    run_item_capsule,
    run_particle_3,
    run_press_disposer_chain_link,
    run_press_disposer_spitter_segment,
    run_boss_intro_piece,
    enemy_type_6a_nothing,
    run_fade_last_scene_text,
    enemy_type_6c_nothing,
    enemy_type_6c_nothing,
};

static void (*const UPDATE_VEHICLE_HANDLERS[])(Game *) = {
    vehicle_type_00,
    vehicle_type_01,
};

static void (*const RUN_ITEM_TYPE_HANDLERS[])(Game *) = {
    item_type_00_nothing,
    run_weapon_energy_item,
    run_health_item,
    run_extra_life_item,
    run_extra_life_item,
    run_sub_tank_item,
    run_floor_hatch,
    run_door,
    run_opening_door_pair,
    run_sweeping_searchlight,
    run_zero_call_line,
    run_heart_tank_item,
    run_boss_teleporter,
    run_boss_teleporter,
    run_stepped_door,
    run_stepped_door,
    run_door_2,
    run_door_2,
    run_doppler_scene,
    run_captive_x,
    run_captive_x,
    run_captive_x,
    run_captive_x,
    run_ride_armour_item,
    run_stage_teleporter,
    run_stage_teleporter,
    run_stage_teleporter,
};

#define LAST_POSITION 0x22u
#define VEHICLE_PAGE 0x0CC8u
#define RUNS_WHEN_FROZEN 0x80u
#define VEHICLE_HIDDEN 0x04u

#define COUNT(table) (sizeof(table) / sizeof((table)[0]))

typedef void (*Handler)(Game *);

typedef struct {
    uint16_t first;
    uint16_t end;
    uint16_t size;
} List;

static const List SPECIAL_OBJECTS = {0x0AE8u, 0x0B48u, 0x20u};
static const List SHOT_EFFECTS = {0x0B48u, 0x0CC8u, 0x20u};
static const List SHOTS = {0x10D8u, 0x1318u, 0x40u};
static const List ENEMY_SHOTS = {0x1318u, 0x1518u, 0x40u};
static const List ENEMIES = {0x0D18u, 0x10D8u, 0x40u};
static const List ITEMS = {0x1518u, 0x1818u, 0x30u};
static const List EFFECTS = {0x1818u, 0x1D18u, 0x20u};
static const List SMALL_OBJECTS = {0x1D18u, 0x1E18u, 0x10u};

static void dispatch(Game *g, const Handler *table, size_t count) {
    uint8_t index = (uint8_t)(obj8(g, OBJ_TYPE) * 2u);
    g->c = (obj8(g, OBJ_TYPE) & 0x80u) != 0u;
    g->x = index;
    set_a8(g, index);
    if (index / 2u < count) {
        table[index / 2u](g);
    }
}

#define DISPATCH(g, table) dispatch(g, table, COUNT(table))

static void wake(Game *g) {
    set_obj8(g, OBJ_VISIBLE, obj8(g, OBJ_VISIBLE) & (uint8_t)~RUNS_WHEN_FROZEN);
}

static bool next_slot(Game *g, List list) {
    g->a = (uint16_t)(g->dp + list.size);
    if (g->a < list.end) {
        g->dp = g->a;
        return true;
    }
    return false;
}

static void begin(Game *g, List list) {
    g->dp = list.first;
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(run_item_type) {
    wake(g);
    DISPATCH(g, RUN_ITEM_TYPE_HANDLERS);
}

ROUTINE(run_shot_type) {
    wake(g);
    DISPATCH(g, RUN_SHOT_TYPE_HANDLERS);
}

ROUTINE(run_shot_effect_type) {
    wake(g);
    DISPATCH(g, RUN_SHOT_EFFECT_TYPE_HANDLERS);
}

ROUTINE(run_enemy_shot_type) {
    wake(g);
    DISPATCH(g, RUN_ENEMY_SHOT_TYPE_HANDLERS);
}

ROUTINE(run_enemy_type) {
    wake(g);
    DISPATCH(g, RUN_ENEMY_TYPE_HANDLERS);
}

static void keep_position(Game *g) {
    set_obj16(g, LAST_POSITION, obj16(g, OBJ_X));
    set_obj16(g, LAST_POSITION + 2u, obj16(g, OBJ_Y));
}

ROUTINE(run_item) {
    keep_position(g);
    run_item_type(g);
}

ROUTINE(run_shot) {
    keep_position(g);
    run_shot_type(g);
}

ROUTINE(run_enemy_shot) {
    keep_position(g);
    run_enemy_shot_type(g);
}

ROUTINE(run_enemy) {
    keep_position(g);
    run_enemy_type(g);
}

static void walk_freezable(Game *g, List list, uint32_t freeze, bool frozen, Handler run, Handler run_type, Handler draw) {
    begin(g, list);
    do {
        uint8_t active = obj8(g, OBJ_ACTIVE);
        set_a8(g, active);
        if (active != 0u) {
            if (!frozen) {
                run(g);
            } else if (active & 0x80u) {
                run_type(g);
            } else if (obj8(g, OBJ_VISIBLE) & 0x80u) {
                draw(g);
            }
        }
        frozen = ram8(g, freeze) != 0u;
        set_a8(g, ram8(g, freeze));
    } while (next_slot(g, list));
}

ROUTINE(update_items) {
    walk_freezable(g, ITEMS, WRAM_FREEZE_ITEMS, false, run_item, run_item_type, draw_near_screen);
}

ROUTINE(draw_frozen_items) {
    walk_freezable(g, ITEMS, WRAM_FREEZE_ITEMS, true, run_item, run_item_type, draw_near_screen);
}

ROUTINE(update_shots) {
    walk_freezable(g, SHOTS, WRAM_FREEZE_SHOTS, false, run_shot, run_shot_type, draw_on_screen);
}

ROUTINE(draw_frozen_shots) {
    walk_freezable(g, SHOTS, WRAM_FREEZE_SHOTS, true, run_shot, run_shot_type, draw_on_screen);
}

ROUTINE(update_enemy_shots) {
    walk_freezable(g, ENEMY_SHOTS, WRAM_FREEZE_ENEMY_SHOTS, false, run_enemy_shot, run_enemy_shot_type, draw_on_screen);
}

ROUTINE(draw_frozen_enemy_shots) {
    walk_freezable(g, ENEMY_SHOTS, WRAM_FREEZE_ENEMY_SHOTS, true, run_enemy_shot, run_enemy_shot_type, draw_on_screen);
}

ROUTINE(update_enemies) {
    walk_freezable(g, ENEMIES, WRAM_FREEZE_ENEMIES, false, run_enemy, run_enemy_type, draw_near_screen);
}

ROUTINE(draw_frozen_enemies) {
    walk_freezable(g, ENEMIES, WRAM_FREEZE_ENEMIES, true, run_enemy, run_enemy_type, draw_near_screen);
}

ROUTINE(update_enemies_long) {
    uint16_t page = g->dp;
    update_enemies(g);
    g->dp = page;
}

ROUTINE(update_special_objects) {
    begin(g, SPECIAL_OBJECTS);
    do {
        set_a8(g, obj8(g, OBJ_ACTIVE));
        if (obj8(g, OBJ_ACTIVE) != 0u) {
            DISPATCH(g, UPDATE_SPECIAL_OBJECTS_HANDLERS);
        }
    } while (next_slot(g, SPECIAL_OBJECTS));
}

ROUTINE(update_effects) {
    begin(g, EFFECTS);
    do {
        set_a8(g, obj8(g, OBJ_ACTIVE));
        if (obj8(g, OBJ_ACTIVE) != 0u) {
            wake(g);
            DISPATCH(g, UPDATE_EFFECTS_HANDLERS);
        }
    } while (next_slot(g, EFFECTS));
}

ROUTINE(draw_frozen_effects) {
    begin(g, EFFECTS);
    do {
        uint8_t active = obj8(g, OBJ_ACTIVE);
        set_a8(g, active);
        if (active & 0x80u) {
            wake(g);
            DISPATCH(g, UPDATE_EFFECTS_HANDLERS);
        } else if (active != 0u && (obj8(g, OBJ_VISIBLE) & 0x80u)) {
            draw_on_screen(g);
        }
    } while (next_slot(g, EFFECTS));
}

ROUTINE(update_small_objects) {
    begin(g, SMALL_OBJECTS);
    do {
        set_a8(g, obj8(g, OBJ_ACTIVE));
        if (obj8(g, OBJ_ACTIVE) != 0u) {
            DISPATCH(g, UPDATE_SMALL_OBJECTS_HANDLERS);
        }
    } while (next_slot(g, SMALL_OBJECTS));
}

ROUTINE(draw_frozen_small_objects) {
    begin(g, SMALL_OBJECTS);
    do {
        set_a8(g, obj8(g, OBJ_ACTIVE));
        if (obj8(g, OBJ_ACTIVE) & 0x80u) {
            DISPATCH(g, UPDATE_SMALL_OBJECTS_HANDLERS);
        }
    } while (next_slot(g, SMALL_OBJECTS));
}

ROUTINE(update_shot_effects) {
    begin(g, SHOT_EFFECTS);
    do {
        set_a8(g, obj8(g, OBJ_ACTIVE));
        if (obj8(g, OBJ_ACTIVE) != 0u) {
            run_shot_effect_type(g);
        }
    } while (next_slot(g, SHOT_EFFECTS));
}

ROUTINE(draw_frozen_shot_effects) {
    begin(g, SHOT_EFFECTS);
    do {
        uint8_t active = obj8(g, OBJ_ACTIVE);
        set_a8(g, active);
        if (active & 0x80u) {
            run_shot_effect_type(g);
        } else if (active != 0u && (obj8(g, OBJ_VISIBLE) & 0x80u)) {
            draw_on_screen(g);
        }
    } while (next_slot(g, SHOT_EFFECTS));
}

static bool enter_vehicle(Game *g) {
    set_a8(g, ram8(g, WRAM_VEHICLE_ACTIVE));
    if (ram8(g, WRAM_VEHICLE_ACTIVE) == 0u) {
        return false;
    }
    g->dp = VEHICLE_PAGE;
    return true;
}

static void run_vehicle(Game *g) {
    DISPATCH(g, UPDATE_VEHICLE_HANDLERS);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(update_vehicle) {
    if (enter_vehicle(g)) {
        run_vehicle(g);
    }
}

ROUTINE(draw_frozen_vehicle) {
    if (!enter_vehicle(g)) {
        return;
    }
    if (obj8(g, OBJ_ACTIVE) & RUNS_WHEN_FROZEN) {
        run_vehicle(g);
    } else if ((ram8(g, WRAM_RIDE_ARMOUR_FLAGS) & VEHICLE_HIDDEN) == 0u) {
        draw_on_screen(g);
    }
}

ROUTINE(vehicle_type_00) {
    update_ride_armour(g);
}

ROUTINE(vehicle_type_01) {
    update_zero_scene(g);
}

ROUTINE(move_back_layer_with_object) {
    uint16_t object = ram16(g, WRAM_BACK_LAYER_OBJECT);
    if (object != 0u) {
        set_ram16(g, WRAM_BACK_LAYER_X, (uint16_t)(ram16(g, (uint16_t)(object + 0x12u)) + ram16(g, WRAM_CAMERA_X) - ram16(g, (uint16_t)(object + OBJ_X))));
        g->a = (uint16_t)(ram16(g, (uint16_t)(object + 0x14u)) + ram16(g, WRAM_CAMERA_Y) - ram16(g, (uint16_t)(object + OBJ_Y)));
        set_ram16(g, WRAM_BACK_LAYER_Y, g->a);
        set_ram16(g, WRAM_BACK_LAYER_OBJECT, 0u);
    }
    g->x = object & 0xFFu;
    g->y &= 0xFFu;
}

static bool frozen(Game *g, uint32_t freeze) {
    g->x = ram8(g, freeze);
    return g->x != 0u;
}

static void shots_and_effects(Game *g) {
    if (frozen(g, WRAM_FREEZE_SHOTS)) {
        draw_frozen_shots(g);
    } else {
        update_shots(g);
    }
    if (frozen(g, WRAM_FREEZE_SHOTS)) {
        draw_frozen_shot_effects(g);
    } else {
        update_shot_effects(g);
    }
}

static void run_frame(Game *g) {
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    if (!frozen(g, WRAM_FREEZE_CAMERA)) {
        set_ram16(g, WRAM_PLAYER_LAST_X, ram16(g, WRAM_PLAYER_X));
        set_ram16(g, WRAM_PLAYER_LAST_Y, ram16(g, WRAM_PLAYER_Y));
    }
    add_ram8(g, WRAM_FRAME_COUNTER, 1);
    set_ram8(g, WRAM_SHOT_FIRED, 0u);
    if (frozen(g, WRAM_FREEZE_ENEMIES)) {
        draw_frozen_vehicle(g);
    } else {
        update_vehicle(g);
    }
    set_ram8(g, 0x0CF4u, 0u);
    if (!frozen(g, WRAM_FREEZE_PLAYER)) {
        update_player(g);
    }
    set_ram8(g, WRAM_PLAYER_CONTACT, 0u);
    bool after = ram8(g, WRAM_SHOTS_AFTER_ENEMIES) != 0u;
    if (!after) {
        shots_and_effects(g);
    }
    if (frozen(g, WRAM_FREEZE_ENEMY_SHOTS)) {
        draw_frozen_enemy_shots(g);
    } else {
        update_enemy_shots(g);
    }
    if (frozen(g, WRAM_FREEZE_ITEMS)) {
        draw_frozen_items(g);
    } else {
        update_items(g);
    }
    if (frozen(g, WRAM_FREEZE_ENEMIES)) {
        draw_frozen_enemies(g);
    } else {
        update_enemies(g);
    }
    if (ram8(g, WRAM_SHOTS_AFTER_ENEMIES) != 0u) {
        shots_and_effects(g);
    }
    set_a8(g, 0x80u);
    set_ram8(g, WRAM_PLAYER_COLLISION_PASS, 0x80u);
    if (!frozen(g, WRAM_FREEZE_CAMERA)) {
        player_collide(g);
    }
    set_ram8(g, WRAM_PLAYER_COLLISION_PASS, 0u);
    if (!frozen(g, WRAM_FREEZE_CAMERA)) {
        update_camera(g);
        move_back_layer_with_object(g);
        update_back_layer(g);
    }
    if (frozen(g, WRAM_FREEZE_EFFECTS)) {
        draw_frozen_effects(g);
    } else {
        update_effects(g);
    }
    if (frozen(g, WRAM_FREEZE_SMALL_OBJECTS)) {
        draw_frozen_small_objects(g);
    } else {
        update_small_objects(g);
    }
    update_special_objects(g);
    set_ram8(g, 0x1F5Fu, ram8(g, 0x1F5Fu) & (uint8_t)~0x40u);
}

ROUTINE(update_objects) {
    uint16_t page = g->dp;
    bool carry = g->c;
    bool zero = g->z;
    bool negative = g->n;
    bool overflow = g->v;
    run_frame(g);
    g->dp = page;
    g->c = carry;
    g->z = zero;
    g->n = negative;
    g->v = overflow;
}

ROUTINE(update_objects_long) {
    update_objects(g);
}

ROUTINE(draw_all_sprites_far) {
    draw_sprites(g);
}

ROUTINE(draw_all_sprites) {
    draw_sprites(g);
}
