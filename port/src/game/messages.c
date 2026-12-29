#include "game/common.h"

#define LINE_ADDRESS 0x6Au
#define COLUMN 0x6Cu
#define SCRATCH 0x00u
#define SCRATCH_ATTR 0x01u
#define MESSAGE_TASK_SLOT 0x30u
#define TASK_MESSAGE_ADDRESS 0xE624u
#define CURSOR_TILE 0x25u

static uint16_t tilemap_address(uint16_t at) {
    return (uint16_t)((at & 0x07FFu) | 0x0800u);
}

static uint8_t queue_size(const Game *g) {
    return obj8(g, WRAM_TILEMAP_QUEUE_SIZE);
}

static void set_queue_size(Game *g, uint8_t size) {
    set_a8(g, size);
    set_obj8(g, WRAM_TILEMAP_QUEUE_SIZE, size);
}

static void move_cursor(Game *g, uint8_t tile) {
    uint8_t at;
    set_obj8(g, SCRATCH, tile);
    set_obj8(g, SCRATCH_ATTR, 0x20u);
    at = queue_size(g);
    set_ram8(g, WRAM_TILEMAP_QUEUE + at, 0x80u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + at, 2u);
    set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + at, tilemap_address((uint16_t)(obj16(g, LINE_ADDRESS) + obj16(g, COLUMN) + 0x20u)));
    g->a = obj16(g, SCRATCH);
    set_ram16(g, WRAM_TILEMAP_QUEUE + 4u + at, g->a);
    g->x = at;
    set_queue_size(g, (uint8_t)(at + 6u));
}

ROUTINE(message_task) {
    wait_for_upload_room(g);
    if ((ram8(g, WRAM_MESSAGE_NUMBER) & 0x80u) == 0u) {
        g->y = 0x000Eu;
        queue_uploads(g);
    }
    task_yield(g);
    set_ram8(g, WRAM_MAIN_LAYERS, ram8(g, WRAM_MAIN_LAYERS) | 4u);
    set_ram8(g, WRAM_BG3_MAP, 0x0Au);
    set_ram16(g, WRAM_MESSAGE_RUNNING + 8u, rom16(g, MESSAGE_LIST + (uint8_t)((ram8(g, WRAM_MESSAGE_NUMBER) & 0x7Fu) << 1)));
    set_ram16(g, WRAM_MESSAGE_RUNNING + 12u, 0u);
    set_ram16(g, WRAM_MESSAGE_RUNNING + 14u, 0u);
    if (ram16(g, WRAM_LAYER_3_SCROLL_OFF) == 0u) {
        set_ram16(g, WRAM_BG3_X, 0u);
        set_ram16(g, WRAM_BG3_Y, 0u);
        set_ram16(g, WRAM_MESSAGE_LAST_SCROLL, 0u);
    }
    set_ram8(g, WRAM_MESSAGE_CUE, 0u);
    set_ram8(g, WRAM_MESSAGE_PAUSED, 0u);
    add_ram8(g, WRAM_MESSAGE_RUNNING + 15u, 1);
    set_ram8(g, WRAM_MESSAGE_LETTER_TIMER, ram8(g, WRAM_MESSAGE_SPEED));
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    uint8_t index_3 = 0u;
    uint8_t index_4 = 0u;
    uint8_t index_5 = 0u;
    uint8_t message_running = 0u;
    uint8_t value = 0u;
    for (;;) {
        g->y = index;
        read_message_byte(g);
        uint16_t second = g->y;
        if (((uint8_t)g->a & 0x80u) != 0u) {
            if (((uint8_t)g->a & 0x40u) == 0u) {
                break;
            }
            set_ram8(g, WRAM_MESSAGE_RUNNING + 14u, (((uint8_t)g->a & 0x0Fu) << 2) & 0x1Cu);
            set_ram8(g, WRAM_MESSAGE_RUNNING + 14u, ram8(g, WRAM_MESSAGE_RUNNING + 14u) | ((ram8(g, WRAM_MESSAGE_FLAGS) & 0x40u) >> 1));
            index = (uint8_t)g->y;
            continue;
        }
        set_ram8(g, WRAM_TILEMAP_QUEUE + 4u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), (uint8_t)g->a);
        set_ram8(g, WRAM_TILEMAP_QUEUE + 5u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), ram8(g, WRAM_MESSAGE_RUNNING + 14u));
        set_ram8(g, WRAM_TILEMAP_QUEUE + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x80u);
        set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), (((ram16(g, WRAM_MESSAGE_RUNNING + 10u) + ram16(g, WRAM_MESSAGE_RUNNING + 12u)) + 0x0020u) & 0x07FFu) | 0x0800u);
        add_ram16(g, WRAM_MESSAGE_RUNNING + 12u, 1);
        set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 2u);
        add_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, 6);
        if (ram8(g, WRAM_MESSAGE_PRINT_LATER) != 0u && ram8(g, 0x05FEu + ram8(g, WRAM_TILEMAP_QUEUE_SIZE)) != 0x20u) {
            set_ram8(g, WRAM_TILEMAP_QUEUE + 4u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x2Bu);
            set_ram8(g, WRAM_TILEMAP_QUEUE + 5u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), ram8(g, WRAM_MESSAGE_RUNNING + 14u));
            set_ram8(g, WRAM_TILEMAP_QUEUE + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x80u);
            set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), (((ram16(g, WRAM_MESSAGE_RUNNING + 10u) + ram16(g, WRAM_MESSAGE_RUNNING + 12u)) + 0x0020u) & 0x07FFu) | 0x0800u);
            set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 2u);
            add_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, 6);
        }
        if ((ram8(g, WRAM_MESSAGE_LETTER_TIMER) & 0x80u) == 0u) {
            add_ram8(g, WRAM_MESSAGE_LETTER_TIMER, -1);
            if (ram8(g, WRAM_MESSAGE_LETTER_TIMER) != 0u) {
                index = (uint8_t)g->y;
                continue;
            }
        }
        if (ram8(g, WRAM_MESSAGE_RUNNING + 15u) == 0u) {
            index_4 = (uint8_t)g->y;
        } else {
            if (ram8(g, WRAM_MESSAGE_RUNNING + 15u) == 1u) {
                index_2 = (uint8_t)g->y;
            } else if (ram8(g, WRAM_ENDING_STARTED) != 0u) {
                index_2 = (uint8_t)g->y;
            } else {
                if (ram8(g, WRAM_MESSAGE_PRINT_LATER) == 0u) {
                    value = 0x1Eu;
                } else {
                    random(g);
                    value = ((uint8_t)g->a & 3u) + 1u;
                }
                set_a8(g, value);
                sound_queue(g);
                index_2 = second;
            }
            message_running = ram8(g, WRAM_MESSAGE_RUNNING + 15u);
            check_message_button(g);
            if (g->z) {
                index_3 = message_running;
            } else {
                index_3 = 1u;
            }
            set_a8(g, index_3);
            task_wait(g);
            index_4 = index_2;
        }
        if ((ram8(g, WRAM_PLAYER_PAD_HELD + 1u) & 0x10u) == 0u) {
            index_5 = ram8(g, WRAM_MESSAGE_SPEED);
        } else {
            index_5 = 8u;
        }
        set_ram8(g, WRAM_MESSAGE_LETTER_TIMER, index_5);
        index = index_4;
    }
    switch ((uint8_t)(((uint8_t)g->a & 0x0Fu) << 1)) {
    case 0u: message_new_line(g); break;
    case 2u: message_wait_button(g); break;
    case 4u: message_end(g); break;
    case 6u: message_indent(g); break;
    case 8u: message_marked_letter_49(g); break;
    case 0x0Au: message_marked_letter_47(g); break;
    case 0x0Cu: message_scroll(g); break;
    case 0x0Eu: message_pause(g); break;
    case 0x10u: message_set_letter_wait(g); break;
    case 0x12u: message_set_position(g); break;
    case 0x14u: message_next_cue(g); break;
    case 0x16u: message_set_cue(g); break;
    case 0x18u: message_plain_letter(g); break;
    default: break;
    }
}

