#ifndef MMX3_SOUND_COMMON_H
#define MMX3_SOUND_COMMON_H

#include "sound.h"

#define VOICES 8u
#define FIRST_EFFECT_SLOT 0x50u
#define TRACK_END 0x17u
#define CENTRE 0x80u
#define FULL_LEVEL 0xFFFFu

enum {
    TRACK_LOW = 0x0000,
    TRACK_HIGH = 0x0008,
    NOTE_FLAGS = 0x0010,
    HELD_PART = 0x0018,
    HOLD_LOW = 0x0020,
    HOLD_HIGH = 0x0028,
    LOOP_COUNTS = 0x0030,
    MOTION = 0x0100,
    VIBRATO_DEPTH = 0x0108,
    TREMOLO_DEPTH = 0x0110,
    WAVE_SPEED = 0x0118,
    WAVE_PLACE = 0x0120,
    SLIDE_SPEED = 0x0128,
    PITCH_HIGH = 0x0130,
    PITCH_LOW = 0x0138,
    TARGET_HIGH = 0x0140,
    TARGET_LOW = 0x0148,
    TIME_LEFT_LOW = 0x0208,
    TIME_LEFT_HIGH = 0x0210,
    TRANSPOSE = 0x0218,
    FINE_TUNING = 0x0220,
    VOLUME = 0x0228,
    PAN = 0x0230,
    INSTRUMENT_LOW = 0x0238,
    INSTRUMENT_HIGH = 0x0240,
    RELEASE = 0x0248,
    MUSIC_INSTRUMENT = 0x0250,
    EFFECT_PRIORITY = 0x0250,
    EFFECT_TEMPO_LOW = 0x0258,
    EFFECT_TEMPO_HIGH = 0x0260
};

enum {
    MODE = 0xB0,
    TICKS_WAITING = 0xB1,
    COMMANDS_DONE = 0xB2,
    OTHER_VOICES = 0xB4,
    ECHO_PRESET = 0xB5,
    ECHO_READY_AT = 0xB6,
    ECHO_TIMER = 0xB7,
    MAIN_RIGHT = 0xB8,
    MAIN_LEFT = 0xB9,
    ECHO_RIGHT = 0xBA,
    ECHO_LEFT = 0xBB,
    EFFECT_KEYS_ON = 0xC0,
    EFFECT_KEYS_OFF = 0xC1,
    EFFECT_ECHO = 0xC2,
    EFFECT_VOICES = 0xC3,
    MUSIC_KEYS_ON = 0xC8,
    MUSIC_KEYS_OFF = 0xC9,
    MUSIC_ECHO = 0xCA,
    MUSIC_TO_RESTORE = 0xCB,
    MUSIC_TEMPO = 0xCC,
    TEMPO_CHANGE = 0xCE,
    SONG_VOLUME = 0xD0,
    SONG_TRANSPOSE = 0xD1,
    PITCH_CHANGE = 0xD2,
    FADE = 0xD4,
    FADE_STEP = 0xD5,
    FADE_PLACE = 0xD7,
    LEVEL_MOVE = 0xD9,
    LEVEL_GOAL = 0xDA,
    LEVEL_STEP = 0xDB,
    LEVEL = 0xDD
};

enum {
    EFFECT_COUNT = 0x1870,
    EFFECT_BLOCK_VOLUME = 0x1871,
    EFFECT_POINTERS = 0x1872,
    SONG_TRACKS = 0x0DD0,
    ECHO_PRESETS = 0x0DA0,
    INSTRUMENTS = 0x39C8
};

enum {
    MODE_MONO = 0x20,
    MODE_PAUSED = 0x40,
    MODE_SEQUENCE_TURN = 0x80
};

enum {
    NOTE_OCTAVE = 0x07,
    NOTE_OCTAVE_AND_SHIFT = 0x0F,
    NOTE_TWO_OCTAVES_UP = 0x08,
    NOTE_DOTTED = 0x10,
    NOTE_TRIPLET = 0x20,
    NOTE_SLUR = 0x40,
    NOTE_JOINED = 0x80
};

enum {
    MOTION_SLIDING = 0x01,
    MOTION_SLIDE_UP = 0x02,
    MOTION_RESTART_WAVE = 0x10,
    MOTION_WAVE_FALLING = 0x40,
    MOTION_WAVE_NEGATIVE = 0x80,
    MOTION_WAVE_QUARTER = 0x40
};

enum {
    MOVING = 0x01,
    MOVING_UP = 0x80,
    MOVE_DOWN = 0x01,
    MOVE_UP = 0xFF
};

