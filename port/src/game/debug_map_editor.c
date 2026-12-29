#include "helpers.h"

ROUTINE(run_debug_map_editor) {
    if ((ram8(g, WRAM_PAD1_HELD) & 0x10u) == 0u) {
        g->y = 0x0012u;
        load_palette_set(g);
    }
    uint16_t own_page = g->dp;
    g->dp = 0x1E18u;
    set_obj16(g, OBJ_ACTIVE, 0u);
    set_obj16(g, OBJ_SUB_STATE, 0u);
    set_obj16(g, OBJ_ANIM_STEP, 0u);
    set_obj16(g, OBJ_HITBOX + 1u, 0u);
    add_obj16(g, OBJ_ACTIVE, 1);
    set_obj16(g, OBJ_X_SUB, ram16(g, WRAM_CAMERA_X));
    set_obj16(g, OBJ_GROUP, ram16(g, WRAM_CAMERA_X));
    set_obj16(g, OBJ_Y_SUB, ram16(g, WRAM_CAMERA_Y));
    set_obj16(g, OBJ_LAYER, ram16(g, WRAM_CAMERA_Y));
    set_obj16(g, OBJ_SPRITE_SET, ram16(g, WRAM_COLLISION_TABLE));
    set_obj16(g, OBJ_X_ACCEL, 0x7080u);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_COLLISION_TABLE + 2u));
    set_ram8(g, WRAM_TILEMAP_DIRTY, 4u);
    set_obj8(g, OBJ_VISIBLE, ram8(g, WRAM_MAIN_LAYERS));
    set_obj8(g, OBJ_FRAME_FLAGS, ram8(g, WRAM_SUB_LAYERS));
    set_ram8(g, WRAM_MAIN_LAYERS, 0x17u);
    set_ram8(g, WRAM_SUB_LAYERS, 0u);
    reg_write8(g, BGMODE, 9u);
    draw_all_sprites_long(g);
    do {
        set_ram8(g, WRAM_FRAME_DONE, 0u);
        while (ram8(g, WRAM_FRAME_DONE) == 0u) {
            wait_a_little(g);
        }
        switch (obj8(g, OBJ_STATE)) {
        case 0u:
        case 0x10u: debug_map_editor_draw_labels(g); break;
        case 2u: debug_map_editor_scroll(g); break;
        case 4u:
        case 0x0Au: debug_map_editor_list_start(g); break;
        case 6u: debug_map_editor_list_all(g); break;
        case 8u:
        case 0x0Eu: debug_map_editor_list_wait(g); break;
        case 0x0Cu: debug_map_editor_list_collision(g); break;
        default: break;
        }
        debug_map_editor_cycle_layers(g);
    } while ((ram8(g, WRAM_PAD1_HELD) & 0x70u) != 0x70u);
    set_ram8(g, WRAM_MAIN_LAYERS, obj8(g, OBJ_VISIBLE));
    set_ram8(g, WRAM_SUB_LAYERS, obj8(g, OBJ_FRAME_FLAGS));
    g->dp = own_page;
    set_ram8(g, WRAM_FRAME_DONE, 0u);
    while (ram8(g, WRAM_FRAME_DONE) == 0u) {
        wait_a_little(g);
    }
    set_ram8(g, WRAM_TILEMAP_DIRTY, 4u);
}