ROUTINE(message_new_line) {
    uint16_t message_running = ram16(g, WRAM_MESSAGE_RUNNING + 10u);
    set_ram16(g, WRAM_MESSAGE_RUNNING + 10u, ((message_running + 0x0020u) & 0x07FFu) | 0x0800u);
    set_ram16(g, WRAM_MESSAGE_RUNNING + 12u, 0u);
    uint16_t value_2 = (g->y + ram16(g, WRAM_MESSAGE_RUNNING + 8u)) + ((message_running >= 0xFFE0u) ? 1u : 0u);
    set_ram16(g, WRAM_MESSAGE_RUNNING + 8u, value_2);
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    uint8_t index_3 = 0u;
    uint8_t index_4 = 0u;
    uint8_t index_5 = 0u;
    uint8_t message_running_2 = 0u;
    uint8_t value = 0u;
    for (;;) {
        g->y = index;
        read_message_byte(g);
        uint16_t second = g->y;
        if (((uint8_t)g->a & 0x80u) != 0u) {
            if (((uint8_t)g->a & 0x40u) == 0u) {
                break;
            }
            set_ram8(g, WRAM_MESSAGE_RUNNING + 14u, (((uint8_t)g->a & 0x0Fu) << 2) & 0x1Cu);
            set_ram8(g, WRAM_MESSAGE_RUNNING + 14u, ram8(g, WRAM_MESSAGE_RUNNING + 14u) | ((ram8(g, WRAM_MESSAGE_FLAGS) & 0x40u) >> 1));
            index = (uint8_t)g->y;
            continue;
        }
        set_ram8(g, WRAM_TILEMAP_QUEUE + 4u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), (uint8_t)g->a);
        set_ram8(g, WRAM_TILEMAP_QUEUE + 5u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), ram8(g, WRAM_MESSAGE_RUNNING + 14u));
        set_ram8(g, WRAM_TILEMAP_QUEUE + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x80u);
        set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), (((ram16(g, WRAM_MESSAGE_RUNNING + 10u) + ram16(g, WRAM_MESSAGE_RUNNING + 12u)) + 0x0020u) & 0x07FFu) | 0x0800u);
        add_ram16(g, WRAM_MESSAGE_RUNNING + 12u, 1);
        set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 2u);
        add_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, 6);
        if (ram8(g, WRAM_MESSAGE_PRINT_LATER) != 0u && ram8(g, 0x05FEu + ram8(g, WRAM_TILEMAP_QUEUE_SIZE)) != 0x20u) {
            set_ram8(g, WRAM_TILEMAP_QUEUE + 4u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x2Bu);
            set_ram8(g, WRAM_TILEMAP_QUEUE + 5u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), ram8(g, WRAM_MESSAGE_RUNNING + 14u));
            set_ram8(g, WRAM_TILEMAP_QUEUE + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x80u);
            set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), (((ram16(g, WRAM_MESSAGE_RUNNING + 10u) + ram16(g, WRAM_MESSAGE_RUNNING + 12u)) + 0x0020u) & 0x07FFu) | 0x0800u);
            set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 2u);
            add_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, 6);
        }
        if ((ram8(g, WRAM_MESSAGE_LETTER_TIMER) & 0x80u) == 0u) {
            add_ram8(g, WRAM_MESSAGE_LETTER_TIMER, -1);
            if (ram8(g, WRAM_MESSAGE_LETTER_TIMER) != 0u) {
                index = (uint8_t)g->y;
                continue;
            }
        }
        if (ram8(g, WRAM_MESSAGE_RUNNING + 15u) == 0u) {
            index_4 = (uint8_t)g->y;
        } else {
            if (ram8(g, WRAM_MESSAGE_RUNNING + 15u) == 1u) {
                index_2 = (uint8_t)g->y;
            } else if (ram8(g, WRAM_ENDING_STARTED) != 0u) {
                index_2 = (uint8_t)g->y;
            } else {
                if (ram8(g, WRAM_MESSAGE_PRINT_LATER) == 0u) {
                    value = 0x1Eu;
                } else {
                    random(g);
                    value = ((uint8_t)g->a & 3u) + 1u;
                }
                set_a8(g, value);
                sound_queue(g);
                index_2 = second;
            }
            message_running_2 = ram8(g, WRAM_MESSAGE_RUNNING + 15u);
            check_message_button(g);
            if (g->z) {
                index_3 = message_running_2;
            } else {
                index_3 = 1u;
            }
            set_a8(g, index_3);
            task_wait(g);
            index_4 = index_2;
        }
        if ((ram8(g, WRAM_PLAYER_PAD_HELD + 1u) & 0x10u) == 0u) {
            index_5 = ram8(g, WRAM_MESSAGE_SPEED);
        } else {
            index_5 = 8u;
        }
        set_ram8(g, WRAM_MESSAGE_LETTER_TIMER, index_5);
        index = index_4;
    }
    switch ((uint8_t)(((uint8_t)g->a & 0x0Fu) << 1)) {
    case 0u: message_new_line(g); break;
    case 2u: message_wait_button(g); break;
    case 4u: message_end(g); break;
    case 6u: message_indent(g); break;
    case 8u: message_marked_letter_49(g); break;
    case 0x0Au: message_marked_letter_47(g); break;
    case 0x0Cu: message_scroll(g); break;
    case 0x0Eu: message_pause(g); break;
    case 0x10u: message_set_letter_wait(g); break;
    case 0x12u: message_set_position(g); break;
    case 0x14u: message_next_cue(g); break;
    case 0x16u: message_set_cue(g); break;
    case 0x18u: message_plain_letter(g); break;
    default: break;
    }
}

ROUTINE(message_wait_button) {
    uint16_t second = g->y;
    add_ram8(g, WRAM_MESSAGE_PAUSED, 1);
    task_yield(g);
    uint8_t index_6 = second;
    uint8_t index_7 = 0u;
    for (;;) {
        check_message_button(g);
        if (!g->z) {
            break;
        }
        if ((ram8(g, WRAM_FRAME_COUNTER) & 0x10u) == 0u) {
            clear_message_cursor(g);
            index_7 = index_6;
        } else {
            draw_message_cursor(g);
            index_7 = index_6;
        }
        task_yield(g);
        index_6 = index_7;
    }
    set_ram8(g, WRAM_MESSAGE_PAUSED, 0u);
    clear_message_cursor(g);
    uint8_t index = index_6;
    uint8_t index_2 = 0u;
    uint8_t index_3 = 0u;
    uint8_t index_4 = 0u;
    uint8_t index_5 = 0u;
    uint8_t message_running = 0u;
    uint8_t value = 0u;
    for (;;) {
        g->y = index;
        read_message_byte(g);
        uint16_t second_2 = g->y;
        if (((uint8_t)g->a & 0x80u) != 0u) {
            if (((uint8_t)g->a & 0x40u) == 0u) {
                break;
            }
            set_ram8(g, WRAM_MESSAGE_RUNNING + 14u, (((uint8_t)g->a & 0x0Fu) << 2) & 0x1Cu);
            set_ram8(g, WRAM_MESSAGE_RUNNING + 14u, ram8(g, WRAM_MESSAGE_RUNNING + 14u) | ((ram8(g, WRAM_MESSAGE_FLAGS) & 0x40u) >> 1));
            index = (uint8_t)g->y;
            continue;
        }
        set_ram8(g, WRAM_TILEMAP_QUEUE + 4u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), (uint8_t)g->a);
        set_ram8(g, WRAM_TILEMAP_QUEUE + 5u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), ram8(g, WRAM_MESSAGE_RUNNING + 14u));
        set_ram8(g, WRAM_TILEMAP_QUEUE + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x80u);
        set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), (((ram16(g, WRAM_MESSAGE_RUNNING + 10u) + ram16(g, WRAM_MESSAGE_RUNNING + 12u)) + 0x0020u) & 0x07FFu) | 0x0800u);
        add_ram16(g, WRAM_MESSAGE_RUNNING + 12u, 1);
        set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 2u);
        add_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, 6);
        if (ram8(g, WRAM_MESSAGE_PRINT_LATER) != 0u && ram8(g, 0x05FEu + ram8(g, WRAM_TILEMAP_QUEUE_SIZE)) != 0x20u) {
            set_ram8(g, WRAM_TILEMAP_QUEUE + 4u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x2Bu);
            set_ram8(g, WRAM_TILEMAP_QUEUE + 5u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), ram8(g, WRAM_MESSAGE_RUNNING + 14u));
            set_ram8(g, WRAM_TILEMAP_QUEUE + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x80u);
            set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), (((ram16(g, WRAM_MESSAGE_RUNNING + 10u) + ram16(g, WRAM_MESSAGE_RUNNING + 12u)) + 0x0020u) & 0x07FFu) | 0x0800u);
            set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 2u);
            add_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, 6);
        }
        if ((ram8(g, WRAM_MESSAGE_LETTER_TIMER) & 0x80u) == 0u) {
            add_ram8(g, WRAM_MESSAGE_LETTER_TIMER, -1);
            if (ram8(g, WRAM_MESSAGE_LETTER_TIMER) != 0u) {
                index = (uint8_t)g->y;
                continue;
            }
        }
        if (ram8(g, WRAM_MESSAGE_RUNNING + 15u) == 0u) {
            index_4 = (uint8_t)g->y;
        } else {
            if (ram8(g, WRAM_MESSAGE_RUNNING + 15u) == 1u) {
                index_2 = (uint8_t)g->y;
            } else if (ram8(g, WRAM_ENDING_STARTED) != 0u) {
                index_2 = (uint8_t)g->y;
            } else {
                if (ram8(g, WRAM_MESSAGE_PRINT_LATER) == 0u) {
                    value = 0x1Eu;
                } else {
                    random(g);
                    value = ((uint8_t)g->a & 3u) + 1u;
                }
                set_a8(g, value);
                sound_queue(g);
                index_2 = second_2;
            }
            message_running = ram8(g, WRAM_MESSAGE_RUNNING + 15u);
            check_message_button(g);
            if (g->z) {
                index_3 = message_running;
            } else {
                index_3 = 1u;
            }
            set_a8(g, index_3);
            task_wait(g);
            index_4 = index_2;
        }
        if ((ram8(g, WRAM_PLAYER_PAD_HELD + 1u) & 0x10u) == 0u) {
            index_5 = ram8(g, WRAM_MESSAGE_SPEED);
        } else {
            index_5 = 8u;
        }
        set_ram8(g, WRAM_MESSAGE_LETTER_TIMER, index_5);
        index = index_4;
    }
    switch ((uint8_t)(((uint8_t)g->a & 0x0Fu) << 1)) {
    case 0u: message_new_line(g); break;
    case 2u: message_wait_button(g); break;
    case 4u: message_end(g); break;
    case 6u: message_indent(g); break;
    case 8u: message_marked_letter_49(g); break;
    case 0x0Au: message_marked_letter_47(g); break;
    case 0x0Cu: message_scroll(g); break;
    case 0x0Eu: message_pause(g); break;
    case 0x10u: message_set_letter_wait(g); break;
    case 0x12u: message_set_position(g); break;
    case 0x14u: message_next_cue(g); break;
    case 0x16u: message_set_cue(g); break;
    case 0x18u: message_plain_letter(g); break;
    default: break;
    }
}

ROUTINE(message_end) {
    set_ram8(g, WRAM_MESSAGE_RUNNING, 0u);
    set_ram8(g, WRAM_MESSAGE_CUE, 0u);
    set_ram8(g, WRAM_MESSAGE_PAUSED, 1u);
    set_ram8(g, WRAM_MESSAGE_FLAGS, 0u);
    task_end(g);
}

