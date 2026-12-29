#include "player/common.h"

ROUTINE(update_hyper_charge) {
    if ((ram8(g, WRAM_HYPER_ENERGY + 1u) & 0x3Fu) == 0u) {
        set_obj8(g, PLAYER_HYPER_STEP, 0u);
    }
    switch (obj8(g, PLAYER_HYPER_STEP)) {
    case 0u: hyper_charge_start(g); break;
    case 2u: hyper_charge_fire(g); break;
    case 4u: hyper_charge_wait_for_shots(g); break;
    case 6u: hyper_charge_restore(g); break;
    default: break;
    }
}

ROUTINE(hyper_charge_start) {
    if (obj8(g, PLAYER_SUB_STATE) != 0x2Cu && obj8(g, PLAYER_WEAPON) == 0x12u) {
        if ((ram8(g, WRAM_HYPER_ENERGY + 1u) & 0x7Fu) == 0x5Cu) {
            set_obj8(g, PLAYER_HYPER_STEP, 2u);
            set_obj8(g, PLAYER_SHOT_CONTROL, obj8(g, PLAYER_SHOT_CONTROL) | 2u);
            uint8_t shot_control = obj8(g, PLAYER_SHOT_CONTROL);
            set_obj8(g, PLAYER_SHOT_CONTROL, shot_control | 4u);
            if ((shot_control & 4u) == 0u) {
                spawn_hyper_charge_aura(g);
            }
            set_obj8(g, PLAYER_SHOT_CONTROL, obj8(g, PLAYER_SHOT_CONTROL) | 0x80u);
            set_obj8(g, PLAYER_CHARGE_TIME, 0u);
            set_obj8(g, PLAYER_CHARGE_FLASH_LEVEL, 4u);
            set_obj8(g, PLAYER_CHARGE_FLASH_TIMER, 4u);
            uint8_t value = 0u;
            if ((ram8(g, WRAM_PROGRESS_FLAGS) & 0x80u) == 0u) {
                value = 4u;
            } else {
                value = 8u;
            }
            set_obj8(g, PLAYER_CHARGE_FLASH_STEP, value);
            play_sound_centred(g, 2u);
        } else {
            set_obj8(g, PLAYER_SHOT_CONTROL, obj8(g, PLAYER_SHOT_CONTROL) | 0x20u);
            set_obj8(g, PLAYER_SHOT_CONTROL, obj8(g, PLAYER_SHOT_CONTROL) & 0x7Fu);
            uint8_t shot_control_2 = obj8(g, PLAYER_SHOT_CONTROL);
            set_obj8(g, PLAYER_SHOT_CONTROL, shot_control_2 & 0xFBu);
            if ((shot_control_2 & 4u) != 0u) {
                set_obj8(g, PLAYER_FIRST_SHOT_READY, 0u);
                set_obj8(g, PLAYER_SECOND_SHOT_READY, 0u);
                set_obj8(g, PLAYER_SABRE_READY, 0u);
                set_obj8(g, PLAYER_CHARGE_FLASH_LEVEL, 0u);
                set_obj8(g, PLAYER_CHARGE_FLASH_TIMER, 0u);
                set_obj8(g, PLAYER_CHARGE_FLASH_STEP, 0u);
                load_weapon_palette(g);
            }
        }
    }
}