ROUTINE(debug_map_editor_draw_labels) {
    set_obj8(g, OBJ_STATE, 2u);
    set_ram8(g, 0u, 0x44u);
    set_ram8(g, 1u, 8u);
    set_ram8(g, 2u, 6u);
    set_obj8(g, OBJ_ANIM_FLAGS, 0xF2u);
    set_obj8(g, OBJ_X_SPEED, 0xA5u);
    debug_map_editor_print_label(g);
    set_ram8(g, 0u, 0x64u);
    set_ram8(g, 1u, 8u);
    set_ram8(g, 2u, 6u);
    set_obj8(g, OBJ_ANIM_FLAGS, 0xF8u);
    set_obj8(g, OBJ_X_SPEED, 0xA5u);
    debug_map_editor_print_label(g);
    set_ram8(g, 0u, 0x84u);
    set_ram8(g, 1u, 8u);
    set_ram8(g, 2u, 0x0Bu);
    set_obj8(g, OBJ_ANIM_FLAGS, 0xFEu);
    set_obj8(g, OBJ_X_SPEED, 0xA5u);
    debug_map_editor_print_label(g);
    set_ram8(g, 0u, 0x4Fu);
    set_ram8(g, 1u, 8u);
    set_ram8(g, 2u, 8u);
    set_obj8(g, OBJ_ANIM_FLAGS, 9u);
    set_obj8(g, OBJ_X_SPEED, 0xA6u);
    debug_map_editor_print_label(g);
    set_ram8(g, 0u, 0x6Fu);
    set_ram8(g, 1u, 8u);
    set_ram8(g, 2u, 8u);
    set_obj8(g, OBJ_ANIM_FLAGS, 0x11u);
    set_obj8(g, OBJ_X_SPEED, 0xA6u);
    debug_map_editor_print_label(g);
}