ROUTINE(message_indent) {
    read_message_byte(g);
    set_ram16(g, WRAM_MESSAGE_RUNNING + 12u, (uint8_t)g->a + ram16(g, WRAM_MESSAGE_RUNNING + 12u));
    uint8_t index = (uint8_t)g->y;
    uint8_t index_2 = 0u;
    uint8_t index_3 = 0u;
    uint8_t index_4 = 0u;
    uint8_t index_5 = 0u;
    uint8_t message_running = 0u;
    uint8_t value = 0u;
    for (;;) {
        g->y = index;
        read_message_byte(g);
        uint16_t second = g->y;
        if (((uint8_t)g->a & 0x80u) != 0u) {
            if (((uint8_t)g->a & 0x40u) == 0u) {
                break;
            }
            set_ram8(g, WRAM_MESSAGE_RUNNING + 14u, (((uint8_t)g->a & 0x0Fu) << 2) & 0x1Cu);
            set_ram8(g, WRAM_MESSAGE_RUNNING + 14u, ram8(g, WRAM_MESSAGE_RUNNING + 14u) | ((ram8(g, WRAM_MESSAGE_FLAGS) & 0x40u) >> 1));
            index = (uint8_t)g->y;
            continue;
        }
        set_ram8(g, WRAM_TILEMAP_QUEUE + 4u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), (uint8_t)g->a);
        set_ram8(g, WRAM_TILEMAP_QUEUE + 5u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), ram8(g, WRAM_MESSAGE_RUNNING + 14u));
        set_ram8(g, WRAM_TILEMAP_QUEUE + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x80u);
        set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), (((ram16(g, WRAM_MESSAGE_RUNNING + 10u) + ram16(g, WRAM_MESSAGE_RUNNING + 12u)) + 0x0020u) & 0x07FFu) | 0x0800u);
        add_ram16(g, WRAM_MESSAGE_RUNNING + 12u, 1);
        set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 2u);
        add_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, 6);
        if (ram8(g, WRAM_MESSAGE_PRINT_LATER) != 0u && ram8(g, 0x05FEu + ram8(g, WRAM_TILEMAP_QUEUE_SIZE)) != 0x20u) {
            set_ram8(g, WRAM_TILEMAP_QUEUE + 4u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x2Bu);
            set_ram8(g, WRAM_TILEMAP_QUEUE + 5u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), ram8(g, WRAM_MESSAGE_RUNNING + 14u));
            set_ram8(g, WRAM_TILEMAP_QUEUE + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x80u);
            set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), (((ram16(g, WRAM_MESSAGE_RUNNING + 10u) + ram16(g, WRAM_MESSAGE_RUNNING + 12u)) + 0x0020u) & 0x07FFu) | 0x0800u);
            set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 2u);
            add_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, 6);
        }
        if ((ram8(g, WRAM_MESSAGE_LETTER_TIMER) & 0x80u) == 0u) {
            add_ram8(g, WRAM_MESSAGE_LETTER_TIMER, -1);
            if (ram8(g, WRAM_MESSAGE_LETTER_TIMER) != 0u) {
                index = (uint8_t)g->y;
                continue;
            }
        }
        if (ram8(g, WRAM_MESSAGE_RUNNING + 15u) == 0u) {
            index_4 = (uint8_t)g->y;
        } else {
            if (ram8(g, WRAM_MESSAGE_RUNNING + 15u) == 1u) {
                index_2 = (uint8_t)g->y;
            } else if (ram8(g, WRAM_ENDING_STARTED) != 0u) {
                index_2 = (uint8_t)g->y;
            } else {
                if (ram8(g, WRAM_MESSAGE_PRINT_LATER) == 0u) {
                    value = 0x1Eu;
                } else {
                    random(g);
                    value = ((uint8_t)g->a & 3u) + 1u;
                }
                set_a8(g, value);
                sound_queue(g);
                index_2 = second;
            }
            message_running = ram8(g, WRAM_MESSAGE_RUNNING + 15u);
            check_message_button(g);
            if (g->z) {
                index_3 = message_running;
            } else {
                index_3 = 1u;
            }
            set_a8(g, index_3);
            task_wait(g);
            index_4 = index_2;
        }
        if ((ram8(g, WRAM_PLAYER_PAD_HELD + 1u) & 0x10u) == 0u) {
            index_5 = ram8(g, WRAM_MESSAGE_SPEED);
        } else {
            index_5 = 8u;
        }
        set_ram8(g, WRAM_MESSAGE_LETTER_TIMER, index_5);
        index = index_4;
    }
    switch ((uint8_t)(((uint8_t)g->a & 0x0Fu) << 1)) {
    case 0u: message_new_line(g); break;
    case 2u: message_wait_button(g); break;
    case 4u: message_end(g); break;
    case 6u: message_indent(g); break;
    case 8u: message_marked_letter_49(g); break;
    case 0x0Au: message_marked_letter_47(g); break;
    case 0x0Cu: message_scroll(g); break;
    case 0x0Eu: message_pause(g); break;
    case 0x10u: message_set_letter_wait(g); break;
    case 0x12u: message_set_position(g); break;
    case 0x14u: message_next_cue(g); break;
    case 0x16u: message_set_cue(g); break;
    case 0x18u: message_plain_letter(g); break;
    default: break;
    }
}

ROUTINE(message_marked_letter_49) {
    set_ram8(g, 0u, 0x49u);
    uint8_t tilemap_queue_size = ram8(g, WRAM_TILEMAP_QUEUE_SIZE);
    set_ram8(g, WRAM_TILEMAP_QUEUE + tilemap_queue_size, 0x81u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 6u + tilemap_queue_size, 0x81u);
    set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + tilemap_queue_size, ((ram16(g, WRAM_MESSAGE_RUNNING + 10u) + ram16(g, WRAM_MESSAGE_RUNNING + 12u)) & 0x07FFu) | 0x0800u);
    set_ram16(g, WRAM_TILEMAP_QUEUE + 7u + tilemap_queue_size, ((ram16(g, WRAM_TILEMAP_QUEUE + 1u + tilemap_queue_size) + 0x0020u) & 0x07FFu) | 0x0800u);
    add_ram16(g, WRAM_MESSAGE_RUNNING + 12u, 1);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + tilemap_queue_size, 2u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 9u + tilemap_queue_size, 2u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 4u + tilemap_queue_size, ram8(g, 0u));
    set_ram8(g, WRAM_TILEMAP_QUEUE + 5u + tilemap_queue_size, ram8(g, WRAM_MESSAGE_RUNNING + 14u));
    read_message_byte(g);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 10u + tilemap_queue_size, (uint8_t)g->a);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 11u + tilemap_queue_size, ram8(g, WRAM_MESSAGE_RUNNING + 14u));
    set_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, tilemap_queue_size + 0x0Cu);
    uint8_t index = (uint8_t)g->y;
    uint8_t index_2 = 0u;
    uint8_t index_3 = 0u;
    uint8_t index_4 = 0u;
    uint8_t index_5 = 0u;
    uint8_t message_running = 0u;
    uint8_t value = 0u;
    for (;;) {
        g->y = index;
        read_message_byte(g);
        uint16_t second = g->y;
        if (((uint8_t)g->a & 0x80u) != 0u) {
            if (((uint8_t)g->a & 0x40u) == 0u) {
                break;
            }
            set_ram8(g, WRAM_MESSAGE_RUNNING + 14u, (((uint8_t)g->a & 0x0Fu) << 2) & 0x1Cu);
            set_ram8(g, WRAM_MESSAGE_RUNNING + 14u, ram8(g, WRAM_MESSAGE_RUNNING + 14u) | ((ram8(g, WRAM_MESSAGE_FLAGS) & 0x40u) >> 1));
            index = (uint8_t)g->y;
            continue;
        }
        set_ram8(g, WRAM_TILEMAP_QUEUE + 4u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), (uint8_t)g->a);
        set_ram8(g, WRAM_TILEMAP_QUEUE + 5u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), ram8(g, WRAM_MESSAGE_RUNNING + 14u));
        set_ram8(g, WRAM_TILEMAP_QUEUE + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x80u);
        set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), (((ram16(g, WRAM_MESSAGE_RUNNING + 10u) + ram16(g, WRAM_MESSAGE_RUNNING + 12u)) + 0x0020u) & 0x07FFu) | 0x0800u);
        add_ram16(g, WRAM_MESSAGE_RUNNING + 12u, 1);
        set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 2u);
        add_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, 6);
        if (ram8(g, WRAM_MESSAGE_PRINT_LATER) != 0u && ram8(g, 0x05FEu + ram8(g, WRAM_TILEMAP_QUEUE_SIZE)) != 0x20u) {
            set_ram8(g, WRAM_TILEMAP_QUEUE + 4u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x2Bu);
            set_ram8(g, WRAM_TILEMAP_QUEUE + 5u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), ram8(g, WRAM_MESSAGE_RUNNING + 14u));
            set_ram8(g, WRAM_TILEMAP_QUEUE + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x80u);
            set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), (((ram16(g, WRAM_MESSAGE_RUNNING + 10u) + ram16(g, WRAM_MESSAGE_RUNNING + 12u)) + 0x0020u) & 0x07FFu) | 0x0800u);
            set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 2u);
            add_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, 6);
        }
        if ((ram8(g, WRAM_MESSAGE_LETTER_TIMER) & 0x80u) == 0u) {
            add_ram8(g, WRAM_MESSAGE_LETTER_TIMER, -1);
            if (ram8(g, WRAM_MESSAGE_LETTER_TIMER) != 0u) {
                index = (uint8_t)g->y;
                continue;
            }
        }
        if (ram8(g, WRAM_MESSAGE_RUNNING + 15u) == 0u) {
            index_4 = (uint8_t)g->y;
        } else {
            if (ram8(g, WRAM_MESSAGE_RUNNING + 15u) == 1u) {
                index_2 = (uint8_t)g->y;
            } else if (ram8(g, WRAM_ENDING_STARTED) != 0u) {
                index_2 = (uint8_t)g->y;
            } else {
                if (ram8(g, WRAM_MESSAGE_PRINT_LATER) == 0u) {
                    value = 0x1Eu;
                } else {
                    random(g);
                    value = ((uint8_t)g->a & 3u) + 1u;
                }
                set_a8(g, value);
                sound_queue(g);
                index_2 = second;
            }
            message_running = ram8(g, WRAM_MESSAGE_RUNNING + 15u);
            check_message_button(g);
            if (g->z) {
                index_3 = message_running;
            } else {
                index_3 = 1u;
            }
            set_a8(g, index_3);
            task_wait(g);
            index_4 = index_2;
        }
        if ((ram8(g, WRAM_PLAYER_PAD_HELD + 1u) & 0x10u) == 0u) {
            index_5 = ram8(g, WRAM_MESSAGE_SPEED);
        } else {
            index_5 = 8u;
        }
        set_ram8(g, WRAM_MESSAGE_LETTER_TIMER, index_5);
        index = index_4;
    }
    switch ((uint8_t)(((uint8_t)g->a & 0x0Fu) << 1)) {
    case 0u: message_new_line(g); break;
    case 2u: message_wait_button(g); break;
    case 4u: message_end(g); break;
    case 6u: message_indent(g); break;
    case 8u: message_marked_letter_49(g); break;
    case 0x0Au: message_marked_letter_47(g); break;
    case 0x0Cu: message_scroll(g); break;
    case 0x0Eu: message_pause(g); break;
    case 0x10u: message_set_letter_wait(g); break;
    case 0x12u: message_set_position(g); break;
    case 0x14u: message_next_cue(g); break;
    case 0x16u: message_set_cue(g); break;
    case 0x18u: message_plain_letter(g); break;
    default: break;
    }
}