enum {
    CHIP_VOLUME_LEFT = 0x00,
    CHIP_VOLUME_RIGHT = 0x01,
    CHIP_PITCH_LOW = 0x02,
    CHIP_PITCH_HIGH = 0x03,
    CHIP_SAMPLE = 0x04,
    CHIP_ENVELOPE = 0x05,
    CHIP_GAIN = 0x07,
    CHIP_MAIN_LEFT = 0x0C,
    CHIP_MAIN_RIGHT = 0x1C,
    CHIP_ECHO_LEFT = 0x2C,
    CHIP_ECHO_RIGHT = 0x3C,
    CHIP_KEYS_ON = 0x4C,
    CHIP_KEYS_OFF = 0x5C,
    CHIP_FLAGS = 0x6C,
    CHIP_ECHO_FEEDBACK = 0x0D,
    CHIP_ECHO_VOICES = 0x4D,
    CHIP_ECHO_PLACE = 0x6D,
    CHIP_ECHO_DELAY = 0x7D,
    CHIP_FIRST_FILTER = 0x0F
};

typedef struct {
    Sound *s;
    uint8_t slot;
    uint8_t number;
    uint8_t mask;
    bool is_effect;
} Voice;

static inline uint8_t get(const Sound *s, uint16_t at) {
    return s->ram[at];
}

static inline void set(Sound *s, uint16_t at, uint8_t value) {
    s->ram[at] = value;
}

static inline uint16_t get_word(const Sound *s, uint16_t at) {
    return (uint16_t)(s->ram[at] | s->ram[(uint16_t)(at + 1u)] << 8);
}

static inline void set_word(Sound *s, uint16_t at, uint16_t value) {
    s->ram[at] = (uint8_t)value;
    s->ram[(uint16_t)(at + 1u)] = (uint8_t)(value >> 8);
}

static inline uint16_t get_address(const Sound *s, uint16_t at) {
    return (uint16_t)(s->ram[at] << 8 | s->ram[(uint16_t)(at + 1u)]);
}

static inline void add_bits(Sound *s, uint16_t at, uint8_t bits) {
    s->ram[at] |= bits;
}

static inline void keep_bits(Sound *s, uint16_t at, uint8_t bits) {
    s->ram[at] &= bits;
}

static inline bool has_bits(const Sound *s, uint16_t at, uint8_t bits) {
    return (s->ram[at] & bits) != 0u;
}

static inline void clear(Sound *s, uint16_t from, uint16_t to) {
    for (uint32_t at = from; at < to; at++) {
        s->ram[at] = 0u;
    }
}

static inline uint8_t scale(uint8_t value, uint8_t part) {
    return (uint8_t)(value * part >> 8);
}

static inline void write_chip(Sound *s, uint8_t reg, uint8_t value) {
    s->write_chip(s->owner, reg, value);
}

static inline Voice music_voice(Sound *s, uint8_t number) {
    return (Voice){s, number, number, (uint8_t)(1u << number), false};
}

static inline Voice effect_voice(Sound *s, uint8_t number) {
    return (Voice){s, (uint8_t)(FIRST_EFFECT_SLOT + number), number, (uint8_t)(1u << number), true};
}

static inline uint8_t voice_get(const Voice *v, uint16_t field) {
    return get(v->s, (uint16_t)(field + v->slot));
}

static inline void voice_set(const Voice *v, uint16_t field, uint8_t value) {
    set(v->s, (uint16_t)(field + v->slot), value);
}

static inline uint16_t voice_get_word(const Voice *v, uint16_t low, uint16_t high) {
    return (uint16_t)(voice_get(v, low) | voice_get(v, high) << 8);
}

static inline void voice_set_word(const Voice *v, uint16_t low, uint16_t high, uint16_t value) {
    voice_set(v, low, (uint8_t)value);
    voice_set(v, high, (uint8_t)(value >> 8));
}

static inline void voice_write_chip(const Voice *v, uint8_t reg, uint8_t value) {
    write_chip(v->s, (uint8_t)(v->number << 4 | reg), value);
}

static inline bool voice_is_covered(const Voice *v) {
    return !v->is_effect && has_bits(v->s, EFFECT_VOICES, v->mask);
}

void driver_set_echo(Sound *s, uint8_t preset);
void driver_change_echo(Sound *s, uint8_t preset);
void driver_set_stereo_levels(Sound *s);
void driver_set_mono_levels(Sound *s);
void driver_update_echo(Sound *s);

void driver_stop_all(Sound *s);
void driver_play_song(Sound *s, uint16_t tracks);

void driver_begin_upload(Sound *s);
bool driver_is_receiving(const Sound *s);
void driver_receive(Sound *s);

void driver_update_track(const Voice *v, uint16_t tempo);
void driver_run_track_command(const Voice *v, uint8_t command, uint8_t argument);
uint8_t driver_next_track_byte(const Voice *v);
void driver_end_track(const Voice *v);

void driver_end_envelope(const Voice *v);
void driver_silence(const Voice *v);
void driver_end_effect(const Voice *v);
void driver_restore_music(const Voice *v);
void driver_load_instrument(const Voice *v, uint8_t instrument);
void driver_load_envelope(const Voice *v);
void driver_begin_pitch(const Voice *v, uint16_t target);
void driver_move_pitch(const Voice *v);
void driver_write_moving_pitch(const Voice *v);
void driver_write_pitch(const Voice *v);
void driver_write_volume(const Voice *v);
uint8_t driver_loudness(const Sound *s, uint8_t volume);

#endif
