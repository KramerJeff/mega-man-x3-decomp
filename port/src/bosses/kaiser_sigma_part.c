#include "helpers.h"

ROUTINE(update_kaiser_sigma_part) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: kaiser_sigma_part_start(g); break;
    case 2u: kaiser_sigma_part_run(g); break;
    case 4u: kaiser_sigma_part_remove(g); break;
    case 6u: kaiser_sigma_part_caught(g); break;
    case 8u: kaiser_sigma_part_resume(g); break;
    case 0x0Au: kaiser_sigma_part_stunned(g); break;
    default: break;
    }
}

ROUTINE(kaiser_sigma_part_caught) {
    uint8_t index = 0u;
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            index = (uint8_t)g->y;
            g->y = index;
            kaiser_sigma_part_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
    index = (uint8_t)g->y;
    g->y = index;
    kaiser_sigma_part_run(g);
}

ROUTINE(kaiser_sigma_part_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    kaiser_sigma_part_run(g);
}

ROUTINE(kaiser_sigma_part_stunned) {
    run_enemy_stun_undrawn(g);
    kaiser_sigma_part_run(g);
}

ROUTINE(kaiser_sigma_part_start) {
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: kaiser_sigma_part_start_right_arm(g); break;
    case 2u: kaiser_sigma_part_start_left_arm(g); break;
    case 4u: kaiser_sigma_part_start_body(g); break;
    default: break;
    }
}

ROUTINE(kaiser_sigma_part_start_right_arm) {
    set_obj8(g, OBJ_HITBOX, 0x39u);
    set_obj8(g, OBJ_HITBOX + 1u, 0xEAu);
    set_ram8(g, WRAM_KAISER_RIGHT_ARM_ANIM, 6u);
    set_obj8(g, 0x34u, 6u);
    set_obj8(g, OBJ_HEALTH, 0x7Fu);
    set_obj8(g, OBJ_WEAKNESS, 0x0Du);
    set_obj8(g, OBJ_DAMAGE, 8u);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_STATE, 2u);
    start_anim(g, obj8(g, 0x34u));
}

ROUTINE(kaiser_sigma_part_start_left_arm) {
    set_obj8(g, OBJ_HITBOX, 0x3Du);
    set_obj8(g, OBJ_HITBOX + 1u, 0xEAu);
    set_ram8(g, WRAM_KAISER_LEFT_ARM_ANIM, 9u);
    set_obj8(g, 0x34u, 9u);
    set_obj8(g, OBJ_HEALTH, 0x7Fu);
    set_obj8(g, OBJ_WEAKNESS, 0x0Du);
    set_obj8(g, OBJ_DAMAGE, 8u);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_STATE, 2u);
    start_anim(g, obj8(g, 0x34u));
}

ROUTINE(kaiser_sigma_part_start_body) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)KAISER_SIGMA_PART_START_BODY_DATA);
    set_ram8(g, WRAM_KAISER_BODY_ANIM, 0u);
    set_obj8(g, 0x34u, 0u);
    set_obj8(g, OBJ_HEALTH, 0x7Fu);
    set_obj8(g, OBJ_WEAKNESS, 0x0Du);
    set_obj8(g, OBJ_DAMAGE, 8u);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_STATE, 2u);
    g->a = (high_byte((uint16_t)KAISER_SIGMA_PART_START_BODY_DATA) << 8) | obj8(g, 0x34u);
    set_anim(g);
}

ROUTINE(kaiser_sigma_part_run) {
    kaiser_sigma_part_follow(g);
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: kaiser_sigma_part_right_arm(g); break;
    case 2u: kaiser_sigma_part_left_arm(g); break;
    case 4u: kaiser_sigma_part_body(g); break;
    default: break;
    }
    take_shot_hits(g);
    hurt_player_on_touch(g);
    step_anim(g);
}

ROUTINE(kaiser_sigma_part_right_arm) {
    if (ram8(g, WRAM_KAISER_RIGHT_ARM_ANIM) == obj8(g, 0x34u)) {
        set_ram8(g, WRAM_KAISER_RIGHT_ARM_ANIM_FLAGS, obj8(g, OBJ_FRAME_FLAGS));
        return;
    }
    set_obj8(g, 0x34u, ram8(g, WRAM_KAISER_RIGHT_ARM_ANIM));
    start_anim(g, obj8(g, 0x34u));
}

ROUTINE(kaiser_sigma_part_left_arm) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xEFu);
    if (ram8(g, WRAM_KAISER_LEFT_ARM_ANIM) == obj8(g, 0x34u)) {
        set_ram8(g, WRAM_KAISER_LEFT_ARM_ANIM_FLAGS, obj8(g, OBJ_FRAME_FLAGS));
        return;
    }
    set_obj8(g, 0x34u, ram8(g, WRAM_KAISER_LEFT_ARM_ANIM));
    start_anim(g, obj8(g, 0x34u));
}

ROUTINE(kaiser_sigma_part_body) {
    if (ram8(g, WRAM_KAISER_BODY_ANIM) == obj8(g, 0x34u)) {
        set_ram8(g, WRAM_KAISER_BODY_ANIM_FLAGS, obj8(g, OBJ_FRAME_FLAGS));
        return;
    }
    set_obj8(g, 0x34u, ram8(g, WRAM_KAISER_BODY_ANIM));
    uint8_t index = 0u;
    if (obj8(g, 0x34u) != 2u && obj8(g, 0x34u) != 3u && obj8(g, 0x34u) != 4u) {
        index = 0u;
    } else {
        index = 2u;
    }
    set_obj8(g, OBJ_HITBOX, rom8(g, KAISER_SIGMA_PART_BODY_DATA + index));
    set_obj8(g, OBJ_HITBOX + 1u, rom8(g, KAISER_SIGMA_PART_START_RIGHT_ARM_DATA - 3u + index));
    start_anim(g, obj8(g, 0x34u));
}

ROUTINE(kaiser_sigma_part_follow) {
    uint16_t y = 0u;
    uint16_t second = g->y;
    set_obj16(g, OBJ_X, near16(g, obj16(g, 0x3Eu) + OBJ_X));
    y = near16(g, obj16(g, 0x3Eu) + OBJ_Y);
    set_obj16(g, OBJ_Y, y);
    if (near8(g, obj16(g, 0x3Eu) + OBJ_STATE) == 4u) {
        set_obj8(g, OBJ_STATE, near8(g, obj16(g, 0x3Eu) + OBJ_STATE));
    }
    set_obj8(g, OBJ_ATTR, 0x39u);
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if ((near8(g, obj16(g, 0x3Eu) + 0x36u) & 1u) != 0u) {
        value = high_byte(y);
        value_2 = near8(g, obj16(g, 0x3Eu) + 0x36u);
    } else {
        draw_on_screen(g);
        value = high_byte(g->a);
        value_2 = (uint8_t)g->a;
    }
    g->a = (value << 8) | value_2;
    g->y = (uint8_t)second;
}

ROUTINE(kaiser_sigma_part_remove) {
    if (near8(g, obj16(g, 0x3Eu) + 0x34u) == 0u) {
        draw_on_screen(g);
        return;
    }
    if ((near8(g, obj16(g, 0x3Eu) + 0x34u) & 0x80u) == 0u) {
        return;
    }
    remove_object(g);
}