ROUTINE(message_marked_letter_47) {
    set_ram8(g, 0u, 0x47u);
    uint8_t tilemap_queue_size = ram8(g, WRAM_TILEMAP_QUEUE_SIZE);
    set_ram8(g, WRAM_TILEMAP_QUEUE + tilemap_queue_size, 0x81u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 6u + tilemap_queue_size, 0x81u);
    set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + tilemap_queue_size, ((ram16(g, WRAM_MESSAGE_RUNNING + 10u) + ram16(g, WRAM_MESSAGE_RUNNING + 12u)) & 0x07FFu) | 0x0800u);
    set_ram16(g, WRAM_TILEMAP_QUEUE + 7u + tilemap_queue_size, ((ram16(g, WRAM_TILEMAP_QUEUE + 1u + tilemap_queue_size) + 0x0020u) & 0x07FFu) | 0x0800u);
    add_ram16(g, WRAM_MESSAGE_RUNNING + 12u, 1);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + tilemap_queue_size, 2u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 9u + tilemap_queue_size, 2u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 4u + tilemap_queue_size, ram8(g, 0u));
    set_ram8(g, WRAM_TILEMAP_QUEUE + 5u + tilemap_queue_size, ram8(g, WRAM_MESSAGE_RUNNING + 14u));
    read_message_byte(g);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 10u + tilemap_queue_size, (uint8_t)g->a);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 11u + tilemap_queue_size, ram8(g, WRAM_MESSAGE_RUNNING + 14u));
    set_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, tilemap_queue_size + 0x0Cu);
    uint8_t index = (uint8_t)g->y;
    uint8_t index_2 = 0u;
    uint8_t index_3 = 0u;
    uint8_t index_4 = 0u;
    uint8_t index_5 = 0u;
    uint8_t message_running = 0u;
    uint8_t value = 0u;
    for (;;) {
        g->y = index;
        read_message_byte(g);
        uint16_t second = g->y;
        if (((uint8_t)g->a & 0x80u) != 0u) {
            if (((uint8_t)g->a & 0x40u) == 0u) {
                break;
            }
            set_ram8(g, WRAM_MESSAGE_RUNNING + 14u, (((uint8_t)g->a & 0x0Fu) << 2) & 0x1Cu);
            set_ram8(g, WRAM_MESSAGE_RUNNING + 14u, ram8(g, WRAM_MESSAGE_RUNNING + 14u) | ((ram8(g, WRAM_MESSAGE_FLAGS) & 0x40u) >> 1));
            index = (uint8_t)g->y;
            continue;
        }
        set_ram8(g, WRAM_TILEMAP_QUEUE + 4u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), (uint8_t)g->a);
        set_ram8(g, WRAM_TILEMAP_QUEUE + 5u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), ram8(g, WRAM_MESSAGE_RUNNING + 14u));
        set_ram8(g, WRAM_TILEMAP_QUEUE + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x80u);
        set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), (((ram16(g, WRAM_MESSAGE_RUNNING + 10u) + ram16(g, WRAM_MESSAGE_RUNNING + 12u)) + 0x0020u) & 0x07FFu) | 0x0800u);
        add_ram16(g, WRAM_MESSAGE_RUNNING + 12u, 1);
        set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 2u);
        add_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, 6);
        if (ram8(g, WRAM_MESSAGE_PRINT_LATER) != 0u && ram8(g, 0x05FEu + ram8(g, WRAM_TILEMAP_QUEUE_SIZE)) != 0x20u) {
            set_ram8(g, WRAM_TILEMAP_QUEUE + 4u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x2Bu);
            set_ram8(g, WRAM_TILEMAP_QUEUE + 5u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), ram8(g, WRAM_MESSAGE_RUNNING + 14u));
            set_ram8(g, WRAM_TILEMAP_QUEUE + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x80u);
            set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), (((ram16(g, WRAM_MESSAGE_RUNNING + 10u) + ram16(g, WRAM_MESSAGE_RUNNING + 12u)) + 0x0020u) & 0x07FFu) | 0x0800u);
            set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 2u);
            add_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, 6);
        }
        if ((ram8(g, WRAM_MESSAGE_LETTER_TIMER) & 0x80u) == 0u) {
            add_ram8(g, WRAM_MESSAGE_LETTER_TIMER, -1);
            if (ram8(g, WRAM_MESSAGE_LETTER_TIMER) != 0u) {
                index = (uint8_t)g->y;
                continue;
            }
        }
        if (ram8(g, WRAM_MESSAGE_RUNNING + 15u) == 0u) {
            index_4 = (uint8_t)g->y;
        } else {
            if (ram8(g, WRAM_MESSAGE_RUNNING + 15u) == 1u) {
                index_2 = (uint8_t)g->y;
            } else if (ram8(g, WRAM_ENDING_STARTED) != 0u) {
                index_2 = (uint8_t)g->y;
            } else {
                if (ram8(g, WRAM_MESSAGE_PRINT_LATER) == 0u) {
                    value = 0x1Eu;
                } else {
                    random(g);
                    value = ((uint8_t)g->a & 3u) + 1u;
                }
                set_a8(g, value);
                sound_queue(g);
                index_2 = second;
            }
            message_running = ram8(g, WRAM_MESSAGE_RUNNING + 15u);
            check_message_button(g);
            if (g->z) {
                index_3 = message_running;
            } else {
                index_3 = 1u;
            }
            set_a8(g, index_3);
            task_wait(g);
            index_4 = index_2;
        }
        if ((ram8(g, WRAM_PLAYER_PAD_HELD + 1u) & 0x10u) == 0u) {
            index_5 = ram8(g, WRAM_MESSAGE_SPEED);
        } else {
            index_5 = 8u;
        }
        set_ram8(g, WRAM_MESSAGE_LETTER_TIMER, index_5);
        index = index_4;
    }
    switch ((uint8_t)(((uint8_t)g->a & 0x0Fu) << 1)) {
    case 0u: message_new_line(g); break;
    case 2u: message_wait_button(g); break;
    case 4u: message_end(g); break;
    case 6u: message_indent(g); break;
    case 8u: message_marked_letter_49(g); break;
    case 0x0Au: message_marked_letter_47(g); break;
    case 0x0Cu: message_scroll(g); break;
    case 0x0Eu: message_pause(g); break;
    case 0x10u: message_set_letter_wait(g); break;
    case 0x12u: message_set_position(g); break;
    case 0x14u: message_next_cue(g); break;
    case 0x16u: message_set_cue(g); break;
    case 0x18u: message_plain_letter(g); break;
    default: break;
    }
}