ROUTINE(hyper_charge_fire) {
    if (obj8(g, PLAYER_SCENE_HOLD) == 0u && (obj8(g, PLAYER_FORCED_STATE) & 0x80u) == 0u && obj8(g, PLAYER_SUB_STATE) != 0x0Eu && obj8(g, PLAYER_SUB_STATE) != 0x4Au && obj8(g, PLAYER_SUB_STATE) != 0x4Eu && obj8(g, PLAYER_SUB_STATE) != 0x4Cu && obj8(g, PLAYER_SUB_STATE) != 0x50u && obj8(g, PLAYER_SUB_STATE) != 0x5Cu && obj8(g, PLAYER_SUB_STATE) != 0x5Eu) {
        if (obj8(g, PLAYER_BIG_SHOT_COUNT) == 0u) {
            if ((obj8(g, PLAYER_PAD_HELD + 1u) & 0x40u) != 0u) {
                set_obj8(g, PLAYER_SHOT_CONTROL, obj8(g, PLAYER_SHOT_CONTROL) | 1u);
                set_obj8(g, PLAYER_FIRST_SHOT_READY, 2u);
                set_obj8(g, PLAYER_SECOND_SHOT_READY, 2u);
                if ((ram8(g, WRAM_PROGRESS_FLAGS) & 0x80u) == 0u) {
                    set_obj8(g, PLAYER_SABRE_READY, 0u);
                } else {
                    set_obj8(g, PLAYER_SABRE_READY, 2u);
                }
                check_ground_state(g);
                if (!g->z) {
                    check_air_state(g);
                    if (!g->z) {
                        return;
                    }
                    set_obj8(g, PLAYER_DOUBLE_SHOT_PHASE, 0u);
                    player_to_air_first_shot(g);
                } else if (!g->v) {
                    set_obj8(g, PLAYER_DOUBLE_SHOT_PHASE, 0u);
                    player_to_first_shot(g);
                } else {
                    set_obj8(g, PLAYER_SHOT_CONTROL, obj8(g, PLAYER_SHOT_CONTROL) | 8u);
                    set_obj8(g, PLAYER_SHOT_LEVEL, 6u);
                    set_obj8(g, PLAYER_SHOT_TILE_OFFSET, 8u);
                    set_obj8(g, PLAYER_FIRST_SHOT_READY, 0u);
                    play_sound_centred(g, 5u);
                }
                set_obj8(g, PLAYER_HYPER_STEP, 4u);
            }
        } else {
            set_obj8(g, PLAYER_SHOT_CONTROL, obj8(g, PLAYER_SHOT_CONTROL) | 0x20u);
        }
    }
}

ROUTINE(hyper_charge_wait_for_shots) {
    if (((obj8(g, PLAYER_FIRST_SHOT_READY) | obj8(g, PLAYER_SECOND_SHOT_READY)) | obj8(g, PLAYER_SABRE_READY)) == 0u) {
        set_obj8(g, PLAYER_HYPER_STEP, 2u);
    }
}

ROUTINE(hyper_charge_restore) {
    if (obj8(g, PLAYER_SUB_STATE) == 0x22u) {
        return;
    }
    uint8_t value_2 = 0u;
    if (obj8(g, PLAYER_FIRST_SHOT_READY) == 0u) {
        value_2 = 4u;
    } else {
        value_2 = 2u;
    }
    set_obj8(g, PLAYER_HYPER_STEP, value_2);
    set_obj8(g, PLAYER_SHOT_CONTROL, obj8(g, PLAYER_SHOT_CONTROL) | 2u);
    uint8_t shot_control = obj8(g, PLAYER_SHOT_CONTROL);
    set_obj8(g, PLAYER_SHOT_CONTROL, shot_control | 4u);
    if ((shot_control & 4u) == 0u) {
        spawn_hyper_charge_aura(g);
    }
    set_obj8(g, PLAYER_SHOT_CONTROL, obj8(g, PLAYER_SHOT_CONTROL) | 0x80u);
    set_obj8(g, PLAYER_CHARGE_TIME, 0u);
    set_obj8(g, PLAYER_CHARGE_FLASH_LEVEL, 4u);
    set_obj8(g, PLAYER_CHARGE_FLASH_TIMER, 4u);
    uint8_t value = 0u;
    if ((ram8(g, WRAM_PROGRESS_FLAGS) & 0x80u) == 0u) {
        value = 4u;
    } else {
        value = 8u;
    }
    set_obj8(g, PLAYER_CHARGE_FLASH_STEP, value);
    play_sound_centred(g, 2u);
}

ROUTINE(update_charge) {
    check_second_shot(g);
    check_sabre(g);
    flash_charge_palette(g);
    if (obj8(g, PLAYER_BIG_SHOT_COUNT) == 0u) {
        if ((obj8(g, PLAYER_CHARACTER) == 0u && (ram8(g, WRAM_PROGRESS_FLAGS) & 0x80u) == 0u && (ram8(g, WRAM_ARMOUR) & 2u) == 0u && obj8(g, PLAYER_WEAPON) != 0u) || obj8(g, PLAYER_CHARGE_OFF) != 0u || ram8(g, WRAM_STAGE_END) != 0u) {
            if ((obj8(g, PLAYER_MOVE_FLAGS) & 0x40u) != 0u) {
                set_obj8(g, PLAYER_MOVE_FLAGS, obj8(g, PLAYER_MOVE_FLAGS) & 0xBFu);
                play_sound_centred(g, 3u);
            }
            set_obj8(g, PLAYER_CHARGE_STATE, 0u);
            set_obj8(g, PLAYER_CHARGE_FLASH_LEVEL, 0u);
            set_obj8(g, PLAYER_CHARGE_FLASH_TIMER, 0u);
            return;
        }
        if (obj8(g, PLAYER_WEAPON) != 0x12u && obj8(g, PLAYER_FORCED_STATE) != 0x8Eu && obj8(g, PLAYER_SCENE_HOLD) == 0u) {
            switch (obj8(g, PLAYER_CHARGE_STATE)) {
            case 0u: charge_wait(g); break;
            case 2u: charge_start(g); break;
            case 4u: charge_first_level(g); break;
            case 6u: charge_second_level(g); break;
            case 8u: charge_third_level(g); break;
            case 0x0Au: charge_full(g); break;
            case 0x0Cu: charge_wait_for_sabre(g); break;
            default: break;
            }
        }
    }
}

