#include "helpers.h"

ROUTINE(update_captive_x) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: captive_x_start(g); break;
    case 2u: captive_x_run(g); break;
    case 4u: captive_x_remove(g); break;
    default: break;
    }
}

ROUTINE(captive_x_start) {
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x80u);
    set_a8(g, 0x4Cu);
    init_object_as(g);
    set_obj16(g, OBJ_X, 0x1880u);
    set_obj16(g, OBJ_Y, 0x0230u);
    g->a = 0x0200u;
    set_anim(g);
    draw_on_screen(g);
}

ROUTINE(captive_x_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: captive_x_wait_for_zero(g); break;
    case 2u: captive_x_make_x_actor(g); break;
    case 4u: captive_x_wait_door(g); break;
    case 6u: captive_x_wait_load(g); break;
    case 8u: captive_x_load_sprites(g); break;
    case 0x0Au: captive_x_wait_sprites(g); break;
    case 0x0Cu: captive_x_spawn_captors(g); break;
    case 0x0Eu: captive_x_wait_rescue(g); break;
    case 0x10u: captive_x_finish(g); break;
    default: break;
    }
}

ROUTINE(captive_x_wait_for_zero) {
    if ((int16_t)(ram16(g, WRAM_PLAYER_X) - 0x17DEu) >= 0 && (int16_t)(ram16(g, WRAM_PLAYER_Y) - 0x02C0u) < 0 && ram8(g, WRAM_FREEZE_ITEMS) != 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
    }
    captive_x_set_look(g);
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(captive_x_make_x_actor) {
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    set_ram8(g, WRAM_RIDE_ARMOUR_FLAGS + 6u, ram8(g, WRAM_PLAYER_ATTR) & 0x31u);
    add_ram8(g, WRAM_VEHICLE_ACTIVE, -1);
    set_ram8(g, WRAM_VEHICLE_STATE, 4u);
    set_ram8(g, WRAM_VEHICLE_SUB_STATE, 0u);
    set_ram8(g, WRAM_VEHICLE_STEP, 0u);
    set_ram16(g, WRAM_VEHICLE_X, obj16(g, OBJ_X));
    set_ram16(g, WRAM_VEHICLE_Y, obj16(g, OBJ_Y) + 0x0020u);
    uint8_t value_2 = obj8(g, OBJ_ATTR) & 0x0Eu;
    set_ram16(g, WRAM_RIDE_ARMOUR_FLAGS + 6u, ram16(g, WRAM_RIDE_ARMOUR_FLAGS + 6u) | (value_2 + 2u));
    uint16_t value = value_2 << 3;
    g->x = value;
    g->y = 0x0100u;
    load_palette_set_at(g);
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(captive_x_wait_door) {
    if (ram8(g, WRAM_FREEZE_ITEMS) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) | 1u);
        player_hold_for_scene(g);
    }
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(captive_x_wait_load) {
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) != 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
    }
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(captive_x_load_sprites) {
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, OBJ_DAMAGE, ram8(g, WRAM_SECTION_DATA));
        set_ram8(g, WRAM_SECTION_DATA, 0x0Du);
        start_load_section_sprites_long(g);
    }
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(captive_x_wait_sprites) {
    if (ram8(g, WRAM_GAME_SUB_STEP + 6u) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, OBJ_TERRAIN_TOUCH, 0x3Cu);
    }
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(captive_x_spawn_captors) {
    add_obj8(g, OBJ_TERRAIN_TOUCH, -1);
    if (obj8(g, OBJ_TERRAIN_TOUCH) != 0u) {
        step_anim(g);
        draw_on_screen(g);
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    captive_x_spawn_mac(g);
    captive_x_spawn_holder(g);
}

ROUTINE(captive_x_wait_rescue) {
    if (near8(g, obj16(g, OBJ_PROBE_X)) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_ram8(g, WRAM_VEHICLE_SUB_STATE, 1);
        add_ram8(g, WRAM_VEHICLE_SUB_STATE, 1);
        add_ram8(g, WRAM_WEAPON_SWITCH_OFF, 1);
        add_ram8(g, WRAM_PAUSE_OFF, 1);
    }
}

ROUTINE(captive_x_finish) {
    if (ram8(g, WRAM_VEHICLE_ACTIVE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_ram8(g, WRAM_SECTION_DATA, obj8(g, OBJ_DAMAGE));
        start_load_section_sprites_long(g);
        add_ram8(g, WRAM_WEAPON_SWITCH_OFF, -1);
        add_ram8(g, WRAM_PAUSE_OFF, -1);
        player_end_scene(g);
        set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) & 0xFEu);
    }
}

ROUTINE(captive_x_set_look) {
    set_ram16(g, 0u, 0x004Bu);
    set_ram16(g, 0u, ram16(g, 0u) + 0x012Cu);
    g->x = ram16(g, 0u);
    load_object_stats(g);
}

ROUTINE(captive_x_spawn_mac) {
    uint16_t second = g->y;
    find_enemy_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x62u);
        set_near8(g, g->x + OBJ_PARAM, 1u);
        set_near16(g, g->x + OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x00B0u);
        set_near16(g, g->x + OBJ_Y, ram16(g, WRAM_CAMERA_Y) + 0x0050u);
        set_obj16(g, OBJ_HEALTH, g->x);
    }
    g->y = (uint8_t)second;
}

ROUTINE(captive_x_spawn_holder) {
    uint16_t second = g->y;
    find_enemy_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x4Cu);
        set_near8(g, g->x + OBJ_PARAM, 1u);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        set_near16(g, g->x + OBJ_SPAWN_FLAG, obj16(g, OBJ_HEALTH));
        set_obj16(g, OBJ_PROBE_X, g->x);
    }
    g->y = (uint8_t)second;
}

ROUTINE(captive_x_remove) {
    remove_object(g);
}