ROUTINE(message_scroll) {
    add_ram8(g, WRAM_MESSAGE_PAUSED, 1);
    read_message_byte(g);
    set_ram8(g, WRAM_MESSAGE_LINES, (uint8_t)g->a);
    uint8_t index_6 = (uint8_t)g->y;
    uint8_t index_10 = 0u;
    uint8_t index_7 = 0u;
    uint8_t index_8 = 0u;
    for (;;) {
        if (ram8(g, WRAM_MESSAGE_SCROLL_SLOW) == 0u) {
            index_7 = index_6;
        } else {
            if ((ram8(g, WRAM_FRAME_COUNTER) & 7u) != 0u) {
                index_8 = index_6;
                task_yield(g);
                index_6 = index_8;
                continue;
            }
            index_7 = index_6;
        }
        set_ram16(g, WRAM_BG3_Y, ram8(g, WRAM_MESSAGE_SCROLL_SPEED) + ram16(g, WRAM_BG3_Y));
        set_ram16(g, 0u, ram16(g, WRAM_BG3_Y) & 0xFFF8u);
        if ((ram16(g, WRAM_MESSAGE_LAST_SCROLL) & 0xFFF8u) == ram16(g, 0u)) {
            index_8 = index_7;
            task_yield(g);
            index_6 = index_8;
            continue;
        }
        set_ram16(g, WRAM_MESSAGE_LAST_SCROLL, ram16(g, WRAM_BG3_Y));
        set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), ((((ram16(g, WRAM_BG3_Y) + 0x00E0u) & 0xFFF8u) << 2) & 0x07FFu) | 0x0800u);
        set_ram8(g, WRAM_TILEMAP_QUEUE + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x80u);
        set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x40u);
        set_ram16(g, 4u, 0x0020u);
        uint8_t index_9 = ram8(g, WRAM_TILEMAP_QUEUE_SIZE);
        index_10 = index_7;
        do {
            set_ram16(g, WRAM_TILEMAP_QUEUE + 4u + index_9, 0u);
            add_ram16(g, 4u, -1);
            index_9 = index_9 + 2u;
        } while (ram16(g, 4u) != 0u);
        add_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, 68);
        task_yield(g);
        add_ram8(g, WRAM_MESSAGE_LINES, -1);
        if (ram8(g, WRAM_MESSAGE_LINES) == 0u) {
            break;
        }
        index_6 = index_10;
    }
    set_ram8(g, WRAM_MESSAGE_PAUSED, 0u);
    if (ram8(g, WRAM_ENDING_STARTED) == 0u) {
        task_yield(g);
    }
    uint8_t index = index_10;
    uint8_t index_2 = 0u;
    uint8_t index_3 = 0u;
    uint8_t index_4 = 0u;
    uint8_t index_5 = 0u;
    uint8_t message_running = 0u;
    uint8_t value = 0u;
    for (;;) {
        g->y = index;
        read_message_byte(g);
        uint16_t second = g->y;
        if (((uint8_t)g->a & 0x80u) != 0u) {
            if (((uint8_t)g->a & 0x40u) == 0u) {
                break;
            }
            set_ram8(g, WRAM_MESSAGE_RUNNING + 14u, (((uint8_t)g->a & 0x0Fu) << 2) & 0x1Cu);
            set_ram8(g, WRAM_MESSAGE_RUNNING + 14u, ram8(g, WRAM_MESSAGE_RUNNING + 14u) | ((ram8(g, WRAM_MESSAGE_FLAGS) & 0x40u) >> 1));
            index = (uint8_t)g->y;
            continue;
        }
        set_ram8(g, WRAM_TILEMAP_QUEUE + 4u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), (uint8_t)g->a);
        set_ram8(g, WRAM_TILEMAP_QUEUE + 5u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), ram8(g, WRAM_MESSAGE_RUNNING + 14u));
        set_ram8(g, WRAM_TILEMAP_QUEUE + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x80u);
        set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), (((ram16(g, WRAM_MESSAGE_RUNNING + 10u) + ram16(g, WRAM_MESSAGE_RUNNING + 12u)) + 0x0020u) & 0x07FFu) | 0x0800u);
        add_ram16(g, WRAM_MESSAGE_RUNNING + 12u, 1);
        set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 2u);
        add_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, 6);
        if (ram8(g, WRAM_MESSAGE_PRINT_LATER) != 0u && ram8(g, 0x05FEu + ram8(g, WRAM_TILEMAP_QUEUE_SIZE)) != 0x20u) {
            set_ram8(g, WRAM_TILEMAP_QUEUE + 4u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x2Bu);
            set_ram8(g, WRAM_TILEMAP_QUEUE + 5u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), ram8(g, WRAM_MESSAGE_RUNNING + 14u));
            set_ram8(g, WRAM_TILEMAP_QUEUE + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x80u);
            set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), (((ram16(g, WRAM_MESSAGE_RUNNING + 10u) + ram16(g, WRAM_MESSAGE_RUNNING + 12u)) + 0x0020u) & 0x07FFu) | 0x0800u);
            set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 2u);
            add_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, 6);
        }
        if ((ram8(g, WRAM_MESSAGE_LETTER_TIMER) & 0x80u) == 0u) {
            add_ram8(g, WRAM_MESSAGE_LETTER_TIMER, -1);
            if (ram8(g, WRAM_MESSAGE_LETTER_TIMER) != 0u) {
                index = (uint8_t)g->y;
                continue;
            }
        }
        if (ram8(g, WRAM_MESSAGE_RUNNING + 15u) == 0u) {
            index_4 = (uint8_t)g->y;
        } else {
            if (ram8(g, WRAM_MESSAGE_RUNNING + 15u) == 1u) {
                index_2 = (uint8_t)g->y;
            } else if (ram8(g, WRAM_ENDING_STARTED) != 0u) {
                index_2 = (uint8_t)g->y;
            } else {
                if (ram8(g, WRAM_MESSAGE_PRINT_LATER) == 0u) {
                    value = 0x1Eu;
                } else {
                    random(g);
                    value = ((uint8_t)g->a & 3u) + 1u;
                }
                set_a8(g, value);
                sound_queue(g);
                index_2 = second;
            }
            message_running = ram8(g, WRAM_MESSAGE_RUNNING + 15u);
            check_message_button(g);
            if (g->z) {
                index_3 = message_running;
            } else {
                index_3 = 1u;
            }
            set_a8(g, index_3);
            task_wait(g);
            index_4 = index_2;
        }
        if ((ram8(g, WRAM_PLAYER_PAD_HELD + 1u) & 0x10u) == 0u) {
            index_5 = ram8(g, WRAM_MESSAGE_SPEED);
        } else {
            index_5 = 8u;
        }
        set_ram8(g, WRAM_MESSAGE_LETTER_TIMER, index_5);
        index = index_4;
    }
    switch ((uint8_t)(((uint8_t)g->a & 0x0Fu) << 1)) {
    case 0u: message_new_line(g); break;
    case 2u: message_wait_button(g); break;
    case 4u: message_end(g); break;
    case 6u: message_indent(g); break;
    case 8u: message_marked_letter_49(g); break;
    case 0x0Au: message_marked_letter_47(g); break;
    case 0x0Cu: message_scroll(g); break;
    case 0x0Eu: message_pause(g); break;
    case 0x10u: message_set_letter_wait(g); break;
    case 0x12u: message_set_position(g); break;
    case 0x14u: message_next_cue(g); break;
    case 0x16u: message_set_cue(g); break;
    case 0x18u: message_plain_letter(g); break;
    default: break;
    }
}

ROUTINE(message_pause) {
    add_ram8(g, WRAM_MESSAGE_PAUSED, 1);
    task_yield(g);
    check_message_button(g);
    uint8_t index_6 = 0u;
    if (g->z) {
        read_message_byte(g);
        uint16_t second = g->y;
        task_wait(g);
        index_6 = second;
    } else {
        read_message_byte(g);
        index_6 = (uint8_t)g->y;
    }
    set_ram8(g, WRAM_MESSAGE_PAUSED, 0u);
    set_ram8(g, WRAM_MESSAGE_LETTER_TIMER, ram8(g, WRAM_MESSAGE_SPEED));
    uint8_t index = index_6;
    uint8_t index_2 = 0u;
    uint8_t index_3 = 0u;
    uint8_t index_4 = 0u;
    uint8_t index_5 = 0u;
    uint8_t message_running = 0u;
    uint8_t value = 0u;
    for (;;) {
        g->y = index;
        read_message_byte(g);
        uint16_t second_2 = g->y;
        if (((uint8_t)g->a & 0x80u) != 0u) {
            if (((uint8_t)g->a & 0x40u) == 0u) {
                break;
            }
            set_ram8(g, WRAM_MESSAGE_RUNNING + 14u, (((uint8_t)g->a & 0x0Fu) << 2) & 0x1Cu);
            set_ram8(g, WRAM_MESSAGE_RUNNING + 14u, ram8(g, WRAM_MESSAGE_RUNNING + 14u) | ((ram8(g, WRAM_MESSAGE_FLAGS) & 0x40u) >> 1));
            index = (uint8_t)g->y;
            continue;
        }
        set_ram8(g, WRAM_TILEMAP_QUEUE + 4u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), (uint8_t)g->a);
        set_ram8(g, WRAM_TILEMAP_QUEUE + 5u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), ram8(g, WRAM_MESSAGE_RUNNING + 14u));
        set_ram8(g, WRAM_TILEMAP_QUEUE + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x80u);
        set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), (((ram16(g, WRAM_MESSAGE_RUNNING + 10u) + ram16(g, WRAM_MESSAGE_RUNNING + 12u)) + 0x0020u) & 0x07FFu) | 0x0800u);
        add_ram16(g, WRAM_MESSAGE_RUNNING + 12u, 1);
        set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 2u);
        add_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, 6);
        if (ram8(g, WRAM_MESSAGE_PRINT_LATER) != 0u && ram8(g, 0x05FEu + ram8(g, WRAM_TILEMAP_QUEUE_SIZE)) != 0x20u) {
            set_ram8(g, WRAM_TILEMAP_QUEUE + 4u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x2Bu);
            set_ram8(g, WRAM_TILEMAP_QUEUE + 5u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), ram8(g, WRAM_MESSAGE_RUNNING + 14u));
            set_ram8(g, WRAM_TILEMAP_QUEUE + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x80u);
            set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), (((ram16(g, WRAM_MESSAGE_RUNNING + 10u) + ram16(g, WRAM_MESSAGE_RUNNING + 12u)) + 0x0020u) & 0x07FFu) | 0x0800u);
            set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 2u);
            add_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, 6);
        }
        if ((ram8(g, WRAM_MESSAGE_LETTER_TIMER) & 0x80u) == 0u) {
            add_ram8(g, WRAM_MESSAGE_LETTER_TIMER, -1);
            if (ram8(g, WRAM_MESSAGE_LETTER_TIMER) != 0u) {
                index = (uint8_t)g->y;
                continue;
            }
        }
        if (ram8(g, WRAM_MESSAGE_RUNNING + 15u) == 0u) {
            index_4 = (uint8_t)g->y;
        } else {
            if (ram8(g, WRAM_MESSAGE_RUNNING + 15u) == 1u) {
                index_2 = (uint8_t)g->y;
            } else if (ram8(g, WRAM_ENDING_STARTED) != 0u) {
                index_2 = (uint8_t)g->y;
            } else {
                if (ram8(g, WRAM_MESSAGE_PRINT_LATER) == 0u) {
                    value = 0x1Eu;
                } else {
                    random(g);
                    value = ((uint8_t)g->a & 3u) + 1u;
                }
                set_a8(g, value);
                sound_queue(g);
                index_2 = second_2;
            }
            message_running = ram8(g, WRAM_MESSAGE_RUNNING + 15u);
            check_message_button(g);
            if (g->z) {
                index_3 = message_running;
            } else {
                index_3 = 1u;
            }
            set_a8(g, index_3);
            task_wait(g);
            index_4 = index_2;
        }
        if ((ram8(g, WRAM_PLAYER_PAD_HELD + 1u) & 0x10u) == 0u) {
            index_5 = ram8(g, WRAM_MESSAGE_SPEED);
        } else {
            index_5 = 8u;
        }
        set_ram8(g, WRAM_MESSAGE_LETTER_TIMER, index_5);
        index = index_4;
    }
    switch ((uint8_t)(((uint8_t)g->a & 0x0Fu) << 1)) {
    case 0u: message_new_line(g); break;
    case 2u: message_wait_button(g); break;
    case 4u: message_end(g); break;
    case 6u: message_indent(g); break;
    case 8u: message_marked_letter_49(g); break;
    case 0x0Au: message_marked_letter_47(g); break;
    case 0x0Cu: message_scroll(g); break;
    case 0x0Eu: message_pause(g); break;
    case 0x10u: message_set_letter_wait(g); break;
    case 0x12u: message_set_position(g); break;
    case 0x14u: message_next_cue(g); break;
    case 0x16u: message_set_cue(g); break;
    case 0x18u: message_plain_letter(g); break;
    default: break;
    }
}