ROUTINE(debug_map_editor_scroll) {
    debug_map_editor_read_scroll(g);
    uint16_t own_page = g->dp;
    g->dp = 0x1E58u;
    set_obj16(g, OBJ_LAST_X, obj16(g, OBJ_X));
    set_obj16(g, OBJ_LAST_Y, obj16(g, OBJ_Y));
    set_obj16(g, OBJ_X, ram16(g, 0x1E1Cu));
    set_obj16(g, OBJ_Y, ram16(g, 0x1E1Fu));
    update_back_layer_long(g);
    draw_front_edges_long(g);
    g->dp = own_page;
    debug_map_editor_print_numbers(g);
    set_ram16(g, WRAM_BG1_X, obj16(g, OBJ_X_SUB));
    set_ram16(g, WRAM_BG1_Y, obj16(g, OBJ_Y_SUB));
    set_ram16(g, WRAM_BG3_X, 0u);
    set_ram16(g, WRAM_BG3_Y, 0u);
    debug_map_editor_run_cursor(g);
    if ((ram8(g, WRAM_PAD1_PRESSED + 1u) & 0x40u) != 0u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(debug_map_editor_list_start) {
    set_ram8(g, WRAM_TILEMAP_DIRTY, 4u);
    set_ram8(g, WRAM_MAIN_LAYERS, ram8(g, WRAM_MAIN_LAYERS) & 0xEFu);
    set_obj8(g, OBJ_PROBE_X, 0u);
    set_obj8(g, OBJ_TERRAIN_TOUCH, 0x30u);
    set_obj16(g, OBJ_LAST_Y + 1u, obj16(g, OBJ_X_SUB) + 0x0018u);
    set_obj16(g, OBJ_HEALTH, obj16(g, OBJ_Y_SUB) + 0x0018u);
    uint16_t value = 0u;
    if ((obj8(g, OBJ_X_SUB) & 8u) == 0u) {
        value = obj8(g, OBJ_X_SUB) & 0x0Fu;
    } else {
        value = obj16(g, OBJ_X_SUB) | 0xFFF0u;
    }
    set_ram16(g, WRAM_BG3_X, value);
    uint16_t value_2 = 0u;
    if ((obj8(g, OBJ_Y_SUB) & 8u) == 0u) {
        value_2 = obj8(g, OBJ_Y_SUB) & 0x0Fu;
    } else {
        value_2 = obj16(g, OBJ_Y_SUB) | 0xFFF0u;
    }
    set_ram16(g, WRAM_BG3_Y, value_2);
    add_obj8(g, OBJ_STATE, 1);
    add_obj8(g, OBJ_STATE, 1);
}

ROUTINE(debug_map_editor_list_wait) {
    if ((ram8(g, WRAM_PAD1_PRESSED + 1u) & 0x40u) != 0u) {
        add_obj8(g, OBJ_STATE, 1);
        add_obj8(g, OBJ_STATE, 1);
        set_ram8(g, WRAM_TILEMAP_DIRTY, 4u);
        set_ram8(g, WRAM_MAIN_LAYERS, ram8(g, WRAM_MAIN_LAYERS) | 0x10u);
    }
}

ROUTINE(debug_map_editor_list_all) {
    debug_map_editor_read_row(g);
    set_obj16(g, OBJ_LAST_X + 1u, 0u);
    set_ram16(g, 0x10u, 0u);
    uint16_t value = 0u;
    do {
        if (mem8(g, obj24(g, OBJ_SPRITE_SET) + ram16(g, 0xF0C8u + obj16(g, OBJ_LAST_X + 1u))) != 0u) {
            value = ram16(g, 0xF0C8u + obj16(g, OBJ_LAST_X + 1u));
            set_a8(g, high_byte(value));
            debug_map_editor_byte_to_digits(g);
            set_ram8(g, 0xF000u + ram8(g, 0x10u), ram8(g, 1u));
            set_ram8(g, 0xF002u + ram8(g, 0x10u), ram8(g, 0u));
            set_ram8(g, 0xF001u + ram8(g, 0x10u), obj8(g, OBJ_TERRAIN_TOUCH));
            set_ram8(g, 0xF003u + ram8(g, 0x10u), ram8(g, 0xF001u + ram8(g, 0x10u)));
            set_a8(g, value);
            debug_map_editor_byte_to_digits(g);
            set_ram8(g, 0xF100u + ram8(g, 0x10u), ram8(g, 1u));
            set_ram8(g, 0xF102u + ram8(g, 0x10u), ram8(g, 0u));
            set_ram8(g, 0xF101u + ram8(g, 0x10u), obj8(g, OBJ_TERRAIN_TOUCH));
            set_ram8(g, 0xF103u + ram8(g, 0x10u), ram8(g, 0xF101u + ram8(g, 0x10u)));
        } else {
            set_ram16(g, 0xF000u + ram8(g, 0x10u), 0u);
            set_ram16(g, 0xF002u + ram8(g, 0x10u), 0u);
            set_ram16(g, 0xF100u + ram8(g, 0x10u), 0u);
            set_ram16(g, 0xF102u + ram8(g, 0x10u), 0u);
        }
        set_obj8(g, OBJ_TERRAIN_TOUCH, obj8(g, OBJ_TERRAIN_TOUCH) ^ 0x0Cu);
        add_obj8(g, OBJ_LAST_X + 1u, 1);
        add_obj8(g, OBJ_LAST_X + 1u, 1);
        add_ram8(g, 0x10u, 4);
    } while (ram8(g, 0x10u) < 0x38u);
    debug_map_editor_queue_row(g);
    set_obj8(g, OBJ_TERRAIN_TOUCH, obj8(g, OBJ_TERRAIN_TOUCH) ^ 0x0Cu);
    add_obj8(g, OBJ_PROBE_X, 1);
    if (obj8(g, OBJ_PROBE_X) >= 0x0Cu) {
        add_obj8(g, OBJ_STATE, 1);
        add_obj8(g, OBJ_STATE, 1);
    }
}

ROUTINE(debug_map_editor_list_collision) {
    debug_map_editor_read_row(g);
    set_obj16(g, OBJ_LAST_X + 1u, 0u);
    set_ram16(g, 0x10u, 0u);
    do {
        if (mem8(g, obj24(g, OBJ_SPRITE_SET) + ram16(g, 0xF0C8u + obj16(g, OBJ_LAST_X + 1u))) != 0u) {
            set_a8(g, mem8(g, obj24(g, OBJ_SPRITE_SET) + ram16(g, 0xF0C8u + obj16(g, OBJ_LAST_X + 1u))));
            debug_map_editor_byte_to_digits(g);
            set_ram8(g, 0xF000u + ram8(g, 0x10u), ram8(g, 1u));
            set_ram8(g, 0xF002u + ram8(g, 0x10u), ram8(g, 0u));
            set_ram8(g, 0xF001u + ram8(g, 0x10u), obj8(g, OBJ_TERRAIN_TOUCH));
            set_ram8(g, 0xF003u + ram8(g, 0x10u), ram8(g, 0xF001u + ram8(g, 0x10u)));
            set_ram8(g, 0xF100u + ram8(g, 0x10u), 0u);
            set_ram8(g, 0xF102u + ram8(g, 0x10u), 0u);
            set_ram8(g, 0xF101u + ram8(g, 0x10u), 0u);
            set_ram8(g, 0xF103u + ram8(g, 0x10u), 0u);
        } else {
            set_ram16(g, 0xF000u + ram8(g, 0x10u), 0u);
            set_ram16(g, 0xF002u + ram8(g, 0x10u), 0u);
            set_ram16(g, 0xF100u + ram8(g, 0x10u), 0u);
            set_ram16(g, 0xF102u + ram8(g, 0x10u), 0u);
        }
        set_obj8(g, OBJ_TERRAIN_TOUCH, obj8(g, OBJ_TERRAIN_TOUCH) ^ 0x0Cu);
        add_obj8(g, OBJ_LAST_X + 1u, 1);
        add_obj8(g, OBJ_LAST_X + 1u, 1);
        add_ram8(g, 0x10u, 4);
    } while (ram8(g, 0x10u) < 0x38u);
    debug_map_editor_queue_row(g);
    set_obj8(g, OBJ_TERRAIN_TOUCH, obj8(g, OBJ_TERRAIN_TOUCH) ^ 0x0Cu);
    add_obj8(g, OBJ_PROBE_X, 1);
    if (obj8(g, OBJ_PROBE_X) >= 0x0Cu) {
        add_obj8(g, OBJ_STATE, 1);
        add_obj8(g, OBJ_STATE, 1);
    }
}

ROUTINE(debug_map_editor_print_label) {
    set_ram8(g, WRAM_TILEMAP_QUEUE + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x80u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 1u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), ram8(g, 0u));
    set_ram8(g, WRAM_TILEMAP_QUEUE + 2u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), ram8(g, 1u));
    set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), ram8(g, 2u) << 1);
    uint8_t index = ram8(g, WRAM_TILEMAP_QUEUE_SIZE) + 4u;
    uint8_t index_2 = 0u;
    do {
        set_ram8(g, WRAM_TILEMAP_QUEUE + index, mem8(g, ((uint32_t)g->db << 16) + (uint32_t)obj16(g, OBJ_ANIM_FLAGS) + index_2));
        set_ram8(g, WRAM_TILEMAP_QUEUE + 1u + index, 0x20u);
        index = index + 2u;
        index_2 = index_2 + 1u;
    } while (index_2 != ram8(g, 2u));
    set_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, index);
}