ROUTINE(charge_wait) {
    if ((obj8(g, PLAYER_PAD_HELD + 1u) & 0x40u) != 0u && (obj8(g, PLAYER_SECOND_SHOT_READY) | obj8(g, PLAYER_SABRE_READY)) == 0u) {
        set_obj8(g, PLAYER_CHARGE_STATE, 2u);
    }
    set_obj8(g, PLAYER_CHARGE_TIME, 0u);
}

ROUTINE(charge_start) {
    uint16_t second = g->y;
    if ((obj8(g, PLAYER_PAD_HELD + 1u) & 0x40u) == 0u) {
        set_obj8(g, PLAYER_CHARGE_STATE, 0u);
        return;
    }
    set_obj8(g, PLAYER_SHOT_CONTROL, obj8(g, PLAYER_SHOT_CONTROL) | 0x20u);
    add_obj8(g, PLAYER_CHARGE_TIME, 1);
    if (obj8(g, PLAYER_CHARGE_TIME) >= 0x14u) {
        if ((obj8(g, PLAYER_SECOND_SHOT_READY) | obj8(g, PLAYER_SABRE_READY)) == 0u) {
            set_obj8(g, PLAYER_CHARGE_FLASH_LEVEL, 4u);
            set_obj8(g, PLAYER_CHARGE_FLASH_TIMER, 4u);
            set_obj8(g, PLAYER_CHARGE_FLASH_STEP, 0u);
        }
        set_obj8(g, PLAYER_CHARGE_STATE, 4u);
        if ((obj8(g, PLAYER_MOVE_FLAGS) & 1u) == 0u) {
            play_sound_centred(g, 2u);
            set_obj8(g, PLAYER_SCENE_FLAGS, obj8(g, PLAYER_SCENE_FLAGS) | 1u);
            find_shot_effect_slot(g);
            if (g->z) {
                set_near8(g, g->x, near8(g, g->x) - 1u);
                set_near8(g, g->x + OBJ_TYPE, 1u);
            }
            g->y = (uint8_t)second;
        }
    }
}

ROUTINE(charge_first_level) {
    if ((obj8(g, PLAYER_PAD_HELD + 1u) & 0x40u) != 0u) {
        set_obj8(g, PLAYER_SHOT_CONTROL, obj8(g, PLAYER_SHOT_CONTROL) | 0x20u);
        add_obj8(g, PLAYER_CHARGE_TIME, 1);
        if (obj8(g, PLAYER_CHARGE_TIME) >= 0x50u) {
            set_obj8(g, PLAYER_CHARGE_FLASH_LEVEL, 2u);
            set_obj8(g, PLAYER_CHARGE_FLASH_TIMER, 2u);
            set_obj8(g, PLAYER_CHARGE_STATE, 6u);
        }
        return;
    }
    charge_sound_off(g);
    if (obj8(g, PLAYER_SECOND_SHOT_READY) == 0u) {
        set_obj8(g, PLAYER_CHARGE_FLASH_LEVEL, 0u);
        set_obj8(g, PLAYER_CHARGE_FLASH_TIMER, 0u);
    }
    check_shot_allowed(g);
    if (!g->z) {
        set_obj8(g, PLAYER_SHOT_LEVEL, 2u);
        set_obj8(g, PLAYER_SHOT_TILE_OFFSET, 0u);
    }
    set_obj8(g, PLAYER_CHARGE_STATE, 0u);
}