ROUTINE(message_set_letter_wait) {
    read_message_byte(g);
    set_ram8(g, WRAM_MESSAGE_RUNNING + 15u, (uint8_t)g->a);
    uint8_t index = (uint8_t)g->y;
    uint8_t index_2 = 0u;
    uint8_t index_3 = 0u;
    uint8_t index_4 = 0u;
    uint8_t index_5 = 0u;
    uint8_t message_running = 0u;
    uint8_t value = 0u;
    for (;;) {
        g->y = index;
        read_message_byte(g);
        uint16_t second = g->y;
        if (((uint8_t)g->a & 0x80u) != 0u) {
            if (((uint8_t)g->a & 0x40u) == 0u) {
                break;
            }
            set_ram8(g, WRAM_MESSAGE_RUNNING + 14u, (((uint8_t)g->a & 0x0Fu) << 2) & 0x1Cu);
            set_ram8(g, WRAM_MESSAGE_RUNNING + 14u, ram8(g, WRAM_MESSAGE_RUNNING + 14u) | ((ram8(g, WRAM_MESSAGE_FLAGS) & 0x40u) >> 1));
            index = (uint8_t)g->y;
            continue;
        }
        set_ram8(g, WRAM_TILEMAP_QUEUE + 4u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), (uint8_t)g->a);
        set_ram8(g, WRAM_TILEMAP_QUEUE + 5u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), ram8(g, WRAM_MESSAGE_RUNNING + 14u));
        set_ram8(g, WRAM_TILEMAP_QUEUE + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x80u);
        set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), (((ram16(g, WRAM_MESSAGE_RUNNING + 10u) + ram16(g, WRAM_MESSAGE_RUNNING + 12u)) + 0x0020u) & 0x07FFu) | 0x0800u);
        add_ram16(g, WRAM_MESSAGE_RUNNING + 12u, 1);
        set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 2u);
        add_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, 6);
        if (ram8(g, WRAM_MESSAGE_PRINT_LATER) != 0u && ram8(g, 0x05FEu + ram8(g, WRAM_TILEMAP_QUEUE_SIZE)) != 0x20u) {
            set_ram8(g, WRAM_TILEMAP_QUEUE + 4u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x2Bu);
            set_ram8(g, WRAM_TILEMAP_QUEUE + 5u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), ram8(g, WRAM_MESSAGE_RUNNING + 14u));
            set_ram8(g, WRAM_TILEMAP_QUEUE + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x80u);
            set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), (((ram16(g, WRAM_MESSAGE_RUNNING + 10u) + ram16(g, WRAM_MESSAGE_RUNNING + 12u)) + 0x0020u) & 0x07FFu) | 0x0800u);
            set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 2u);
            add_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, 6);
        }
        if ((ram8(g, WRAM_MESSAGE_LETTER_TIMER) & 0x80u) == 0u) {
            add_ram8(g, WRAM_MESSAGE_LETTER_TIMER, -1);
            if (ram8(g, WRAM_MESSAGE_LETTER_TIMER) != 0u) {
                index = (uint8_t)g->y;
                continue;
            }
        }
        if (ram8(g, WRAM_MESSAGE_RUNNING + 15u) == 0u) {
            index_4 = (uint8_t)g->y;
        } else {
            if (ram8(g, WRAM_MESSAGE_RUNNING + 15u) == 1u) {
                index_2 = (uint8_t)g->y;
            } else if (ram8(g, WRAM_ENDING_STARTED) != 0u) {
                index_2 = (uint8_t)g->y;
            } else {
                if (ram8(g, WRAM_MESSAGE_PRINT_LATER) == 0u) {
                    value = 0x1Eu;
                } else {
                    random(g);
                    value = ((uint8_t)g->a & 3u) + 1u;
                }
                set_a8(g, value);
                sound_queue(g);
                index_2 = second;
            }
            message_running = ram8(g, WRAM_MESSAGE_RUNNING + 15u);
            check_message_button(g);
            if (g->z) {
                index_3 = message_running;
            } else {
                index_3 = 1u;
            }
            set_a8(g, index_3);
            task_wait(g);
            index_4 = index_2;
        }
        if ((ram8(g, WRAM_PLAYER_PAD_HELD + 1u) & 0x10u) == 0u) {
            index_5 = ram8(g, WRAM_MESSAGE_SPEED);
        } else {
            index_5 = 8u;
        }
        set_ram8(g, WRAM_MESSAGE_LETTER_TIMER, index_5);
        index = index_4;
    }
    switch ((uint8_t)(((uint8_t)g->a & 0x0Fu) << 1)) {
    case 0u: message_new_line(g); break;
    case 2u: message_wait_button(g); break;
    case 4u: message_end(g); break;
    case 6u: message_indent(g); break;
    case 8u: message_marked_letter_49(g); break;
    case 0x0Au: message_marked_letter_47(g); break;
    case 0x0Cu: message_scroll(g); break;
    case 0x0Eu: message_pause(g); break;
    case 0x10u: message_set_letter_wait(g); break;
    case 0x12u: message_set_position(g); break;
    case 0x14u: message_next_cue(g); break;
    case 0x16u: message_set_cue(g); break;
    case 0x18u: message_plain_letter(g); break;
    default: break;
    }
}

ROUTINE(message_set_position) {
    read_message_byte(g);
    set_ram8(g, WRAM_MESSAGE_RUNNING + 10u, (uint8_t)g->a);
    read_message_byte(g);
    set_ram8(g, WRAM_MESSAGE_RUNNING + 11u, (uint8_t)g->a);
    set_ram16(g, WRAM_MESSAGE_RUNNING + 10u, ((ram16(g, WRAM_BG3_Y) & 0x01F8u) << 2) + ram16(g, WRAM_MESSAGE_RUNNING + 10u));
    set_ram16(g, WRAM_MESSAGE_RUNNING + 12u, 0u);
    uint8_t index = (uint8_t)g->y;
    uint8_t index_2 = 0u;
    uint8_t index_3 = 0u;
    uint8_t index_4 = 0u;
    uint8_t index_5 = 0u;
    uint8_t message_running = 0u;
    uint8_t value = 0u;
    for (;;) {
        g->y = index;
        read_message_byte(g);
        uint16_t second = g->y;
        if (((uint8_t)g->a & 0x80u) != 0u) {
            if (((uint8_t)g->a & 0x40u) == 0u) {
                break;
            }
            set_ram8(g, WRAM_MESSAGE_RUNNING + 14u, (((uint8_t)g->a & 0x0Fu) << 2) & 0x1Cu);
            set_ram8(g, WRAM_MESSAGE_RUNNING + 14u, ram8(g, WRAM_MESSAGE_RUNNING + 14u) | ((ram8(g, WRAM_MESSAGE_FLAGS) & 0x40u) >> 1));
            index = (uint8_t)g->y;
            continue;
        }
        set_ram8(g, WRAM_TILEMAP_QUEUE + 4u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), (uint8_t)g->a);
        set_ram8(g, WRAM_TILEMAP_QUEUE + 5u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), ram8(g, WRAM_MESSAGE_RUNNING + 14u));
        set_ram8(g, WRAM_TILEMAP_QUEUE + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x80u);
        set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), (((ram16(g, WRAM_MESSAGE_RUNNING + 10u) + ram16(g, WRAM_MESSAGE_RUNNING + 12u)) + 0x0020u) & 0x07FFu) | 0x0800u);
        add_ram16(g, WRAM_MESSAGE_RUNNING + 12u, 1);
        set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 2u);
        add_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, 6);
        if (ram8(g, WRAM_MESSAGE_PRINT_LATER) != 0u && ram8(g, 0x05FEu + ram8(g, WRAM_TILEMAP_QUEUE_SIZE)) != 0x20u) {
            set_ram8(g, WRAM_TILEMAP_QUEUE + 4u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x2Bu);
            set_ram8(g, WRAM_TILEMAP_QUEUE + 5u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), ram8(g, WRAM_MESSAGE_RUNNING + 14u));
            set_ram8(g, WRAM_TILEMAP_QUEUE + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x80u);
            set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), (((ram16(g, WRAM_MESSAGE_RUNNING + 10u) + ram16(g, WRAM_MESSAGE_RUNNING + 12u)) + 0x0020u) & 0x07FFu) | 0x0800u);
            set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 2u);
            add_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, 6);
        }
        if ((ram8(g, WRAM_MESSAGE_LETTER_TIMER) & 0x80u) == 0u) {
            add_ram8(g, WRAM_MESSAGE_LETTER_TIMER, -1);
            if (ram8(g, WRAM_MESSAGE_LETTER_TIMER) != 0u) {
                index = (uint8_t)g->y;
                continue;
            }
        }
        if (ram8(g, WRAM_MESSAGE_RUNNING + 15u) == 0u) {
            index_4 = (uint8_t)g->y;
        } else {
            if (ram8(g, WRAM_MESSAGE_RUNNING + 15u) == 1u) {
                index_2 = (uint8_t)g->y;
            } else if (ram8(g, WRAM_ENDING_STARTED) != 0u) {
                index_2 = (uint8_t)g->y;
            } else {
                if (ram8(g, WRAM_MESSAGE_PRINT_LATER) == 0u) {
                    value = 0x1Eu;
                } else {
                    random(g);
                    value = ((uint8_t)g->a & 3u) + 1u;
                }
                set_a8(g, value);
                sound_queue(g);
                index_2 = second;
            }
            message_running = ram8(g, WRAM_MESSAGE_RUNNING + 15u);
            check_message_button(g);
            if (g->z) {
                index_3 = message_running;
            } else {
                index_3 = 1u;
            }
            set_a8(g, index_3);
            task_wait(g);
            index_4 = index_2;
        }
        if ((ram8(g, WRAM_PLAYER_PAD_HELD + 1u) & 0x10u) == 0u) {
            index_5 = ram8(g, WRAM_MESSAGE_SPEED);
        } else {
            index_5 = 8u;
        }
        set_ram8(g, WRAM_MESSAGE_LETTER_TIMER, index_5);
        index = index_4;
    }
    switch ((uint8_t)(((uint8_t)g->a & 0x0Fu) << 1)) {
    case 0u: message_new_line(g); break;
    case 2u: message_wait_button(g); break;
    case 4u: message_end(g); break;
    case 6u: message_indent(g); break;
    case 8u: message_marked_letter_49(g); break;
    case 0x0Au: message_marked_letter_47(g); break;
    case 0x0Cu: message_scroll(g); break;
    case 0x0Eu: message_pause(g); break;
    case 0x10u: message_set_letter_wait(g); break;
    case 0x12u: message_set_position(g); break;
    case 0x14u: message_next_cue(g); break;
    case 0x16u: message_set_cue(g); break;
    case 0x18u: message_plain_letter(g); break;
    default: break;
    }
}