ROUTINE(debug_map_editor_read_scroll) {
    set_ram8(g, 1u, 0u);
    if ((ram8(g, WRAM_PAD1_HELD + 1u) & 0x80u) != 0u) {
        set_ram8(g, 0u, 8u);
    } else {
        set_ram8(g, 0u, 2u);
    }
    if ((ram8(g, WRAM_PAD1_HELD + 1u) & 0x0Cu) != 0u) {
        set_a8(g, ram8(g, WRAM_PAD1_HELD + 1u));
        debug_map_editor_scroll_y(g);
    }
    if ((ram8(g, WRAM_PAD1_HELD + 1u) & 3u) != 0u) {
        set_a8(g, ram8(g, WRAM_PAD1_HELD + 1u));
        debug_map_editor_scroll_x(g);
    }
}

ROUTINE(debug_map_editor_scroll_y) {
    if (((uint8_t)g->a & 8u) == 0u) {
        set_obj16(g, OBJ_Y_SUB, obj16(g, OBJ_Y_SUB) + ram16(g, 0u));
    } else {
        uint16_t value = 0u;
        if (((uint16_t)(obj16(g, OBJ_Y_SUB) - ram16(g, 0u)) & 0x8000u) == 0u) {
            value = obj16(g, OBJ_Y_SUB) - ram16(g, 0u);
        } else {
            value = 0u;
        }
        set_obj16(g, OBJ_Y_SUB, value);
    }
}