ROUTINE(charge_second_level) {
    if ((obj8(g, PLAYER_PAD_HELD + 1u) & 0x40u) != 0u) {
        set_obj8(g, PLAYER_SHOT_CONTROL, obj8(g, PLAYER_SHOT_CONTROL) | 0x20u);
        add_obj8(g, PLAYER_CHARGE_TIME, 1);
        if (obj8(g, PLAYER_CHARGE_TIME) >= 0x8Cu && (obj8(g, PLAYER_CHARACTER) != 0u || (ram8(g, WRAM_ARMOUR) & 2u) != 0u)) {
            set_obj8(g, PLAYER_CHARGE_STATE, 8u);
            set_obj8(g, PLAYER_CHARGE_FLASH_LEVEL, 1u);
            set_obj8(g, PLAYER_CHARGE_FLASH_TIMER, 1u);
            set_obj8(g, PLAYER_CHARGE_FLASH_STEP, 0x0Cu);
            set_obj8(g, PLAYER_FIRST_SHOT_READY, 1u);
            set_obj8(g, PLAYER_SECOND_SHOT_READY, 1u);
            set_obj8(g, PLAYER_SABRE_READY, 0u);
        }
        return;
    }
    charge_sound_off(g);
    if (obj8(g, PLAYER_SECOND_SHOT_READY) == 0u) {
        set_obj8(g, PLAYER_CHARGE_FLASH_LEVEL, 0u);
        set_obj8(g, PLAYER_CHARGE_FLASH_TIMER, 0u);
    }
    check_shot_allowed(g);
    if (!g->z) {
        set_obj8(g, PLAYER_SHOT_LEVEL, 8u);
        set_obj8(g, PLAYER_SHOT_TILE_OFFSET, 0u);
        if (obj8(g, PLAYER_CHARACTER) == 0u && obj8(g, PLAYER_WEAPON) == 0u && (ram8(g, WRAM_PROGRESS_FLAGS) & 0x80u) != 0u && (ram8(g, WRAM_ARMOUR) & 2u) == 0u) {
            set_obj8(g, PLAYER_SABRE_READY, 1u);
            set_obj8(g, PLAYER_CHARGE_FLASH_LEVEL, 1u);
            set_obj8(g, PLAYER_CHARGE_FLASH_TIMER, 1u);
            set_obj8(g, PLAYER_CHARGE_FLASH_STEP, 8u);
            set_obj8(g, PLAYER_CHARGE_STATE, 0x0Cu);
            return;
        }
    }
    set_obj8(g, PLAYER_CHARGE_STATE, 0u);
}

ROUTINE(charge_third_level) {
    uint8_t index = 0u;
    if ((obj8(g, PLAYER_PAD_HELD + 1u) & 0x40u) != 0u) {
        set_obj8(g, PLAYER_SHOT_CONTROL, obj8(g, PLAYER_SHOT_CONTROL) | 0x20u);
        add_obj8(g, PLAYER_CHARGE_TIME, 1);
        if (obj8(g, PLAYER_CHARGE_TIME) < 0xC8u) {
            index = (uint8_t)g->y;
        } else {
            set_obj8(g, PLAYER_CHARGE_STATE, 0x0Au);
            set_obj8(g, PLAYER_FIRST_SHOT_READY, 2u);
            set_obj8(g, PLAYER_SECOND_SHOT_READY, 2u);
            uint8_t value = 0u;
            if (obj8(g, PLAYER_CHARACTER) == 0u) {
                if (obj8(g, PLAYER_WEAPON) != 0u) {
                    index = (uint8_t)g->y;
                } else if ((ram8(g, WRAM_PROGRESS_FLAGS) & 0x80u) == 0u) {
                    set_obj8(g, PLAYER_CHARGE_FLASH_STEP, 4u);
                    index = (uint8_t)g->y;
                } else {
                    value = ram8(g, WRAM_PROGRESS_FLAGS);
                    set_obj8(g, PLAYER_SABRE_READY, value);
                    set_obj8(g, PLAYER_CHARGE_FLASH_STEP, 8u);
                    index = (uint8_t)g->y;
                }
                g->y = index;
                return;
            }
            value = obj8(g, PLAYER_CHARACTER);
            set_obj8(g, PLAYER_SABRE_READY, value);
            set_obj8(g, PLAYER_CHARGE_FLASH_STEP, 8u);
            index = (uint8_t)g->y;
        }
    } else {
        charge_sound_off(g);
        uint16_t second = g->y;
        release_weapon_charge(g);
        if (g->z) {
            check_ground_state(g);
            if (!g->z) {
                check_air_state(g);
                if (g->z) {
                    player_to_air_first_shot(g);
                    set_obj8(g, PLAYER_CHARGE_STATE, 0u);
                    return;
                }
            } else {
                if (!g->v) {
                    player_to_first_shot(g);
                    set_obj8(g, PLAYER_CHARGE_STATE, 0u);
                    return;
                }
                if (obj8(g, PLAYER_CHARACTER) != 0u) {
                    set_obj8(g, PLAYER_SHOT_LEVEL, rom8(g, KEEP_FIRST_SHOT_SHOT_LEVEL + obj8(g, PLAYER_SECOND_SHOT_READY)));
                } else {
                    set_obj8(g, PLAYER_SHOT_LEVEL, 6u);
                }
                set_obj8(g, PLAYER_SHOT_TILE_OFFSET, 8u);
            }
            set_obj8(g, PLAYER_FIRST_SHOT_READY, 0u);
            set_obj8(g, PLAYER_CHARGE_STATE, 0u);
            return;
        }
        index = second;
    }
    g->y = index;
}

