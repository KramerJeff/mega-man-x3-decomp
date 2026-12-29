#include "common.h"

enum {
    LOUDNESS_CURVE = 0x0C6B,
    PAN_CURVE = 0x0C7C,
    PITCHES = 0x0D85,
    NOTES_PER_OCTAVE = 12,
    TOP_OCTAVE = 8,
    PAN_STEPS = 0x14,
    VOLUME_SHIFT = 3,
    LEVEL_SHIFT = 4,
    STEADY_LEVEL = 0x7E81,
    SILENT_GAIN = 0x9E,
    STRETCH_ABOVE = 0x34,
    STRETCH_BELOW = 0x13
};

enum {
    INSTRUMENT_BYTES = 6,
    INSTRUMENT_CHIP_BYTES = 4,
    INSTRUMENT_ENVELOPE = 1,
    INSTRUMENT_PITCH = 4
};

static uint16_t instrument_at(const Voice *v) {
    return voice_get_word(v, INSTRUMENT_LOW, INSTRUMENT_HIGH);
}

void driver_end_envelope(const Voice *v) {
    voice_write_chip(v, CHIP_ENVELOPE, 0u);
}

void driver_silence(const Voice *v) {
    voice_write_chip(v, CHIP_GAIN, SILENT_GAIN);
    driver_end_envelope(v);
}

void driver_restore_music(const Voice *v) {
    if (get(v->s, (uint16_t)(MUSIC_INSTRUMENT + v->number)) != 0u) {
        add_bits(v->s, MUSIC_TO_RESTORE, v->mask);
    }
}

void driver_end_effect(const Voice *v) {
    voice_set(v, EFFECT_PRIORITY, 0u);
    driver_silence(v);
    add_bits(v->s, EFFECT_KEYS_OFF, v->mask);
    driver_restore_music(v);
}

void driver_load_instrument(const Voice *v, uint8_t instrument) {
    uint16_t at = (uint16_t)(INSTRUMENTS + instrument * INSTRUMENT_BYTES);
    voice_set_word(v, INSTRUMENT_LOW, INSTRUMENT_HIGH, at);
    for (uint8_t i = 0u; i < INSTRUMENT_CHIP_BYTES; i++) {
        voice_write_chip(v, (uint8_t)(CHIP_SAMPLE + i), get(v->s, (uint16_t)(at + i)));
    }
}

void driver_load_envelope(const Voice *v) {
    voice_write_chip(v, CHIP_GAIN, voice_get(v, RELEASE));
    voice_write_chip(v, CHIP_ENVELOPE, get(v->s, (uint16_t)(instrument_at(v) + INSTRUMENT_ENVELOPE)));
}

void driver_begin_pitch(const Voice *v, uint16_t target) {
    uint8_t motion = voice_get(v, MOTION) & (uint8_t)~MOTION_SLIDING;
    uint8_t goal = (uint8_t)(target >> 8);
    uint8_t last_goal = voice_get(v, TARGET_HIGH);
    if (voice_get(v, SLIDE_SPEED) != 0u && last_goal != 0u && last_goal != goal) {
        motion &= (uint8_t)~MOTION_SLIDE_UP;
        motion |= last_goal < goal ? MOTION_SLIDING | MOTION_SLIDE_UP : MOTION_SLIDING;
        voice_set_word(v, PITCH_LOW, PITCH_HIGH, voice_get_word(v, TARGET_LOW, TARGET_HIGH));
    } else {
        voice_set_word(v, PITCH_LOW, PITCH_HIGH, target);
    }
    voice_set(v, MOTION, motion);
    voice_set_word(v, TARGET_LOW, TARGET_HIGH, target);
}

static void move_wave(const Voice *v) {
    uint8_t before = voice_get(v, WAVE_PLACE);
    uint8_t place = (uint8_t)(before + voice_get(v, WAVE_SPEED));
    voice_set(v, WAVE_PLACE, place);
    if (place < before) {
        voice_set(v, MOTION, (uint8_t)(voice_get(v, MOTION) + MOTION_WAVE_QUARTER));
    }
}

static void move_slide(const Voice *v) {
    uint8_t motion = voice_get(v, MOTION);
    uint8_t step = (uint8_t)(voice_get(v, SLIDE_SPEED) << 1);
    uint16_t target = voice_get_word(v, TARGET_LOW, TARGET_HIGH);
    uint16_t before = voice_get_word(v, PITCH_LOW, PITCH_HIGH);
    uint16_t pitch;
    bool arrived;
    if (!(motion & MOTION_SLIDING)) {
        return;
    }
    if (motion & MOTION_SLIDE_UP) {
        pitch = (uint16_t)(before + step);
        arrived = pitch >= target;
    } else {
        pitch = (uint16_t)(before - step);
        arrived = before < step || pitch < target;
    }
    if (arrived) {
        voice_set(v, MOTION, motion & (uint8_t)~MOTION_SLIDING);
        pitch = target;
    }
    voice_set_word(v, PITCH_LOW, PITCH_HIGH, pitch);
}

void driver_move_pitch(const Voice *v) {
    move_wave(v);
    move_slide(v);
}

