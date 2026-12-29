#include "common.h"

enum {
    TRIPLET_LENGTHS = 0x089D,
    NOTE_LENGTHS = 0x08A4,
    DOTTED_LENGTHS = 0x08AB,
    OCTAVES = 0x08B2,
    FIRST_NOTE = 0x20,
    FIRST_COMMAND_WITH_ARGUMENT = 0x04,
    NOTE_PITCH = 0x1F,
    HIGHEST_NOTE = 0x60,
    OVERRUN = 0xC1
};

uint8_t driver_next_track_byte(const Voice *v) {
    uint16_t at = voice_get_word(v, TRACK_LOW, TRACK_HIGH);
    voice_set_word(v, TRACK_LOW, TRACK_HIGH, (uint16_t)(at + 1u));
    return get(v->s, at);
}

static uint8_t note_length(const Voice *v, uint8_t note) {
    uint8_t size = (uint8_t)((note >> 5) - 1u);
    uint8_t flags = voice_get(v, NOTE_FLAGS);
    if (flags & NOTE_DOTTED) {
        voice_set(v, NOTE_FLAGS, flags & (uint8_t)~NOTE_DOTTED);
        return get(v->s, (uint16_t)(DOTTED_LENGTHS + size));
    }
    return get(v->s, (uint16_t)((flags & NOTE_TRIPLET ? TRIPLET_LENGTHS : NOTE_LENGTHS) + size));
}

static uint16_t note_pitch(const Voice *v, uint8_t step) {
    uint8_t octave = voice_get(v, NOTE_FLAGS) & NOTE_OCTAVE_AND_SHIFT;
    uint8_t fine = voice_get(v, FINE_TUNING);
    uint8_t note = (uint8_t)(step + get(v->s, (uint16_t)(OCTAVES + octave)) + voice_get(v, TRANSPOSE));
    if (!v->is_effect) {
        note = (uint8_t)(note + get(v->s, SONG_TRANSPOSE));
    }
    uint16_t pitch = (uint16_t)((note << 8) + fine - (fine & 0x80u ? 0x100u : 0u));
    if (pitch >> 8 > HIGHEST_NOTE) {
        pitch = (uint16_t)(HIGHEST_NOTE << 8 | (pitch & 0xFFu));
    }
    return pitch;
}

static void press_key(const Voice *v) {
    uint8_t motion = voice_get(v, MOTION);
    if (motion & MOTION_RESTART_WAVE) {
        voice_set(v, MOTION, motion & (uint8_t)~(MOTION_WAVE_FALLING | MOTION_WAVE_NEGATIVE));
        voice_set(v, WAVE_PLACE, 0u);
    }
    if (voice_is_covered(v)) {
        return;
    }
    add_bits(v->s, v->is_effect ? EFFECT_KEYS_ON : MUSIC_KEYS_ON, v->mask);
    add_bits(v->s, v->is_effect ? EFFECT_KEYS_OFF : MUSIC_KEYS_OFF, v->mask);
    driver_silence(v);
}

static void set_hold(const Voice *v) {
    uint8_t flags = voice_get(v, NOTE_FLAGS);
    uint16_t hold = 0u;
    if (flags & NOTE_SLUR) {
        flags |= NOTE_JOINED;
    } else {
        flags &= (uint8_t)~NOTE_JOINED;
        hold = (uint16_t)((uint32_t)voice_get_word(v, TIME_LEFT_LOW, TIME_LEFT_HIGH) * voice_get(v, HELD_PART) >> 8);
    }
    voice_set(v, NOTE_FLAGS, flags);
    voice_set_word(v, HOLD_LOW, HOLD_HIGH, hold);
}

static void play_note(const Voice *v, uint8_t note) {
    uint8_t length = note_length(v, note);
    voice_set(v, TIME_LEFT_HIGH, (uint8_t)(voice_get(v, TIME_LEFT_HIGH) + length));
    if ((note & NOTE_PITCH) == 0u) {
        return;
    }
    driver_begin_pitch(v, note_pitch(v, note & NOTE_PITCH));
    if (!(voice_get(v, NOTE_FLAGS) & NOTE_JOINED)) {
        press_key(v);
    }
    if (!voice_is_covered(v)) {
        driver_write_pitch(v);
        driver_write_volume(v);
    }
    set_hold(v);
}

static void read_track(const Voice *v) {
    for (;;) {
        uint8_t byte = driver_next_track_byte(v);
        if (byte >= FIRST_NOTE) {
            play_note(v, byte);
            return;
        }
        uint8_t argument = byte >= FIRST_COMMAND_WITH_ARGUMENT ? driver_next_track_byte(v) : 0u;
        if (byte == TRACK_END) {
            driver_end_track(v);
            return;
        }
        driver_run_track_command(v, byte, argument);
    }
}

static void count_hold(const Voice *v, uint16_t tempo) {
    uint16_t hold = voice_get_word(v, HOLD_LOW, HOLD_HIGH);
    if (hold == 0u) {
        return;
    }
    if (hold <= tempo) {
        if (!voice_is_covered(v)) {
            driver_end_envelope(v);
        }
        hold = tempo;
    }
    voice_set_word(v, HOLD_LOW, HOLD_HIGH, (uint16_t)(hold - tempo));
}

static bool note_goes_on(const Voice *v, uint16_t tempo) {
    uint16_t before = voice_get_word(v, TIME_LEFT_LOW, TIME_LEFT_HIGH);
    if (before == 0u) {
        return false;
    }
    driver_move_pitch(v);
    if (!voice_is_covered(v)) {
        driver_write_moving_pitch(v);
        driver_write_volume(v);
    }
    count_hold(v, tempo);
    uint16_t left = (uint16_t)(before - tempo);
    voice_set_word(v, TIME_LEFT_LOW, TIME_LEFT_HIGH, left);
    return before > tempo && left >> 8 < OVERRUN;
}

void driver_update_track(const Voice *v, uint16_t tempo) {
    set(v->s, OTHER_VOICES, (uint8_t)~v->mask);
    if (!note_goes_on(v, tempo)) {
        read_track(v);
    }
}
