#include "game/common.h"

#define OPTIONS_UNUSED_C8 0xFFC8u
#define OPTIONS_UNUSED_C9 0xFFC9u
#define OPTIONS_CURSOR 0xFF80u
#define OPTIONS_LAST_CURSOR 0xFF81u
#define OPTIONS_REPEAT_STATE 0xFF84u
#define OPTIONS_REPEAT_TIMER 0xFF85u
#define OPTIONS_DELAY 0xFF86u
#define STEREO 0xF7u
#define MONO 0xF8u
#define SOUND_ROW 6u
#define EXIT_ROW 7u
#define TEXT_POSITION 0x10u
#define BUTTON_PRESSED 0x00u
#define BUTTON_BIT 0x01u
#define PRESSED_LOW WRAM_PAD1_PRESSED
#define PRESSED_HIGH (WRAM_PAD1_PRESSED + 1u)

static void run_options_loop(Game *g);

static void text(Game *g, uint8_t number) {
    set_a8(g, number);
    draw_text(g);
}

static void sound(Game *g, uint8_t command) {
    set_a8(g, command);
    sound_queue(g);
}

static uint8_t row_text(Game *g, uint8_t row, uint8_t lit) {
    g->x = row;
    if (row == SOUND_ROW) {
        return (uint8_t)((ram8(g, WRAM_SOUND_MODE) == STEREO ? 0x31u : 0x33u) + lit);
    }
    return (uint8_t)(rom8(g, RUN_OPTIONS_MENU_DATA + row) + lit);
}

ROUTINE(run_options_menu) {
    static const uint32_t cleared[] = {
        OPTIONS_UNUSED_C8, OPTIONS_UNUSED_C9, OPTIONS_REPEAT_STATE, OPTIONS_REPEAT_TIMER, OPTIONS_DELAY, OPTIONS_CURSOR,
    };
    uint16_t page = g->dp;
    unsigned i;
    int row;
    g->dp = 0u;
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    clear_screen(g);
    clear_hdma(g);
    for (i = 0u; i < sizeof cleared / sizeof cleared[0]; i++) {
        set_ram8(g, cleared[i], 0u);
    }
    set_display_defaults(g);
    for (row = 7; row >= 0; row--) {
        g->x = (uint16_t)row;
        text(g, rom8(g, RUN_OPTIONS_MENU_DATA + (uint32_t)row));
    }
    set_a8(g, 0x07u);
    set_ram8(g, WRAM_TILEMAP_DIRTY, ram8(g, WRAM_TILEMAP_DIRTY) | 0x07u);
    yield_task(g);
    draw_button_settings(g);
    yield_task(g);
    draw_options_boxes(g);
    text(g, 0x24u);
    yield_task(g);
    load_graphics(g, 0x4Eu);
    yield_task(g);
    load_graphics(g, 0x3Eu);
    yield_task(g);
    g->y = 0x172u;
    load_palette_set(g);
    g->y &= 0xFFu;
    yield_task(g);
    text(g, ram8(g, WRAM_SOUND_MODE) == STEREO ? 0x31u : 0x33u);
    fade_in(g);
    run_options_loop(g);
    g->dp = page;
    fade_out(g);
}

static void move_options_cursor(Game *g, int amount) {
    add_ram8(g, OPTIONS_CURSOR, amount);
    set_a8(g, ram8(g, OPTIONS_CURSOR));
}

static void steer_cursor(Game *g) {
    uint8_t delay;
    uint8_t pad;
    uint8_t cursor;
    set_ram8(g, OPTIONS_LAST_CURSOR, ram8(g, OPTIONS_CURSOR));
    delay = ram8(g, OPTIONS_DELAY);
    if (delay != 0u) {
        set_ram8(g, OPTIONS_DELAY, (uint8_t)(delay - 1u));
    }
    pad = obj8(g, PRESSED_HIGH);
    set_a8(g, pad);
    if ((pad & 0x04u) != 0u) {
        move_options_cursor(g, 1);
    } else if ((pad & 0x08u) != 0u) {
        move_options_cursor(g, -1);
    } else {
        repeat_options_cursor(g);
    }
    cursor = ram8(g, OPTIONS_CURSOR);
    set_a8(g, cursor);
    if ((cursor & 0x80u) != 0u) {
        set_a8(g, EXIT_ROW);
        set_ram8(g, OPTIONS_CURSOR, EXIT_ROW);
    } else if (cursor >= 8u) {
        set_a8(g, 0u);
        set_ram8(g, OPTIONS_CURSOR, 0u);
    }
}

static void redraw_cursor(Game *g) {
    draw_options_boxes(g);
    text(g, row_text(g, ram8(g, OPTIONS_LAST_CURSOR), 0u));
    text(g, row_text(g, ram8(g, OPTIONS_CURSOR), 1u));
    yield_task(g);
}

