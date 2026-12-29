#include "common.h"

enum {
    FLIP_TRIPLETS,
    FLIP_SLUR,
    DOT_NEXT_NOTE,
    FLIP_TWO_OCTAVES,
    SET_NOTE_FLAGS,
    SET_TEMPO,
    SET_HELD_PART,
    SET_VOLUME,
    SET_INSTRUMENT,
    SET_OCTAVE,
    TRANSPOSE_SONG,
    TRANSPOSE_VOICE,
    TUNE,
    SET_SLIDE_SPEED,
    LOOP_1,
    LOOP_2,
    LOOP_3,
    LOOP_4,
    LEAVE_LOOP_1,
    LEAVE_LOOP_2,
    LEAVE_LOOP_3,
    LEAVE_LOOP_4,
    JUMP,
    END_TRACK,
    SET_PAN,
    SET_SONG_VOLUME,
    SET_MOTION,
    SET_ECHO_PRESET,
    SET_VOICE_ECHO,
    SET_RELEASE
};

enum {
    MOTION_START = 3,
    RELEASE_FALLING = 0xA0
};

static void flip_note_flag(const Voice *v, uint8_t flag) {
    voice_set(v, NOTE_FLAGS, voice_get(v, NOTE_FLAGS) ^ flag);
}

static void change_note_flags(const Voice *v, uint8_t which, uint8_t flags) {
    voice_set(v, NOTE_FLAGS, (voice_get(v, NOTE_FLAGS) & (uint8_t)~which) | flags);
}

static void set_note_flags(const Voice *v, uint8_t flags) {
    change_note_flags(v, NOTE_TWO_OCTAVES_UP | NOTE_TRIPLET | NOTE_SLUR, flags);
}

static void set_tempo(const Voice *v, uint8_t high) {
    uint16_t tempo = (uint16_t)(high << 8 | driver_next_track_byte(v));
    if (v->is_effect) {
        voice_set_word(v, EFFECT_TEMPO_LOW, EFFECT_TEMPO_HIGH, tempo);
    } else {
        set_word(v->s, MUSIC_TEMPO, tempo);
    }
}

static void set_volume(const Voice *v, uint8_t volume) {
    uint8_t loudness = driver_loudness(v->s, volume);
    if (!v->is_effect) {
        loudness = scale(loudness, driver_loudness(v->s, get(v->s, EFFECT_BLOCK_VOLUME)));
    }
    voice_set(v, VOLUME, loudness);
}

static void set_instrument(const Voice *v, uint8_t instrument) {
    if (!v->is_effect) {
        voice_set(v, MUSIC_INSTRUMENT, (uint8_t)(instrument + 1u));
    }
    if (!voice_is_covered(v)) {
        driver_load_instrument(v, instrument);
    }
}

static void jump(const Voice *v, uint8_t high) {
    uint16_t to = (uint16_t)(high << 8 | driver_next_track_byte(v));
    voice_set_word(v, TRACK_LOW, TRACK_HIGH, to);
}

static void skip_address(const Voice *v) {
    uint16_t at = voice_get_word(v, TRACK_LOW, TRACK_HIGH);
    voice_set_word(v, TRACK_LOW, TRACK_HIGH, (uint16_t)(at + 2u));
}

static void loop(const Voice *v, uint8_t which, uint8_t times) {
    uint16_t counter = (uint16_t)(LOOP_COUNTS + which * VOICES);
    uint8_t left = voice_get(v, counter);
    left = left == 0u ? times : (uint8_t)(left - 1u);
    bool finished = left == 0u && voice_get(v, counter) != 0u;
    voice_set(v, counter, left);
    if (finished) {
        skip_address(v);
    } else {
        jump(v, driver_next_track_byte(v));
    }
}

static void leave_loop(const Voice *v, uint8_t which, uint8_t flags) {
    uint16_t counter = (uint16_t)(LOOP_COUNTS + which * VOICES);
    if (voice_get(v, counter) != 1u) {
        skip_address(v);
        return;
    }
    voice_set(v, counter, 0u);
    set_note_flags(v, flags);
    jump(v, driver_next_track_byte(v));
}

