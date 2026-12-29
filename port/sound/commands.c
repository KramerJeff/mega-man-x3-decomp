#include "common.h"

enum {
    STOP_ALL = 0xF0,
    STOP_EFFECTS,
    STOP_MUSIC,
    PAUSE_MUSIC,
    RESUME_MUSIC,
    FADE_IN,
    FADE_OUT,
    STEREO,
    MONO,
    LOAD,
    LOAD_AND_PLAY,
    PLAY_AGAIN,
    CHANGE_TEMPO,
    CHANGE_PITCH,
    RAISE_MUSIC,
    LOWER_MUSIC
};

enum {
    FIRST_RELEASE = 0xB8,
    MUSIC_SLOT_FIELDS = 0x50,
    EFFECT_FIELDS_END = 0xA0,
    EFFECT_TIMES_END = 0xB8,
    TEMPO_SCALE = 0x0369,
    PITCH_SCALE = 0x10
};

static uint16_t step_from_ports(const Sound *s) {
    return (uint16_t)(s->in[2] | s->in[3] << 8);
}

static void release_music_voices(Sound *s) {
    for (uint8_t i = VOICES; i-- > 0u;) {
        Voice v = music_voice(s, i);
        if (!voice_is_covered(&v)) {
            driver_silence(&v);
            add_bits(s, MUSIC_KEYS_OFF, v.mask);
        }
    }
    set(s, MUSIC_KEYS_ON, 0u);
    set(s, MUSIC_TO_RESTORE, 0u);
}

static void stop_music(Sound *s) {
    release_music_voices(s);
    set(s, MUSIC_ECHO, 0u);
    clear(s, TIME_LEFT_LOW, MUSIC_INSTRUMENT + VOICES);
    clear(s, MOTION, MOTION + MUSIC_SLOT_FIELDS);
    clear(s, TRACK_LOW, TRACK_LOW + MUSIC_SLOT_FIELDS);
}

static void stop_effects(Sound *s) {
    for (uint8_t i = VOICES; i-- > 0u;) {
        Voice v = effect_voice(s, i);
        if (has_bits(s, EFFECT_VOICES, v.mask)) {
            driver_end_effect(&v);
        }
    }
    set(s, EFFECT_VOICES, 0u);
    set(s, EFFECT_KEYS_ON, 0u);
    set(s, EFFECT_ECHO, 0u);
}

void driver_stop_all(Sound *s) {
    stop_music(s);
    stop_effects(s);
}

static void pause_music(Sound *s) {
    add_bits(s, MODE, MODE_PAUSED);
    release_music_voices(s);
}

static void resume_music(Sound *s) {
    keep_bits(s, MODE, (uint8_t)~MODE_PAUSED);
    set(s, MUSIC_KEYS_ON, 0u);
    for (uint8_t i = VOICES; i-- > 0u;) {
        Voice v = music_voice(s, i);
        if (!voice_is_covered(&v)) {
            driver_restore_music(&v);
        }
    }
}

static void end_fade(Sound *s) {
    set_word(s, FADE_PLACE, 0u);
    set_word(s, FADE_STEP, 0u);
    set(s, FADE, 0u);
}

static void begin_fade(Sound *s, uint8_t direction) {
    uint8_t before = get(s, FADE);
    uint16_t step = step_from_ports(s);
    if (before == direction) {
        return;
    }
    if (step == 0u) {
        end_fade(s);
        return;
    }
    bool turning_back = (uint8_t)(before << 1) != 0u;
    set_word(s, FADE_PLACE, turning_back ? (uint16_t)(FULL_LEVEL - get_word(s, FADE_PLACE)) : 0u);
    set_word(s, FADE_STEP, step);
    set(s, FADE, direction);
}

static void move_music_level(Sound *s, uint8_t direction) {
    uint16_t step = step_from_ports(s);
    if (step == 0u) {
        set_word(s, LEVEL, FULL_LEVEL);
        direction = 0u;
    } else {
        set(s, LEVEL_GOAL, s->in[1]);
    }
    set_word(s, LEVEL_STEP, step);
    set(s, LEVEL_MOVE, direction);
}

static uint16_t signed_change(uint8_t amount, uint16_t size, uint8_t shift) {
    bool negative = (amount & 0x80u) != 0u;
    uint8_t distance = negative ? (uint8_t)(0u - amount) : amount;
    uint16_t change = (uint16_t)((uint32_t)distance * size >> shift);
    return negative ? (uint16_t)(0u - change) : change;
}

static void begin_track(const Voice *v, uint16_t track, uint8_t pan) {
    voice_set_word(v, TRACK_LOW, TRACK_HIGH, track);
    voice_set(v, MOTION, MOTION_RESTART_WAVE);
    voice_set(v, RELEASE, FIRST_RELEASE);
    voice_set(v, PAN, pan);
}