ROUTINE(message_next_cue) {
    uint16_t second = g->y;
    add_ram8(g, WRAM_MESSAGE_CUE, 1);
    task_yield(g);
    uint8_t index = second;
    uint8_t index_2 = 0u;
    uint8_t index_3 = 0u;
    uint8_t index_4 = 0u;
    uint8_t index_5 = 0u;
    uint8_t message_running = 0u;
    uint8_t value = 0u;
    for (;;) {
        g->y = index;
        read_message_byte(g);
        uint16_t second_2 = g->y;
        if (((uint8_t)g->a & 0x80u) != 0u) {
            if (((uint8_t)g->a & 0x40u) == 0u) {
                break;
            }
            set_ram8(g, WRAM_MESSAGE_RUNNING + 14u, (((uint8_t)g->a & 0x0Fu) << 2) & 0x1Cu);
            set_ram8(g, WRAM_MESSAGE_RUNNING + 14u, ram8(g, WRAM_MESSAGE_RUNNING + 14u) | ((ram8(g, WRAM_MESSAGE_FLAGS) & 0x40u) >> 1));
            index = (uint8_t)g->y;
            continue;
        }
        set_ram8(g, WRAM_TILEMAP_QUEUE + 4u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), (uint8_t)g->a);
        set_ram8(g, WRAM_TILEMAP_QUEUE + 5u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), ram8(g, WRAM_MESSAGE_RUNNING + 14u));
        set_ram8(g, WRAM_TILEMAP_QUEUE + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x80u);
        set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), (((ram16(g, WRAM_MESSAGE_RUNNING + 10u) + ram16(g, WRAM_MESSAGE_RUNNING + 12u)) + 0x0020u) & 0x07FFu) | 0x0800u);
        add_ram16(g, WRAM_MESSAGE_RUNNING + 12u, 1);
        set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 2u);
        add_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, 6);
        if (ram8(g, WRAM_MESSAGE_PRINT_LATER) != 0u && ram8(g, 0x05FEu + ram8(g, WRAM_TILEMAP_QUEUE_SIZE)) != 0x20u) {
            set_ram8(g, WRAM_TILEMAP_QUEUE + 4u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x2Bu);
            set_ram8(g, WRAM_TILEMAP_QUEUE + 5u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), ram8(g, WRAM_MESSAGE_RUNNING + 14u));
            set_ram8(g, WRAM_TILEMAP_QUEUE + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x80u);
            set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), (((ram16(g, WRAM_MESSAGE_RUNNING + 10u) + ram16(g, WRAM_MESSAGE_RUNNING + 12u)) + 0x0020u) & 0x07FFu) | 0x0800u);
            set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 2u);
            add_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, 6);
        }
        if ((ram8(g, WRAM_MESSAGE_LETTER_TIMER) & 0x80u) == 0u) {
            add_ram8(g, WRAM_MESSAGE_LETTER_TIMER, -1);
            if (ram8(g, WRAM_MESSAGE_LETTER_TIMER) != 0u) {
                index = (uint8_t)g->y;
                continue;
            }
        }
        if (ram8(g, WRAM_MESSAGE_RUNNING + 15u) == 0u) {
            index_4 = (uint8_t)g->y;
        } else {
            if (ram8(g, WRAM_MESSAGE_RUNNING + 15u) == 1u) {
                index_2 = (uint8_t)g->y;
            } else if (ram8(g, WRAM_ENDING_STARTED) != 0u) {
                index_2 = (uint8_t)g->y;
            } else {
                if (ram8(g, WRAM_MESSAGE_PRINT_LATER) == 0u) {
                    value = 0x1Eu;
                } else {
                    random(g);
                    value = ((uint8_t)g->a & 3u) + 1u;
                }
                set_a8(g, value);
                sound_queue(g);
                index_2 = second_2;
            }
            message_running = ram8(g, WRAM_MESSAGE_RUNNING + 15u);
            check_message_button(g);
            if (g->z) {
                index_3 = message_running;
            } else {
                index_3 = 1u;
            }
            set_a8(g, index_3);
            task_wait(g);
            index_4 = index_2;
        }
        if ((ram8(g, WRAM_PLAYER_PAD_HELD + 1u) & 0x10u) == 0u) {
            index_5 = ram8(g, WRAM_MESSAGE_SPEED);
        } else {
            index_5 = 8u;
        }
        set_ram8(g, WRAM_MESSAGE_LETTER_TIMER, index_5);
        index = index_4;
    }
    switch ((uint8_t)(((uint8_t)g->a & 0x0Fu) << 1)) {
    case 0u: message_new_line(g); break;
    case 2u: message_wait_button(g); break;
    case 4u: message_end(g); break;
    case 6u: message_indent(g); break;
    case 8u: message_marked_letter_49(g); break;
    case 0x0Au: message_marked_letter_47(g); break;
    case 0x0Cu: message_scroll(g); break;
    case 0x0Eu: message_pause(g); break;
    case 0x10u: message_set_letter_wait(g); break;
    case 0x12u: message_set_position(g); break;
    case 0x14u: message_next_cue(g); break;
    case 0x16u: message_set_cue(g); break;
    case 0x18u: message_plain_letter(g); break;
    default: break;
    }
}

ROUTINE(message_set_cue) {
    read_message_byte(g);
    uint16_t second = g->y;
    set_ram8(g, WRAM_MESSAGE_CUE, (uint8_t)g->a);
    task_yield(g);
    uint8_t index = second;
    uint8_t index_2 = 0u;
    uint8_t index_3 = 0u;
    uint8_t index_4 = 0u;
    uint8_t index_5 = 0u;
    uint8_t message_running = 0u;
    uint8_t value = 0u;
    for (;;) {
        g->y = index;
        read_message_byte(g);
        uint16_t second_2 = g->y;
        if (((uint8_t)g->a & 0x80u) != 0u) {
            if (((uint8_t)g->a & 0x40u) == 0u) {
                break;
            }
            set_ram8(g, WRAM_MESSAGE_RUNNING + 14u, (((uint8_t)g->a & 0x0Fu) << 2) & 0x1Cu);
            set_ram8(g, WRAM_MESSAGE_RUNNING + 14u, ram8(g, WRAM_MESSAGE_RUNNING + 14u) | ((ram8(g, WRAM_MESSAGE_FLAGS) & 0x40u) >> 1));
            index = (uint8_t)g->y;
            continue;
        }
        set_ram8(g, WRAM_TILEMAP_QUEUE + 4u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), (uint8_t)g->a);
        set_ram8(g, WRAM_TILEMAP_QUEUE + 5u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), ram8(g, WRAM_MESSAGE_RUNNING + 14u));
        set_ram8(g, WRAM_TILEMAP_QUEUE + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x80u);
        set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), (((ram16(g, WRAM_MESSAGE_RUNNING + 10u) + ram16(g, WRAM_MESSAGE_RUNNING + 12u)) + 0x0020u) & 0x07FFu) | 0x0800u);
        add_ram16(g, WRAM_MESSAGE_RUNNING + 12u, 1);
        set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 2u);
        add_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, 6);
        if (ram8(g, WRAM_MESSAGE_PRINT_LATER) != 0u && ram8(g, 0x05FEu + ram8(g, WRAM_TILEMAP_QUEUE_SIZE)) != 0x20u) {
            set_ram8(g, WRAM_TILEMAP_QUEUE + 4u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x2Bu);
            set_ram8(g, WRAM_TILEMAP_QUEUE + 5u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), ram8(g, WRAM_MESSAGE_RUNNING + 14u));
            set_ram8(g, WRAM_TILEMAP_QUEUE + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x80u);
            set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), (((ram16(g, WRAM_MESSAGE_RUNNING + 10u) + ram16(g, WRAM_MESSAGE_RUNNING + 12u)) + 0x0020u) & 0x07FFu) | 0x0800u);
            set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 2u);
            add_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, 6);
        }
        if ((ram8(g, WRAM_MESSAGE_LETTER_TIMER) & 0x80u) == 0u) {
            add_ram8(g, WRAM_MESSAGE_LETTER_TIMER, -1);
            if (ram8(g, WRAM_MESSAGE_LETTER_TIMER) != 0u) {
                index = (uint8_t)g->y;
                continue;
            }
        }
        if (ram8(g, WRAM_MESSAGE_RUNNING + 15u) == 0u) {
            index_4 = (uint8_t)g->y;
        } else {
            if (ram8(g, WRAM_MESSAGE_RUNNING + 15u) == 1u) {
                index_2 = (uint8_t)g->y;
            } else if (ram8(g, WRAM_ENDING_STARTED) != 0u) {
                index_2 = (uint8_t)g->y;
            } else {
                if (ram8(g, WRAM_MESSAGE_PRINT_LATER) == 0u) {
                    value = 0x1Eu;
                } else {
                    random(g);
                    value = ((uint8_t)g->a & 3u) + 1u;
                }
                set_a8(g, value);
                sound_queue(g);
                index_2 = second_2;
            }
            message_running = ram8(g, WRAM_MESSAGE_RUNNING + 15u);
            check_message_button(g);
            if (g->z) {
                index_3 = message_running;
            } else {
                index_3 = 1u;
            }
            set_a8(g, index_3);
            task_wait(g);
            index_4 = index_2;
        }
        if ((ram8(g, WRAM_PLAYER_PAD_HELD + 1u) & 0x10u) == 0u) {
            index_5 = ram8(g, WRAM_MESSAGE_SPEED);
        } else {
            index_5 = 8u;
        }
        set_ram8(g, WRAM_MESSAGE_LETTER_TIMER, index_5);
        index = index_4;
    }
    switch ((uint8_t)(((uint8_t)g->a & 0x0Fu) << 1)) {
    case 0u: message_new_line(g); break;
    case 2u: message_wait_button(g); break;
    case 4u: message_end(g); break;
    case 6u: message_indent(g); break;
    case 8u: message_marked_letter_49(g); break;
    case 0x0Au: message_marked_letter_47(g); break;
    case 0x0Cu: message_scroll(g); break;
    case 0x0Eu: message_pause(g); break;
    case 0x10u: message_set_letter_wait(g); break;
    case 0x12u: message_set_position(g); break;
    case 0x14u: message_next_cue(g); break;
    case 0x16u: message_set_cue(g); break;
    case 0x18u: message_plain_letter(g); break;
    default: break;
    }
}