ROUTINE(charge_full) {
    set_obj8(g, PLAYER_CHARGE_TIME, 0xC9u);
    uint8_t index = 0u;
    if ((obj8(g, PLAYER_PAD_HELD + 1u) & 0x40u) == 0u) {
        charge_sound_off(g);
        uint16_t second = g->y;
        release_weapon_charge(g);
        if (!g->z) {
            index = second;
        } else {
            check_ground_state(g);
            if (!g->z) {
                check_air_state(g);
                if (g->z) {
                    player_to_air_first_shot(g);
                    if (obj8(g, PLAYER_SABRE_READY) != 0u) {
                        set_obj8(g, PLAYER_CHARGE_STATE, 0x0Cu);
                        index = second;
                    } else {
                        set_obj8(g, PLAYER_CHARGE_STATE, 0u);
                        index = second;
                    }
                    g->y = index;
                    return;
                }
            } else {
                if (!g->v) {
                    player_to_first_shot(g);
                    if (obj8(g, PLAYER_SABRE_READY) != 0u) {
                        set_obj8(g, PLAYER_CHARGE_STATE, 0x0Cu);
                        index = second;
                    } else {
                        set_obj8(g, PLAYER_CHARGE_STATE, 0u);
                        index = second;
                    }
                    g->y = index;
                    return;
                }
                set_obj8(g, PLAYER_SHOT_LEVEL, 6u);
                set_obj8(g, PLAYER_SHOT_TILE_OFFSET, 8u);
            }
            set_obj8(g, PLAYER_FIRST_SHOT_READY, 0u);
            if (obj8(g, PLAYER_SABRE_READY) != 0u) {
                set_obj8(g, PLAYER_CHARGE_STATE, 0x0Cu);
                index = second;
            } else {
                set_obj8(g, PLAYER_CHARGE_STATE, 0u);
                index = second;
            }
        }
    } else {
        set_obj8(g, PLAYER_SHOT_CONTROL, obj8(g, PLAYER_SHOT_CONTROL) | 0x20u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(charge_wait_for_sabre) {
    if (obj8(g, PLAYER_SABRE_READY) == 0u) {
        set_obj8(g, PLAYER_CHARGE_STATE, 0u);
    }
}

ROUTINE(charge_sound_off) {
    if ((obj8(g, PLAYER_SHOT_CONTROL) & 0x80u) != 0u) {
        return;
    }
    set_obj8(g, PLAYER_MOVE_FLAGS, obj8(g, PLAYER_MOVE_FLAGS) & 0xBFu);
    play_sound_centred(g, 3u);
    load_weapon_palette(g);
}

ROUTINE(charge_reset_unless_sabre) {
    uint16_t slot = g->x;
    uint8_t value = 0u;
    if ((obj8(g, PLAYER_SHOT_CONTROL) & 0x80u) != 0u) {
        value = obj8(g, PLAYER_SHOT_CONTROL);
    } else if (obj8(g, PLAYER_SABRE_READY) != 0u) {
        value = obj8(g, PLAYER_SABRE_READY);
    } else {
        set_obj8(g, PLAYER_CHARGE_FLASH_LEVEL, 0u);
        set_obj8(g, PLAYER_CHARGE_FLASH_TIMER, 0u);
        load_weapon_palette(g);
        value = (uint8_t)g->a;
    }
    set_a8(g, value);
    g->x = slot;
}

ROUTINE(charge_reset) {
    uint16_t slot = g->x;
    uint8_t value = 0u;
    if ((obj8(g, PLAYER_SHOT_CONTROL) & 0x80u) != 0u) {
        value = obj8(g, PLAYER_SHOT_CONTROL);
    } else {
        set_obj8(g, PLAYER_CHARGE_FLASH_LEVEL, 0u);
        set_obj8(g, PLAYER_CHARGE_FLASH_TIMER, 0u);
        load_weapon_palette(g);
        value = (uint8_t)g->a;
    }
    set_a8(g, value);
    g->x = slot;
}

ROUTINE(release_weapon_charge) {
    bool flag = false;
    if (obj8(g, PLAYER_WEAPON) == 0u) {
        flag = obj8(g, PLAYER_WEAPON) == 0u;
    } else {
        set_obj8(g, PLAYER_CHARGE_FLASH_LEVEL, 0u);
        set_obj8(g, PLAYER_CHARGE_FLASH_TIMER, 0u);
        set_obj8(g, PLAYER_SECOND_SHOT_READY, 0u);
        set_obj8(g, PLAYER_SABRE_READY, 0u);
        check_shot_allowed(g);
        if (!g->z) {
            set_obj8(g, PLAYER_SHOT_LEVEL, 4u);
            set_obj8(g, PLAYER_SHOT_TILE_OFFSET, 0u);
        }
        set_obj8(g, PLAYER_FIRST_SHOT_READY, 0u);
        set_obj8(g, PLAYER_CHARGE_STATE, 0u);
        flag = false;
    }
    g->z = flag;
}

ROUTINE(check_shot_allowed) {
    uint8_t state = obj8(g, PLAYER_SUB_STATE);
    set_a8(g, state);
    g->z = state == 0x0Eu || state == 0x16u || state == 0x18u || state == 0x1Cu || state == 0x22u || state == 0x2Eu
        || state == 0x36u || state == 0x42u;
}

ROUTINE(check_ground_state) {
    bool flag = false;
    if (obj8(g, PLAYER_SUB_STATE) == 0u) {
        flag = obj8(g, PLAYER_SUB_STATE) == 0u;
    } else if (obj8(g, PLAYER_SUB_STATE) == 2u) {
        flag = obj8(g, PLAYER_SUB_STATE) == 2u;
    } else if (obj8(g, PLAYER_SUB_STATE) == 4u) {
        flag = obj8(g, PLAYER_SUB_STATE) == 4u;
    } else {
        if (obj8(g, PLAYER_SUB_STATE) != 0x0Au) {
            bool flag_2 = false;
            if (obj8(g, PLAYER_SUB_STATE) == 0x10u) {
                flag_2 = obj8(g, PLAYER_SUB_STATE) == 0x10u;
            } else {
                if (obj8(g, PLAYER_SUB_STATE) != 0x12u) {
                    if (obj8(g, PLAYER_SUB_STATE) == 0x14u) {
                        flag = obj8(g, PLAYER_SUB_STATE) == 0x14u;
                    } else if (obj8(g, PLAYER_SUB_STATE) == 0x68u) {
                        flag = obj8(g, PLAYER_SUB_STATE) == 0x68u;
                    } else if (obj8(g, PLAYER_SUB_STATE) == 0x6Au) {
                        flag = obj8(g, PLAYER_SUB_STATE) == 0x6Au;
                    } else if (obj8(g, PLAYER_SUB_STATE) == 0x20u) {
                        flag = obj8(g, PLAYER_SUB_STATE) == 0x20u;
                    } else if (obj8(g, PLAYER_SUB_STATE) == 0x54u) {
                        flag = obj8(g, PLAYER_SUB_STATE) == 0x54u;
                    } else {
                        flag = obj8(g, PLAYER_SUB_STATE) == 0x56u;
                    }
                    g->z = flag;
                    g->v = false;
                    return;
                }
                flag_2 = obj8(g, PLAYER_SUB_STATE) == 0x12u;
            }
            g->z = flag_2;
            g->v = true;
            return;
        }
        flag = obj8(g, PLAYER_SUB_STATE) == 0x0Au;
    }
    g->z = flag;
    g->v = false;
}

ROUTINE(check_air_state) {
    bool flag = false;
    if (obj8(g, PLAYER_SUB_STATE) == 6u) {
        flag = obj8(g, PLAYER_SUB_STATE) == 6u;
    } else if (obj8(g, PLAYER_SUB_STATE) == 8u) {
        flag = obj8(g, PLAYER_SUB_STATE) == 8u;
    } else if (obj8(g, PLAYER_SUB_STATE) == 0x24u) {
        flag = obj8(g, PLAYER_SUB_STATE) == 0x24u;
    } else if (obj8(g, PLAYER_SUB_STATE) == 0x26u) {
        flag = obj8(g, PLAYER_SUB_STATE) == 0x26u;
    } else if (obj8(g, PLAYER_SUB_STATE) == 0x28u) {
        flag = obj8(g, PLAYER_SUB_STATE) == 0x28u;
    } else {
        flag = obj8(g, PLAYER_SUB_STATE) == 0x2Au;
    }
    g->z = flag;
}

ROUTINE(check_second_shot) {
    uint16_t second = g->y;
    if ((obj8(g, PLAYER_CHARACTER) != 0u || (ram8(g, WRAM_ARMOUR) & 2u) != 0u) && ((obj8(g, PLAYER_SCENE_HOLD) == 0u && (obj8(g, PLAYER_PAD_PRESSED + 1u) & 0x40u) != 0u && obj8(g, PLAYER_SECOND_SHOT_READY) != 0u && (obj8(g, PLAYER_WEAPON) == 0u || obj8(g, PLAYER_WEAPON) == 0x12u)) && (obj8(g, PLAYER_FIRST_SHOT_READY) | obj8(g, PLAYER_SHOT_LEVEL)) == 0u)) {
        check_ground_state(g);
        if (g->z) {
            if (!g->v) {
                set_obj8(g, PLAYER_DOUBLE_SHOT_PHASE, 0u);
                set_a8(g, 0x4Cu);
                g->y = (uint8_t)second;
                player_set_state(g);
                return;
            }
            uint8_t value = 0u;
            if (obj8(g, PLAYER_CHARACTER) != 0u) {
                value = 8u;
            } else {
                value = rom8(g, KEEP_FIRST_SHOT_SHOT_LEVEL + obj8(g, PLAYER_SECOND_SHOT_READY));
            }
            set_obj8(g, PLAYER_SHOT_LEVEL, value);
            set_obj8(g, PLAYER_SHOT_TILE_OFFSET, 0u);
            set_obj8(g, PLAYER_SECOND_SHOT_READY, 0u);
            set_obj8(g, PLAYER_SHOT_LIMIT, 5u);
            uint8_t index = 0u;
            if (obj8(g, PLAYER_SUB_STATE) == 0x12u) {
                set_obj8(g, PLAYER_SHOT_CONTROL, obj8(g, PLAYER_SHOT_CONTROL) | 8u);
                set_a8(g, 0x1Fu);
                shoot_while_moving(g);
                index = (uint8_t)g->y;
            } else {
                set_obj8(g, PLAYER_SHOT_CONTROL, obj8(g, PLAYER_SHOT_CONTROL) | 8u);
                set_a8(g, 0x22u);
                shoot_standing(g);
                index = (uint8_t)g->y;
            }
            set_obj8(g, PLAYER_SHOT_CONTROL, obj8(g, PLAYER_SHOT_CONTROL) | 0x20u);
            set_obj8(g, PLAYER_SHOT_LIMIT, rom8(g, APPLY_MENU_WEAPON_PLAYER_SHOT_LIMIT + (obj8(g, PLAYER_WEAPON) >> 1)));
            play_sound_centred(g, 5u);
            g->y = index;
            charge_reset_unless_sabre(g);
            return;
        }
        check_air_state(g);
        if (g->z) {
            set_obj8(g, PLAYER_DOUBLE_SHOT_PHASE, 0u);
            set_a8(g, 0x50u);
            g->y = (uint8_t)second;
            player_set_state(g);
        }
    }
}

ROUTINE(check_sabre) {
    uint8_t index = 0u;
    if (obj8(g, PLAYER_CHARACTER) == 0u && (ram8(g, WRAM_PROGRESS_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else if ((obj8(g, PLAYER_SHOT_CONTROL) & 0x20u) != 0u) {
        index = (uint8_t)g->y;
    } else if ((obj8(g, PLAYER_SECOND_SHOT_READY) | obj8(g, PLAYER_SHOT_LEVEL)) != 0u) {
        index = (uint8_t)g->y;
    } else if (obj8(g, PLAYER_SCENE_HOLD) != 0u) {
        index = (uint8_t)g->y;
    } else if ((obj8(g, PLAYER_PAD_PRESSED + 1u) & 0x40u) == 0u) {
        index = (uint8_t)g->y;
    } else if (obj8(g, PLAYER_SABRE_READY) == 0u) {
        index = (uint8_t)g->y;
    } else if (obj8(g, PLAYER_WEAPON) != 0u && obj8(g, PLAYER_WEAPON) != 0x12u) {
        index = (uint8_t)g->y;
    } else if ((obj8(g, PLAYER_BIG_SHOT_COUNT) | obj8(g, PLAYER_SHOT_TRAIL_COUNT)) == 0u) {
        set_obj8(g, PLAYER_SABRE_READY, 0u);
        charge_reset(g);
        uint16_t second = g->y;
        check_ground_state(g);
        if (g->z) {
            if (!g->v) {
                player_to_sabre(g);
                return;
            }
            set_obj8(g, PLAYER_SHOT_LEVEL, 0x20u);
            set_obj8(g, PLAYER_SHOT_TILE_OFFSET, 0u);
            return;
        }
        check_air_state(g);
        if (g->z) {
            set_a8(g, 0x5Eu);
            g->y = (uint8_t)second;
            player_set_state(g);
            return;
        }
        index = second;
    } else {
        set_obj8(g, PLAYER_SHOT_CONTROL, obj8(g, PLAYER_SHOT_CONTROL) | 0x20u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(flash_charge_palette) {
    uint8_t index_2 = 0u;
    uint8_t value_2 = 0u;
    if (obj8(g, PLAYER_CHARGE_FLASH_LEVEL) == 0u) {
        value_2 = high_byte(g->a);
        index_2 = (uint8_t)g->y;
    } else {
        add_obj8(g, PLAYER_CHARGE_FLASH_TIMER, -1);
        if (obj8(g, PLAYER_CHARGE_FLASH_TIMER) != 0u) {
            value_2 = high_byte(g->a);
            index_2 = (uint8_t)g->y;
        } else {
            set_obj8(g, PLAYER_CHARGE_FLASH_TIMER, 2u);
            uint16_t index = 0u;
            uint16_t value = 0u;
            if (rom16(g, FLASH_CHARGE_PALETTE_DATA + obj8(g, PLAYER_CHARGE_FLASH_STEP)) == 0u) {
                load_weapon_palette(g);
                value = g->a;
                index = g->y;
            } else {
                g->x = 0x0010u;
                g->y = rom16(g, FLASH_CHARGE_PALETTE_DATA + obj8(g, PLAYER_CHARGE_FLASH_STEP));
                load_palette_set_at(g);
                set_ram16(g, WRAM_PALETTE_DIRTY, 0u);
                add_ram16(g, WRAM_SPRITE_PALETTE_DIRTY, 1);
                value = g->a;
                index = g->y;
            }
            set_obj8(g, PLAYER_CHARGE_FLASH_STEP, obj8(g, PLAYER_CHARGE_FLASH_STEP) ^ 2u);
            value_2 = high_byte(value);
            index_2 = index;
        }
    }
    uint8_t value_3 = 0u;
    if (obj8(g, PLAYER_CHARGE_FLASH_LEVEL) != 1u) {
        value_3 = obj8(g, PLAYER_CHARGE_FLASH_LEVEL);
    } else if (obj8(g, PLAYER_FIRST_SHOT_READY) != 0u) {
        value_3 = obj8(g, PLAYER_FIRST_SHOT_READY);
    } else if ((obj8(g, PLAYER_SECOND_SHOT_READY) | obj8(g, PLAYER_SABRE_READY)) == 0u) {
        value_3 = obj8(g, PLAYER_SECOND_SHOT_READY) | obj8(g, PLAYER_SABRE_READY);
    } else if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
        value_3 = ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu;
    } else if ((ram8(g, WRAM_FRAME_COUNTER) & 0x0Fu) != 0u) {
        value_3 = ram8(g, WRAM_FRAME_COUNTER) & 0x0Fu;
    } else {
        play_sound_centred(g, 7u);
        value_3 = (uint8_t)g->a;
    }
    g->a = (value_2 << 8) | value_3;
    g->y = index_2;
}