void driver_play_song(Sound *s, uint16_t tracks) {
    stop_music(s);
    set_word(s, TEMPO_CHANGE, 0u);
    set_word(s, PITCH_CHANGE, 0u);
    set(s, SONG_TRANSPOSE, 0u);
    set(s, SONG_VOLUME, 0xFFu);
    end_fade(s);
    for (uint8_t i = VOICES; i-- > 0u; tracks = (uint16_t)(tracks + 2u)) {
        Voice v = music_voice(s, i);
        uint16_t track = get_address(s, tracks);
        if (get(s, track) != TRACK_END) {
            begin_track(&v, track, CENTRE);
        }
    }
}

static void clear_effect_voice(const Voice *v) {
    for (uint16_t field = TIME_LEFT_LOW; field + v->slot < 0x0200u + EFFECT_TIMES_END; field = (uint16_t)(field + VOICES)) {
        voice_set(v, field, 0u);
    }
    for (uint16_t field = 0u; field + v->slot < EFFECT_FIELDS_END; field = (uint16_t)(field + VOICES)) {
        voice_set(v, (uint16_t)(MOTION + field), 0u);
        voice_set(v, (uint16_t)(TRACK_LOW + field), 0u);
    }
}

static void take_voice(const Voice *v, uint16_t track, uint8_t priority) {
    Sound *s = v->s;
    add_bits(s, EFFECT_VOICES, v->mask);
    keep_bits(s, EFFECT_ECHO, (uint8_t)~v->mask);
    keep_bits(s, MUSIC_KEYS_ON, (uint8_t)~v->mask);
    clear_effect_voice(v);
    driver_silence(v);
    add_bits(s, EFFECT_KEYS_OFF, v->mask);
    voice_set(v, EFFECT_PRIORITY, priority);
    begin_track(v, track, (uint8_t)(s->in[1] + CENTRE));
}

static void play_effect(Sound *s, uint8_t number) {
    uint8_t count = get(s, EFFECT_COUNT);
    if (count == 0u) {
        return;
    }
    uint16_t effect = get_address(s, (uint16_t)(EFFECT_POINTERS + number % count * 2u));
    if (effect == 0u) {
        return;
    }
    uint8_t priority = get(s, effect);
    uint16_t tracks = (uint16_t)(effect + 1u);
    if (priority == 0u) {
        driver_play_song(s, tracks);
        return;
    }
    for (uint8_t i = VOICES; i-- > 0u; tracks = (uint16_t)(tracks + 2u)) {
        Voice v = effect_voice(s, i);
        uint16_t track = get_address(s, tracks);
        if (get(s, track) != TRACK_END && priority >= voice_get(&v, EFFECT_PRIORITY)) {
            take_voice(&v, track, priority);
        }
    }
}

static void run_command(Sound *s, uint8_t command) {
    switch (command) {
    case STOP_ALL:
        driver_stop_all(s);
        break;
    case STOP_EFFECTS:
        stop_effects(s);
        break;
    case STOP_MUSIC:
        stop_music(s);
        break;
    case PAUSE_MUSIC:
        pause_music(s);
        break;
    case RESUME_MUSIC:
        resume_music(s);
        break;
    case FADE_IN:
        begin_fade(s, MOVE_UP);
        break;
    case FADE_OUT:
        begin_fade(s, MOVE_DOWN);
        break;
    case STEREO:
        keep_bits(s, MODE, (uint8_t)~MODE_MONO);
        driver_set_stereo_levels(s);
        break;
    case MONO:
        add_bits(s, MODE, MODE_MONO);
        driver_set_mono_levels(s);
        break;
    case LOAD:
    case LOAD_AND_PLAY:
        driver_begin_upload(s);
        break;
    case PLAY_AGAIN:
        driver_play_song(s, SONG_TRACKS);
        break;
    case CHANGE_TEMPO:
        set_word(s, TEMPO_CHANGE, signed_change(s->in[1], TEMPO_SCALE, 8u));
        break;
    case CHANGE_PITCH:
        set_word(s, PITCH_CHANGE, signed_change(s->in[1], PITCH_SCALE, 0u));
        break;
    case RAISE_MUSIC:
        move_music_level(s, MOVE_UP);
        break;
    case LOWER_MUSIC:
        move_music_level(s, MOVE_DOWN);
        break;
    default:
        play_effect(s, command);
        break;
    }
}

static void finish_command(Sound *s) {
    s->answer(s->owner, 2u, get(s, COMMANDS_DONE));
    s->answer(s->owner, 3u, s->command);
}

bool sound_command(Sound *s, uint8_t command) {
    s->command = command;
    s->ram[COMMANDS_DONE]++;
    run_command(s, command);
    if (driver_is_receiving(s)) {
        return true;
    }
    finish_command(s);
    return false;
}

bool sound_receive(Sound *s) {
    if (!driver_is_receiving(s)) {
        return false;
    }
    driver_receive(s);
    if (driver_is_receiving(s)) {
        return true;
    }
    if (s->command == LOAD_AND_PLAY) {
        driver_play_song(s, SONG_TRACKS);
    }
    finish_command(s);
    return false;
}