ROUTINE(debug_map_editor_scroll_x) {
    if (((uint8_t)g->a & 2u) == 0u) {
        set_obj16(g, OBJ_X_SUB, obj16(g, OBJ_X_SUB) + ram16(g, 0u));
    } else {
        uint16_t value = 0u;
        if (((uint16_t)(obj16(g, OBJ_X_SUB) - ram16(g, 0u)) & 0x8000u) == 0u) {
            value = obj16(g, OBJ_X_SUB) - ram16(g, 0u);
        } else {
            value = 0u;
        }
        set_obj16(g, OBJ_X_SUB, value);
    }
}

ROUTINE(debug_map_editor_print_numbers) {
    set_ram8(g, 0u, 0x4Au);
    set_ram8(g, 1u, 8u);
    set_ram8(g, 2u, obj8(g, OBJ_X_SPEED + 1u));
    set_ram8(g, 3u, obj8(g, OBJ_Y_SPEED));
    debug_map_editor_print_word(g);
    set_ram8(g, 0u, 0x6Au);
    set_ram8(g, 1u, 8u);
    set_ram8(g, 2u, obj8(g, OBJ_Y_SPEED + 1u));
    set_ram8(g, 3u, obj8(g, OBJ_Y_ACCEL));
    debug_map_editor_print_word(g);
    set_ram8(g, 0u, 0x8Fu);
    set_ram8(g, 1u, 8u);
    set_ram8(g, 2u, obj8(g, OBJ_ANIM_STEP));
    set_ram8(g, 3u, obj8(g, OBJ_ANIM_STEP + 1u));
    debug_map_editor_print_word(g);
    set_ram16(g, 0u, obj16(g, OBJ_X_SPEED + 1u));
    set_ram16(g, 2u, obj16(g, OBJ_Y_SPEED + 1u));
    uint16_t own_page = g->dp;
    g->dp = 0u;
    block_address_front_long(g);
    set_ram16(g, 2u, ram16(g, WRAM_BLOCK_MAP + g->x));
    g->dp = own_page;
    set_obj16(g, OBJ_HITBOX + 1u, ram16(g, WRAM_BLOCK_MAP + g->x));
    set_ram16(g, 0u, 0x0857u);
    debug_map_editor_print_word(g);
    set_ram8(g, 2u, mem8(g, obj24(g, OBJ_SPRITE_SET) + obj16(g, OBJ_HITBOX + 1u)));
    set_ram8(g, 3u, 0u);
    set_ram16(g, 0u, 0x0877u);
    debug_map_editor_print_word(g);
}

ROUTINE(debug_map_editor_print_word) {
    set_ram8(g, WRAM_TILEMAP_QUEUE + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x80u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 1u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), ram8(g, 0u));
    set_ram8(g, WRAM_TILEMAP_QUEUE + 2u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), ram8(g, 1u));
    set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 8u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 4u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), rom8(g, DEBUG_MAP_EDITOR_PRINT_WORD_TILEMAP_QUEUE + (ram8(g, 3u) >> 4)));
    set_ram8(g, WRAM_TILEMAP_QUEUE + 5u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x28u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 6u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), rom8(g, DEBUG_MAP_EDITOR_PRINT_WORD_TILEMAP_QUEUE + (ram8(g, 3u) & 0x0Fu)));
    set_ram8(g, WRAM_TILEMAP_QUEUE + 7u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x28u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 8u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), rom8(g, DEBUG_MAP_EDITOR_PRINT_WORD_TILEMAP_QUEUE + (ram8(g, 2u) >> 4)));
    set_ram8(g, WRAM_TILEMAP_QUEUE + 9u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x28u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 10u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), rom8(g, DEBUG_MAP_EDITOR_PRINT_WORD_TILEMAP_QUEUE + (ram8(g, 2u) & 0x0Fu)));
    set_ram8(g, WRAM_TILEMAP_QUEUE + 11u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x28u);
    add_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, 12);
}