static void set_button(Game *g) {
    uint8_t high = obj8(g, PRESSED_HIGH);
    uint8_t pressed;
    set_obj8(g, BUTTON_PRESSED, (uint8_t)((obj8(g, PRESSED_LOW) & 0xF0u) >> 2));
    set_obj8(g, BUTTON_PRESSED, (uint8_t)(obj8(g, BUTTON_PRESSED) | (high & 0xC0u)));
    set_a8(g, (uint8_t)((obj8(g, PRESSED_HIGH) >> 4) & 3u));
    set_obj8(g, BUTTON_PRESSED, (uint8_t)(obj8(g, BUTTON_PRESSED) | g->a));
    pressed = obj8(g, BUTTON_PRESSED);
    if (pressed == 0u && (obj8(g, PRESSED_HIGH) & 0x03u) != 0u) {
        bool left = (obj8(g, PRESSED_HIGH) & 0x02u) != 0u;
        uint8_t held;
        g->x = ram8(g, OPTIONS_CURSOR);
        held = ram8(g, WRAM_PAD_CONFIG + g->x);
        if (held != 0u) {
            pressed = (uint8_t)(left ? held << 1 : held >> 1);
        } else {
            pressed = left ? 0x01u : 0x80u;
        }
        set_obj8(g, BUTTON_PRESSED, pressed);
    } else if (pressed == 0u) {
        return;
    }
    {
        uint8_t bit = 0x80u;
        uint8_t shifted = obj8(g, BUTTON_PRESSED);
        int i;
        int at;
        for (i = 0; i < 7; i++) {
            if ((shifted & 0x80u) != 0u) {
                break;
            }
            shifted = (uint8_t)(shifted << 1);
            bit >>= 1;
        }
        set_obj8(g, BUTTON_BIT, bit);
        for (at = 5; at >= 0; at--) {
            uint8_t other = ram8(g, WRAM_PAD_CONFIG + (uint32_t)at);
            if (other != 0u && other == obj8(g, BUTTON_BIT)) {
                set_ram8(g, WRAM_PAD_CONFIG + (uint32_t)at, ram8(g, WRAM_PAD_CONFIG + ram8(g, OPTIONS_CURSOR)));
                break;
            }
        }
        g->x = ram8(g, OPTIONS_CURSOR);
        set_a8(g, obj8(g, BUTTON_BIT));
        set_ram8(g, WRAM_PAD_CONFIG + g->x, obj8(g, BUTTON_BIT));
    }
}

static void options_button_row(Game *g) {
    set_button(g);
    draw_button_settings(g);
    yield_task(g);
}

static void change_sound(Game *g, uint8_t label, uint8_t mode) {
    text(g, label);
    sound_stop_all(g);
    yield_task(g);
    set_ram8(g, WRAM_SOUND_MODE, mode);
    sound(g, mode);
    yield_task(g);
}

static void options_sound_row(Game *g) {
    set_a8(g, obj8(g, PRESSED_HIGH) & 0x03u);
    if ((uint8_t)g->a == 0u) {
        yield_task(g);
    } else if (ram8(g, WRAM_SOUND_MODE) != STEREO) {
        change_sound(g, 0x32u, STEREO);
    } else {
        change_sound(g, 0x34u, MONO);
    }
}

static bool options_exit_row(Game *g) {
    if ((obj8(g, PRESSED_HIGH) & 0x50u) == 0u && (obj8(g, PRESSED_LOW) & 0x80u) == 0u) {
        yield_task(g);
        return false;
    }
    g->y = 4u;
    sound_fade_out(g);
    sound(g, 0xF1u);
    return true;
}

static void run_options_loop(Game *g) {
    for (;;) {
        steer_cursor(g);
        set_a8(g, ram8(g, OPTIONS_LAST_CURSOR));
        if ((uint8_t)g->a != ram8(g, OPTIONS_CURSOR)) {
            redraw_cursor(g);
            continue;
        }
        g->x = (uint8_t)(ram8(g, OPTIONS_CURSOR) * 2u);
        set_a8(g, (uint8_t)g->x);
        switch (g->x) {
        case 0x0u:
        case 0x2u:
        case 0x4u:
        case 0x6u:
        case 0x8u:
        case 0xAu: options_button_row(g); break;
        case 0xCu: options_sound_row(g); break;
        case 0xEu:
            if (options_exit_row(g)) {
                return;
            }
            break;
        default: return;
        }
    }
}

ROUTINE(options_set_button) {
    options_button_row(g);
    run_options_loop(g);
    fade_out(g);
}

ROUTINE(options_set_sound) {
    options_sound_row(g);
    run_options_loop(g);
    fade_out(g);
}

ROUTINE(options_exit) {
    if (!options_exit_row(g)) {
        run_options_loop(g);
    }
    fade_out(g);
}