static void set_motion(const Voice *v, uint8_t which) {
    uint8_t value = driver_next_track_byte(v);
    if (which == MOTION_START) {
        uint8_t kept = voice_get(v, MOTION) & (uint8_t)~MOTION_RESTART_WAVE;
        voice_set(v, MOTION, kept | (uint8_t)(value << 4 | value >> 4));
        return;
    }
    set(v->s, (uint16_t)(VIBRATO_DEPTH + (uint8_t)(which * VOICES + v->slot)), value);
}

static void set_echo_preset(const Voice *v) {
    uint8_t preset = driver_next_track_byte(v);
    driver_change_echo(v->s, preset);
}

static void set_voice_echo(const Voice *v, uint8_t on) {
    uint16_t voices = v->is_effect ? EFFECT_ECHO : MUSIC_ECHO;
    keep_bits(v->s, voices, get(v->s, OTHER_VOICES));
    if (on & 1u) {
        add_bits(v->s, voices, v->mask);
    }
}

void driver_end_track(const Voice *v) {
    Sound *s = v->s;
    if (v->is_effect) {
        keep_bits(s, EFFECT_VOICES, get(s, OTHER_VOICES));
        keep_bits(s, EFFECT_ECHO, get(s, OTHER_VOICES));
        driver_end_effect(v);
        return;
    }
    voice_set_word(v, TRACK_LOW, TRACK_HIGH, 0u);
    voice_set(v, MUSIC_INSTRUMENT, 0u);
    if (!voice_is_covered(v)) {
        driver_silence(v);
        add_bits(s, MUSIC_KEYS_OFF, v->mask);
    }
}

void driver_run_track_command(const Voice *v, uint8_t command, uint8_t argument) {
    switch (command) {
    case FLIP_TRIPLETS:
        flip_note_flag(v, NOTE_TRIPLET);
        break;
    case FLIP_SLUR:
        flip_note_flag(v, NOTE_SLUR);
        break;
    case DOT_NEXT_NOTE:
        change_note_flags(v, 0u, NOTE_DOTTED);
        break;
    case FLIP_TWO_OCTAVES:
        flip_note_flag(v, NOTE_TWO_OCTAVES_UP);
        break;
    case SET_NOTE_FLAGS:
        set_note_flags(v, argument);
        break;
    case SET_TEMPO:
        set_tempo(v, argument);
        break;
    case SET_HELD_PART:
        voice_set(v, HELD_PART, argument);
        break;
    case SET_VOLUME:
        set_volume(v, argument);
        break;
    case SET_INSTRUMENT:
        set_instrument(v, argument);
        break;
    case SET_OCTAVE:
        change_note_flags(v, NOTE_OCTAVE, argument);
        break;
    case TRANSPOSE_SONG:
        if (!v->is_effect) {
            set(v->s, SONG_TRANSPOSE, argument);
        }
        break;
    case TRANSPOSE_VOICE:
        voice_set(v, TRANSPOSE, argument);
        break;
    case TUNE:
        voice_set(v, FINE_TUNING, argument);
        break;
    case SET_SLIDE_SPEED:
        voice_set(v, SLIDE_SPEED, argument);
        break;
    case LOOP_1:
    case LOOP_2:
    case LOOP_3:
    case LOOP_4:
        loop(v, (uint8_t)(command - LOOP_1), argument);
        break;
    case LEAVE_LOOP_1:
    case LEAVE_LOOP_2:
    case LEAVE_LOOP_3:
    case LEAVE_LOOP_4:
        leave_loop(v, (uint8_t)(command - LEAVE_LOOP_1), argument);
        break;
    case JUMP:
        jump(v, argument);
        break;
    case SET_PAN:
        voice_set(v, PAN, (uint8_t)(argument + CENTRE));
        break;
    case SET_SONG_VOLUME:
        if (!v->is_effect) {
            set(v->s, SONG_VOLUME, driver_loudness(v->s, argument));
        }
        break;
    case SET_MOTION:
        set_motion(v, argument);
        break;
    case SET_ECHO_PRESET:
        set_echo_preset(v);
        break;
    case SET_VOICE_ECHO:
        set_voice_echo(v, argument);
        break;
    case SET_RELEASE:
        voice_set(v, RELEASE, argument | RELEASE_FALLING);
        break;
    default:
        break;
    }
}