ROUTINE(debug_map_editor_byte_to_digits) {
    set_ram8(g, 2u, (uint8_t)g->a);
    set_ram8(g, 1u, rom8(g, DEBUG_MAP_EDITOR_PRINT_WORD_TILEMAP_QUEUE + ((uint8_t)g->a >> 4)));
    set_ram8(g, 0u, rom8(g, DEBUG_MAP_EDITOR_PRINT_WORD_TILEMAP_QUEUE + (ram8(g, 2u) & 0x0Fu)));
}

ROUTINE(debug_map_editor_cycle_layers) {
    if ((ram8(g, WRAM_PAD1_PRESSED) & 0x80u) != 0u) {
        set_ram8(g, WRAM_MAIN_LAYERS, ((ram8(g, WRAM_MAIN_LAYERS) + 1u) & 0x13u) | 4u);
    }
}

ROUTINE(debug_map_editor_run_cursor) {
    set_ram8(g, 0u, 2u);
    if ((ram8(g, WRAM_PAD2_HELD + 1u) & 0x80u) != 0u) {
        set_ram8(g, 0u, 8u);
    }
    uint8_t value_2 = 0u;
    if ((ram8(g, WRAM_PAD2_HELD + 1u) & 3u) == 0u) {
        value_2 = ram8(g, WRAM_PAD2_HELD + 1u);
    } else {
        uint8_t value = 0u;
        if ((ram8(g, WRAM_PAD2_HELD + 1u) & 2u) == 0u) {
            if (!((uint32_t)obj8(g, OBJ_X_ACCEL) + ram8(g, 0u) > 0xFFu)) {
                value = obj8(g, OBJ_X_ACCEL) + ram8(g, 0u);
            } else {
                value = 0xFFu;
            }
        } else if (obj8(g, OBJ_X_ACCEL) >= ram8(g, 0u)) {
            value = obj8(g, OBJ_X_ACCEL) - ram8(g, 0u);
        } else {
            value = 0u;
        }
        set_obj8(g, OBJ_X_ACCEL, value);
        value_2 = ram8(g, WRAM_PAD2_HELD + 1u);
    }
    if ((value_2 & 0x0Cu) != 0u) {
        uint8_t value_3 = 0u;
        if ((value_2 & 8u) == 0u) {
            if ((uint8_t)(obj8(g, OBJ_HITBOX) + ram8(g, 0u)) < 0xE0u) {
                value_3 = obj8(g, OBJ_HITBOX) + ram8(g, 0u);
            } else {
                value_3 = 0xDFu;
            }
        } else if (obj8(g, OBJ_HITBOX) >= ram8(g, 0u)) {
            value_3 = obj8(g, OBJ_HITBOX) - ram8(g, 0u);
        } else {
            value_3 = 0u;
        }
        set_obj8(g, OBJ_HITBOX, value_3);
    }
    set_ram16(g, 0u, obj8(g, OBJ_X_ACCEL) + obj16(g, OBJ_X_SUB));
    set_obj16(g, OBJ_X_SPEED + 1u, ram16(g, 0u));
    set_ram16(g, 2u, obj8(g, OBJ_HITBOX) + obj16(g, OBJ_Y_SUB));
    set_obj16(g, OBJ_Y_SPEED + 1u, ram16(g, 2u));
    if ((ram8(g, WRAM_PAD2_PRESSED) & 0x30u) != 0u) {
        if ((ram8(g, WRAM_PAD2_PRESSED) & 0x20u) == 0u) {
            add_obj16(g, OBJ_ANIM_STEP, -1);
        } else {
            add_obj16(g, OBJ_ANIM_STEP, 1);
        }
        set_obj16(g, OBJ_ANIM_STEP, obj16(g, OBJ_ANIM_STEP) & 0x1FFFu);
    }
    if ((ram8(g, WRAM_PAD2_PRESSED) & 0x80u) != 0u) {
        set_obj16(g, OBJ_ANIM_STEP, obj16(g, OBJ_HITBOX + 1u));
    }
    if ((ram8(g, WRAM_PAD2_PRESSED + 1u) & 0x40u) != 0u) {
        set_ram8(g, 8u, obj8(g, OBJ_ANIM_STEP));
        set_ram8(g, 9u, obj8(g, OBJ_ANIM_STEP + 1u));
        set_block_long(g);
        redraw_front_block_long(g);
    }
    reg_write8(g, 0x61FEu, 0x80u);
    reg_write8(g, 0x61FFu, 0x30u);
    reg_write8(g, 0x61FCu, obj8(g, OBJ_X_ACCEL) - 4u);
    reg_write8(g, 0x61FDu, obj8(g, OBJ_HITBOX) - 4u);
    reg_write8(g, 0x621Fu, 0u);
}