ROUTINE(message_plain_letter) {
    read_message_byte(g);
    uint8_t value = (uint8_t)g->a;
    uint8_t index_2 = (uint8_t)g->y;
    uint8_t index = 0u;
    uint8_t index_3 = 0u;
    uint8_t index_4 = 0u;
    bool leaving = false;
    uint8_t message_running = 0u;
    uint8_t value_2 = 0u;
    for (;;) {
        set_ram8(g, WRAM_TILEMAP_QUEUE + 4u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), value);
        set_ram8(g, WRAM_TILEMAP_QUEUE + 5u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), ram8(g, WRAM_MESSAGE_RUNNING + 14u));
        set_ram8(g, WRAM_TILEMAP_QUEUE + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x80u);
        set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), (((ram16(g, WRAM_MESSAGE_RUNNING + 10u) + ram16(g, WRAM_MESSAGE_RUNNING + 12u)) + 0x0020u) & 0x07FFu) | 0x0800u);
        add_ram16(g, WRAM_MESSAGE_RUNNING + 12u, 1);
        set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 2u);
        add_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, 6);
        if (ram8(g, WRAM_MESSAGE_PRINT_LATER) != 0u && ram8(g, 0x05FEu + ram8(g, WRAM_TILEMAP_QUEUE_SIZE)) != 0x20u) {
            set_ram8(g, WRAM_TILEMAP_QUEUE + 4u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x2Bu);
            set_ram8(g, WRAM_TILEMAP_QUEUE + 5u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), ram8(g, WRAM_MESSAGE_RUNNING + 14u));
            set_ram8(g, WRAM_TILEMAP_QUEUE + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x80u);
            set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), (((ram16(g, WRAM_MESSAGE_RUNNING + 10u) + ram16(g, WRAM_MESSAGE_RUNNING + 12u)) + 0x0020u) & 0x07FFu) | 0x0800u);
            set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 2u);
            add_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, 6);
        }
        if ((ram8(g, WRAM_MESSAGE_LETTER_TIMER) & 0x80u) == 0u) {
            add_ram8(g, WRAM_MESSAGE_LETTER_TIMER, -1);
            if (ram8(g, WRAM_MESSAGE_LETTER_TIMER) != 0u) {
                index = index_2;
                leaving = false;
                for (;;) {
                    g->y = index;
                    read_message_byte(g);
                    if (((uint8_t)g->a & 0x80u) == 0u) {
                        value = (uint8_t)g->a;
                        index_2 = (uint8_t)g->y;
                        leaving = true;
                        break;
                    }
                    if (((uint8_t)g->a & 0x40u) == 0u) {
                        break;
                    }
                    set_ram8(g, WRAM_MESSAGE_RUNNING + 14u, (((uint8_t)g->a & 0x0Fu) << 2) & 0x1Cu);
                    set_ram8(g, WRAM_MESSAGE_RUNNING + 14u, ram8(g, WRAM_MESSAGE_RUNNING + 14u) | ((ram8(g, WRAM_MESSAGE_FLAGS) & 0x40u) >> 1));
                    index = (uint8_t)g->y;
                }
                if (!leaving) {
                    break;
                }
                continue;
            }
        }
        if (ram8(g, WRAM_MESSAGE_RUNNING + 15u) != 0u) {
            if (ram8(g, WRAM_MESSAGE_RUNNING + 15u) != 1u && ram8(g, WRAM_ENDING_STARTED) == 0u) {
                if (ram8(g, WRAM_MESSAGE_PRINT_LATER) == 0u) {
                    value_2 = 0x1Eu;
                } else {
                    random(g);
                    value_2 = ((uint8_t)g->a & 3u) + 1u;
                }
                set_a8(g, value_2);
                sound_queue(g);
            }
            message_running = ram8(g, WRAM_MESSAGE_RUNNING + 15u);
            check_message_button(g);
            if (g->z) {
                index_3 = message_running;
            } else {
                index_3 = 1u;
            }
            set_a8(g, index_3);
            task_wait(g);
        }
        if ((ram8(g, WRAM_PLAYER_PAD_HELD + 1u) & 0x10u) == 0u) {
            index_4 = ram8(g, WRAM_MESSAGE_SPEED);
        } else {
            index_4 = 8u;
        }
        set_ram8(g, WRAM_MESSAGE_LETTER_TIMER, index_4);
        index = index_2;
        bool leaving_2 = false;
        for (;;) {
            g->y = index;
            read_message_byte(g);
            if (((uint8_t)g->a & 0x80u) == 0u) {
                value = (uint8_t)g->a;
                index_2 = (uint8_t)g->y;
                leaving_2 = true;
                break;
            }
            if (((uint8_t)g->a & 0x40u) == 0u) {
                break;
            }
            set_ram8(g, WRAM_MESSAGE_RUNNING + 14u, (((uint8_t)g->a & 0x0Fu) << 2) & 0x1Cu);
            set_ram8(g, WRAM_MESSAGE_RUNNING + 14u, ram8(g, WRAM_MESSAGE_RUNNING + 14u) | ((ram8(g, WRAM_MESSAGE_FLAGS) & 0x40u) >> 1));
            index = (uint8_t)g->y;
        }
        if (!leaving_2) {
            break;
        }
    }
    switch ((uint8_t)(((uint8_t)g->a & 0x0Fu) << 1)) {
    case 0u: message_new_line(g); break;
    case 2u: message_wait_button(g); break;
    case 4u: message_end(g); break;
    case 6u: message_indent(g); break;
    case 8u: message_marked_letter_49(g); break;
    case 0x0Au: message_marked_letter_47(g); break;
    case 0x0Cu: message_scroll(g); break;
    case 0x0Eu: message_pause(g); break;
    case 0x10u: message_set_letter_wait(g); break;
    case 0x12u: message_set_position(g); break;
    case 0x14u: message_next_cue(g); break;
    case 0x16u: message_set_cue(g); break;
    case 0x18u: message_plain_letter(g); break;
    default: break;
    }
}

ROUTINE(read_message_byte) {
    g->db = 0x39u;
    uint8_t value = mem8(g, 0x390000u + (uint32_t)ram16(g, WRAM_MESSAGE_RUNNING + 8u) + g->y);
    g->db = 6u;
    set_a8(g, value);
    g->y = (uint8_t)((uint8_t)g->y + 1u);
}

ROUTINE(clear_message_cursor) {
    move_cursor(g, 0u);
}

ROUTINE(draw_message_cursor) {
    move_cursor(g, CURSOR_TILE);
}

ROUTINE(wait_for_upload_room) {
    while (ram8(g, WRAM_VRAM_QUEUE_LOAD) >= 0x40u) {
        yield_task(g);
    }
    set_a8(g, ram8(g, WRAM_VRAM_QUEUE_LOAD));
}

ROUTINE(check_message_button) {
    set_a8(g, (uint8_t)((ram8(g, WRAM_PLAYER_PAD_HELD) | ram8(g, WRAM_PLAYER_PAD_HELD + 1u)) & 0xF0u));
    g->z = (uint8_t)g->a == 0u;
}

ROUTINE(start_message) {
    uint16_t x = g->x;
    uint16_t y = g->y;
    uint16_t page = g->dp;
    bool c = g->c;
    bool z = g->z;
    bool n = g->n;
    bool v = g->v;
    set_ram8(g, WRAM_MESSAGE_NUMBER, (uint8_t)g->a);
    set_ram8(g, WRAM_MESSAGE_PRINT_LATER, 0u);
    set_ram8(g, WRAM_MESSAGE_SCROLL_SLOW, 0u);
    set_ram8(g, WRAM_MESSAGE_SPEED, 1u);
    set_ram8(g, WRAM_MESSAGE_SCROLL_SPEED, 2u);
    g->dp = 0u;
    g->x = MESSAGE_TASK_SLOT;
    set_ram8(g, WRAM_MESSAGE_RUNNING, MESSAGE_TASK_SLOT);
    g->a = TASK_MESSAGE_ADDRESS;
    task_start(g);
    g->dp = page;
    g->x = x;
    g->y = y;
    g->c = c;
    g->z = z;
    g->n = n;
    g->v = v;
}
