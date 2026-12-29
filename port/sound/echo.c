#include "common.h"

enum {
    PRESET_BYTES = 10,
    PRESET_MAIN = 0,
    PRESET_MAIN_LEFT = 1,
    PRESET_MAIN_RIGHT = 2,
    PRESET_ECHO = 3,
    PRESET_ECHO_LEFT = 4,
    PRESET_ECHO_RIGHT = 5,
    PRESET_PLACE = 6,
    PRESET_DELAY = 7,
    PRESET_FEEDBACK = 8,
    PRESET_FILTER = 9
};

enum {
    MUTED_REGISTERS = 0x0B0D,
    MUTED_COUNT = 3,
    READY_TIMES = 0x0B10,
    FILTERS = 0x0B37,
    FILTER_TAPS = 8,
    ECHO_WRITES_OFF = 0x20,
    TIMER_DRAINING = 0x80,
    LONGEST_DRAIN = 0xE0
};

static uint8_t from_preset(const Sound *s, uint8_t field) {
    return get(s, (uint16_t)(ECHO_PRESETS + field + get(s, ECHO_PRESET)));
}

void driver_set_stereo_levels(Sound *s) {
    set(s, MAIN_LEFT, from_preset(s, PRESET_MAIN_LEFT));
    set(s, MAIN_RIGHT, from_preset(s, PRESET_MAIN_RIGHT));
    set(s, ECHO_LEFT, from_preset(s, PRESET_ECHO_LEFT));
    set(s, ECHO_RIGHT, from_preset(s, PRESET_ECHO_RIGHT));
}

void driver_set_mono_levels(Sound *s) {
    set(s, MAIN_LEFT, from_preset(s, PRESET_MAIN));
    set(s, MAIN_RIGHT, from_preset(s, PRESET_MAIN));
    set(s, ECHO_LEFT, from_preset(s, PRESET_ECHO));
    set(s, ECHO_RIGHT, from_preset(s, PRESET_ECHO));
}

static void mute_echo(Sound *s) {
    for (uint8_t i = MUTED_COUNT; i-- > 0u;) {
        write_chip(s, get(s, (uint16_t)(MUTED_REGISTERS + i)), 0u);
    }
    write_chip(s, CHIP_FLAGS, ECHO_WRITES_OFF);
}

static void wait_for_old_echo(Sound *s) {
    uint8_t old_delay = s->read_chip(s->owner, CHIP_ECHO_DELAY) & 0x0Fu;
    uint8_t timer = (uint8_t)~(old_delay + 1u);
    if (has_bits(s, ECHO_TIMER, TIMER_DRAINING)) {
        timer = (uint8_t)(timer + get(s, ECHO_TIMER));
        if (timer < LONGEST_DRAIN) {
            timer = LONGEST_DRAIN;
        }
    }
    set(s, ECHO_TIMER, timer);
}

static void write_filter(Sound *s, uint8_t filter) {
    uint8_t first = (uint8_t)(filter * FILTER_TAPS);
    for (uint8_t i = 0u; i < FILTER_TAPS; i++) {
        write_chip(s, (uint8_t)(CHIP_FIRST_FILTER + (i << 4)), get(s, (uint16_t)(FILTERS + (uint8_t)(first + i))));
    }
}

static void load_preset(Sound *s) {
    if (has_bits(s, MODE, MODE_MONO)) {
        driver_set_mono_levels(s);
    } else {
        driver_set_stereo_levels(s);
    }
    mute_echo(s);
    write_chip(s, CHIP_ECHO_PLACE, from_preset(s, PRESET_PLACE));
    wait_for_old_echo(s);
    uint8_t delay = from_preset(s, PRESET_DELAY);
    write_chip(s, CHIP_ECHO_DELAY, delay);
    set(s, ECHO_READY_AT, get(s, (uint16_t)(READY_TIMES + delay)));
    write_chip(s, CHIP_ECHO_FEEDBACK, from_preset(s, PRESET_FEEDBACK));
    write_filter(s, from_preset(s, PRESET_FILTER));
}

void driver_set_echo(Sound *s, uint8_t preset) {
    set(s, ECHO_PRESET, (uint8_t)(preset * PRESET_BYTES));
    load_preset(s);
}

void driver_update_echo(Sound *s) {
    uint8_t timer = get(s, ECHO_TIMER);
    if (timer == get(s, ECHO_READY_AT)) {
        uint8_t music = get(s, MUSIC_ECHO) & (uint8_t)~get(s, EFFECT_VOICES);
        write_chip(s, CHIP_ECHO_VOICES, music | get(s, EFFECT_ECHO));
        write_chip(s, CHIP_ECHO_LEFT, get(s, ECHO_LEFT));
        write_chip(s, CHIP_ECHO_RIGHT, get(s, ECHO_RIGHT));
        return;
    }
    if (!(timer & TIMER_DRAINING)) {
        write_chip(s, CHIP_FLAGS, 0u);
        write_chip(s, CHIP_ECHO_VOICES, 0xFFu);
    }
    set(s, ECHO_TIMER, (uint8_t)(timer + 1u));
}

void driver_change_echo(Sound *s, uint8_t preset) {
    if ((uint8_t)(preset * PRESET_BYTES) != get(s, ECHO_PRESET)) {
        driver_set_echo(s, preset);
    }
}