ROUTINE(debug_map_editor_read_row) {
    set_obj16(g, OBJ_LAST_X + 1u, 0u);
    set_ram16(g, 0u, obj16(g, OBJ_LAST_Y + 1u));
    set_ram16(g, 2u, (obj8(g, OBJ_PROBE_X) << 4) + obj16(g, OBJ_HEALTH));
    for (;;) {
        uint16_t own_page = g->dp;
        g->dp = 0u;
        block_address_front_long(g);
        g->dp = own_page;
        uint16_t last_x = obj16(g, OBJ_LAST_X + 1u);
        set_ram16(g, 0xF0C8u + last_x, ram16(g, WRAM_BLOCK_MAP + g->x));
        if (last_x >= 0x001Cu) {
            break;
        }
        add_ram16(g, 0u, 16);
        add_obj16(g, OBJ_LAST_X + 1u, 1);
        add_obj16(g, OBJ_LAST_X + 1u, 1);
    }
}

ROUTINE(debug_map_editor_queue_row) {
    uint16_t value_2 = obj8(g, OBJ_PROBE_X) << 6;
    set_ram16(g, WRAM_VRAM_QUEUE + 1u + ram8(g, WRAM_VRAM_QUEUE_SIZE), value_2 + 0x0842u);
    uint16_t value = value_2 + 0x0862u;
    set_ram16(g, WRAM_VRAM_QUEUE + 9u + ram8(g, WRAM_VRAM_QUEUE_SIZE), value);
    set_ram16(g, WRAM_VRAM_QUEUE + 3u + ram8(g, WRAM_VRAM_QUEUE_SIZE), 0x0038u);
    set_ram16(g, WRAM_VRAM_QUEUE + 11u + ram8(g, WRAM_VRAM_QUEUE_SIZE), 0x0038u);
    set_ram16(g, WRAM_VRAM_QUEUE + 5u + ram8(g, WRAM_VRAM_QUEUE_SIZE), 0xF000u);
    set_ram16(g, WRAM_VRAM_QUEUE + 13u + ram8(g, WRAM_VRAM_QUEUE_SIZE), 0xF100u);
    set_ram8(g, WRAM_VRAM_QUEUE + ram8(g, WRAM_VRAM_QUEUE_SIZE), 0x80u);
    set_ram8(g, WRAM_VRAM_QUEUE + 8u + ram8(g, WRAM_VRAM_QUEUE_SIZE), 0x80u);
    set_ram8(g, WRAM_VRAM_QUEUE + 7u + ram8(g, WRAM_VRAM_QUEUE_SIZE), 0x7Eu);
    set_ram8(g, WRAM_VRAM_QUEUE + 15u + ram8(g, WRAM_VRAM_QUEUE_SIZE), 0x7Eu);
    add_ram8(g, WRAM_VRAM_QUEUE_SIZE, 16);
}