static uint16_t with_vibrato(const Voice *v, uint16_t pitch) {
    uint8_t motion = voice_get(v, MOTION);
    uint8_t place = voice_get(v, WAVE_PLACE);
    uint8_t depth = (uint8_t)(voice_get(v, VIBRATO_DEPTH) << 1);
    if (motion & MOTION_WAVE_FALLING) {
        place = (uint8_t)~place;
    }
    uint16_t swing = (uint16_t)((uint32_t)(depth * NOTES_PER_OCTAVE) * place >> 8);
    return (uint16_t)(motion & MOTION_WAVE_NEGATIVE ? pitch - swing : pitch + swing);
}

static uint16_t stretched(uint16_t pitch) {
    int32_t note = pitch >> 8;
    if (note >= STRETCH_ABOVE) {
        return (uint16_t)(pitch + (note - STRETCH_ABOVE));
    }
    if (note < STRETCH_BELOW) {
        return (uint16_t)(pitch - (STRETCH_BELOW - note) * 2);
    }
    return pitch;
}

static uint16_t chip_rate(const Sound *s, uint16_t pitch) {
    uint8_t place = (uint8_t)(pitch >> 8 << 1);
    uint8_t octave = place / (NOTES_PER_OCTAVE * 2);
    uint16_t at = (uint16_t)(PITCHES + place % (NOTES_PER_OCTAVE * 2));
    uint16_t base = get_word(s, at);
    uint8_t gap = (uint8_t)(get_word(s, (uint16_t)(at + 2u)) - base);
    uint16_t rate = (uint16_t)((base + scale(gap, (uint8_t)pitch)) << 1);
    return octave > TOP_OCTAVE ? 0u : (uint16_t)(rate >> (TOP_OCTAVE - octave));
}

void driver_write_pitch(const Voice *v) {
    uint16_t pitch = with_vibrato(v, voice_get_word(v, PITCH_LOW, PITCH_HIGH));
    if (!v->is_effect) {
        pitch = (uint16_t)(pitch + get_word(v->s, PITCH_CHANGE));
    }
    uint16_t rate = chip_rate(v->s, stretched((uint16_t)(pitch - 0x100u)));
    uint16_t tuning = get_address(v->s, (uint16_t)(instrument_at(v) + INSTRUMENT_PITCH));
    uint16_t tuned = (uint16_t)((uint32_t)rate * tuning >> 8);
    voice_write_chip(v, CHIP_PITCH_LOW, tuned & 0xF0u);
    voice_write_chip(v, CHIP_PITCH_HIGH, (uint8_t)(tuned >> 8));
}

void driver_write_moving_pitch(const Voice *v) {
    bool sliding = (voice_get(v, MOTION) & MOTION_SLIDING) != 0u;
    bool changed = !v->is_effect && get_word(v->s, PITCH_CHANGE) != 0u;
    if (sliding || voice_get(v, VIBRATO_DEPTH) != 0u || changed) {
        driver_write_pitch(v);
    }
}

static uint8_t from_curve(const Sound *s, uint16_t curve, uint16_t place) {
    uint16_t at = (uint16_t)(curve + (place >> 8));
    uint8_t base = get(s, at);
    uint8_t gap = (uint8_t)(get(s, (uint16_t)(at + 1u)) - base);
    return (uint8_t)(base + scale(gap, (uint8_t)place));
}

uint8_t driver_loudness(const Sound *s, uint8_t volume) {
    return from_curve(s, LOUDNESS_CURVE, (uint16_t)((volume << 8 | 0xFF) >> VOLUME_SHIFT));
}

static uint8_t with_tremolo(const Voice *v) {
    uint8_t place = voice_get(v, WAVE_PLACE);
    if (!(voice_get(v, MOTION) & MOTION_WAVE_FALLING)) {
        place = (uint8_t)~place;
    }
    uint16_t level = (uint16_t)(STEADY_LEVEL - voice_get(v, TREMOLO_DEPTH) * place);
    return from_curve(v->s, LOUDNESS_CURVE, level >> VOLUME_SHIFT);
}

static uint8_t with_music_levels(const Sound *s, uint8_t volume) {
    uint8_t fade = get(s, FADE);
    volume = scale(volume, get(s, SONG_VOLUME));
    if (fade & MOVING) {
        uint16_t place = get_word(s, FADE_PLACE);
        uint16_t level = fade & MOVING_UP ? place : (uint16_t)(FULL_LEVEL - place);
        volume = scale(volume, from_curve(s, LOUDNESS_CURVE, level >> LEVEL_SHIFT));
    }
    return scale(volume, from_curve(s, LOUDNESS_CURVE, get_word(s, LEVEL) >> LEVEL_SHIFT));
}

void driver_write_volume(const Voice *v) {
    uint8_t volume = with_tremolo(v);
    if (!v->is_effect) {
        volume = with_music_levels(v->s, volume);
    }
    volume = scale(volume, voice_get(v, VOLUME));
    uint8_t pan = has_bits(v->s, MODE, MODE_MONO) ? CENTRE : voice_get(v, PAN);
    uint16_t right = (uint16_t)(pan * PAN_STEPS);
    uint16_t left = (uint16_t)((PAN_STEPS << 8) - right);
    voice_write_chip(v, CHIP_VOLUME_RIGHT, scale(from_curve(v->s, PAN_CURVE, right), volume));
    voice_write_chip(v, CHIP_VOLUME_LEFT, scale(from_curve(v->s, PAN_CURVE, left), volume));
}
