#include "common.h"

enum {
    FIRST_SETTINGS = 0x0464,
    FIRST_SETTING_VALUES = 0x0467,
    FIRST_SETTING_COUNT = 3
};

void sound_start(Sound *s) {
    s->receiving = 0u;
    clear(s, 0x0000u, 0x00E8u);
    clear(s, 0x0100u, 0x01D0u);
    clear(s, 0x0200u, 0x02C0u);
    for (uint8_t i = FIRST_SETTING_COUNT; i-- > 0u;) {
        write_chip(s, get(s, (uint16_t)(FIRST_SETTINGS + i)), get(s, (uint16_t)(FIRST_SETTING_VALUES + i)));
    }
    driver_set_echo(s, 0u);
    set(s, COMMANDS_DONE, 1u);
    s->answer(s->owner, 2u, 1u);
    s->answer(s->owner, 3u, 0u);
    set_word(s, LEVEL, FULL_LEVEL);
}

static void start_notes(Sound *s) {
    uint8_t keys = get(s, MUSIC_KEYS_ON) | get(s, EFFECT_KEYS_ON);
    for (uint8_t i = VOICES; i-- > 0u;) {
        Voice music = music_voice(s, i);
        Voice effect = effect_voice(s, i);
        if (has_bits(s, EFFECT_KEYS_ON, effect.mask)) {
            driver_load_envelope(&effect);
        } else if (has_bits(s, MUSIC_TO_RESTORE, music.mask)) {
            driver_load_instrument(&music, (uint8_t)(voice_get(&music, MUSIC_INSTRUMENT) - 1u));
        } else if (has_bits(s, MUSIC_KEYS_ON, music.mask)) {
            driver_load_envelope(&music);
        }
    }
    set(s, EFFECT_KEYS_ON, 0u);
    set(s, MUSIC_TO_RESTORE, 0u);
    set(s, MUSIC_KEYS_ON, 0u);
    write_chip(s, CHIP_KEYS_OFF, 0u);
    write_chip(s, CHIP_KEYS_ON, keys);
}

static void move_fade(Sound *s) {
    uint32_t place = (uint32_t)get_word(s, FADE_PLACE) + get_word(s, FADE_STEP);
    if (place > FULL_LEVEL) {
        if (has_bits(s, FADE, MOVING_UP)) {
            set(s, FADE, 0u);
        }
        set_word(s, FADE_STEP, 0u);
        place = FULL_LEVEL;
    }
    set_word(s, FADE_PLACE, (uint16_t)place);
}

static void move_level(Sound *s) {
    uint8_t move = get(s, LEVEL_MOVE);
    uint8_t goal = get(s, LEVEL_GOAL);
    uint16_t before = get_word(s, LEVEL);
    uint16_t step = get_word(s, LEVEL_STEP);
    uint16_t level;
    bool arrived;
    if (!(move & MOVING)) {
        return;
    }
    if (move & MOVING_UP) {
        level = (uint16_t)(before + step);
        arrived = level < before || level >> 8 >= goal;
    } else {
        level = (uint16_t)(before - step);
        arrived = before < step || level >> 8 < goal;
    }
    if (arrived) {
        set(s, LEVEL_MOVE, 0u);
        level = (uint16_t)(goal << 8 | (level & 0xFFu));
    }
    set_word(s, LEVEL, level);
}

static void update_music(Sound *s) {
    uint16_t tempo = (uint16_t)(get_word(s, MUSIC_TEMPO) + get_word(s, TEMPO_CHANGE));
    for (uint8_t i = VOICES; i-- > 0u;) {
        Voice v = music_voice(s, i);
        if (voice_get_word(&v, TRACK_LOW, TRACK_HIGH) != 0u) {
            driver_update_track(&v, tempo);
        }
    }
    move_fade(s);
    move_level(s);
}

static void update_effects(Sound *s) {
    for (uint8_t i = VOICES; i-- > 0u;) {
        Voice v = effect_voice(s, i);
        if (has_bits(s, EFFECT_VOICES, v.mask)) {
            driver_update_track(&v, voice_get_word(&v, EFFECT_TEMPO_LOW, EFFECT_TEMPO_HIGH));
        }
    }
}

void sound_tick(Sound *s) {
    s->ram[MODE] ^= MODE_SEQUENCE_TURN;
    if (!has_bits(s, MODE, MODE_SEQUENCE_TURN)) {
        driver_update_echo(s);
        write_chip(s, CHIP_MAIN_LEFT, get(s, MAIN_LEFT));
        write_chip(s, CHIP_MAIN_RIGHT, get(s, MAIN_RIGHT));
        start_notes(s);
        return;
    }
    if (!has_bits(s, MODE, MODE_PAUSED)) {
        update_music(s);
    }
    update_effects(s);
    uint8_t keys = get(s, EFFECT_KEYS_OFF) | get(s, MUSIC_KEYS_OFF);
    set(s, EFFECT_KEYS_OFF, 0u);
    set(s, MUSIC_KEYS_OFF, 0u);
    write_chip(s, CHIP_KEYS_OFF, keys);
}