ROUTINE(draw_button_settings) {
    unsigned i;
    for (i = 0u; i < 6u; i++) {
        set_obj16(g, TEXT_POSITION, (uint16_t)(0x0933u + i * 0x20u));
        g->a = (uint16_t)((0x0933u + i * 0x20u) & 0xFF00u);
        set_a8(g, ram8(g, WRAM_PAD_CONFIG + i));
        draw_button_name(g);
    }
}

ROUTINE(draw_button_name) {
    static const uint32_t letters[] = {
        DRAW_BUTTON_NAME_TILEMAP_QUEUE, DRAW_BUTTON_NAME_TILEMAP_QUEUE_2, DRAW_BUTTON_NAME_TILEMAP_QUEUE_3,
        DRAW_BUTTON_NAME_TILEMAP_QUEUE_4, DRAW_BUTTON_NAME_TILEMAP_QUEUE_5, DRAW_BUTTON_NAME_TILEMAP_QUEUE_6,
    };
    uint8_t bits = (uint8_t)g->a;
    uint8_t name = 0u;
    uint8_t at;
    unsigned i;
    while (name < 8u && (bits & 0x80u) == 0u) {
        bits = (uint8_t)(bits << 1);
        name++;
    }
    set_obj8(g, BUTTON_PRESSED, name);
    g->y = (uint8_t)(name * 6u);
    at = obj8(g, WRAM_TILEMAP_QUEUE_SIZE);
    set_ram8(g, WRAM_TILEMAP_QUEUE + at, 0x90u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 1u + at, obj8(g, TEXT_POSITION));
    set_ram8(g, WRAM_TILEMAP_QUEUE + 2u + at, obj8(g, TEXT_POSITION + 1u));
    set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + at, 0x0Cu);
    for (i = 0u; i < 6u; i++) {
        set_ram8(g, WRAM_TILEMAP_QUEUE + 4u + i * 2u + at, rom8(g, letters[i] + g->y));
        set_ram8(g, WRAM_TILEMAP_QUEUE + 5u + i * 2u + at, 0x34u);
    }
    g->x = at;
    set_a8(g, (uint8_t)(at + 0x10u));
    set_obj8(g, WRAM_TILEMAP_QUEUE_SIZE, (uint8_t)(at + 0x10u));
}

ROUTINE(repeat_options_cursor) {
    g->x = ram8(g, OPTIONS_REPEAT_STATE);
    switch (g->x) {
    case 0u: options_cursor_wait(g); break;
    case 2u: options_cursor_repeat(g); break;
    default: break;
    }
}

ROUTINE(options_cursor_wait) {
    set_a8(g, obj8(g, WRAM_PAD1_HELD + 1u) & 0x0Cu);
    if ((uint8_t)g->a != 0u) {
        set_ram8(g, OPTIONS_REPEAT_STATE, 2u);
        set_a8(g, 0x28u);
        set_ram8(g, OPTIONS_REPEAT_TIMER, 0x28u);
    }
}

ROUTINE(options_cursor_repeat) {
    uint8_t timer;
    set_a8(g, obj8(g, WRAM_PAD1_HELD + 1u) & obj8(g, WRAM_PAD1_LAST + 1u) & 0x0Cu);
    if ((uint8_t)g->a == 0u) {
        set_ram8(g, OPTIONS_REPEAT_STATE, 0u);
        return;
    }
    timer = (uint8_t)(ram8(g, OPTIONS_REPEAT_TIMER) - 1u);
    if (timer == 0u) {
        move_options_cursor(g, (obj8(g, WRAM_PAD1_HELD + 1u) & 0x08u) != 0u ? -1 : 1);
        timer = 4u;
    }
    set_a8(g, timer);
    set_ram8(g, OPTIONS_REPEAT_TIMER, timer);
}

static void two_boxes(Game *g, uint8_t first, uint8_t second) {
    set_a8(g, first);
    draw_options_box(g);
    set_a8(g, second);
    draw_options_box(g);
}

ROUTINE(draw_options_boxes) {
    set_a8(g, ram8(g, OPTIONS_CURSOR));
    switch ((uint8_t)g->a) {
    case 0u:
    case 5u: two_boxes(g, 0x1Au, 0x1Du); break;
    case 6u: two_boxes(g, 0x17u, 0x20u); break;
    case 7u: two_boxes(g, 0x17u, 0x1Du); break;
    default: break;
    }
}

ROUTINE(draw_options_box) {
    uint8_t number = (uint8_t)g->a;
    int i;
    g->y &= 0xFFu;
    for (i = 2; i >= 0; i--) {
        g->x = (uint16_t)i;
        text(g, number);
        yield_task(g);
        number++;
    }
    set_a8(g, number);
    g->x = 0xFFu;
}
