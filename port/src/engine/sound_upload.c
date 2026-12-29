#include "engine/hardware.h"

#define SOUND_QUEUE_BYTES 0x20u
#define QUEUE_PLACE 0x1Eu
#define SOUND_BANK 0x09u
#define DRIVER_READY 0xBBAAu
#define UPLOAD_START 0xCCu
#define LOAD_SONG 0xFAu
#define UPLOAD_COMMAND 0x02u
#define LOAD_SAMPLES 0xF9u
#define FADE_IN_SONG 0xF5u
#define FADE_OUT_SONG 0xF6u
#define STOP_ALL 0xF0u
#define RAISE_MUSIC 0xFEu
#define LOWER_MUSIC 0xFFu
#define FIRST_SONG 0x10u
#define NO_MORE_SAMPLES 0xFFu
#define FADE_TIME 0x04u

typedef struct {
    uint8_t bank;
    uint16_t at;
} SoundData;

static uint8_t next_byte(Game *g, SoundData *data) {
    uint8_t value = rom8(g, ((uint32_t)data->bank << 16) | 0x8000u | data->at);
    data->at++;
    if (data->at >= 0x8000u) {
        data->at = 0u;
        data->bank++;
    }
    return value;
}

static uint16_t next_word(Game *g, SoundData *data) {
    uint8_t low = next_byte(g, data);
    return (uint16_t)(low | (next_byte(g, data) << 8));
}

static void wait_for_port(Game *g, uint32_t port, uint8_t value) {
    while (reg_read8(g, port) != value) {
        wait_a_little(g);
    }
}

static uint8_t send_block(Game *g, SoundData *data, uint16_t size) {
    uint8_t count = 0u;
    reg_write16(g, APUIO0, (uint16_t)(next_byte(g, data) << 8));
    for (uint16_t left = (uint16_t)(size - 1u); left != 0u; left--) {
        uint8_t value = next_byte(g, data);
        wait_for_port(g, APUIO0, count);
        count++;
        reg_write16(g, APUIO0, (uint16_t)((value << 8) | count));
    }
    wait_for_port(g, APUIO0, count);
    count = (uint8_t)(count + 4u);
    return count != 0u ? count : 4u;
}

static uint16_t send_blocks(Game *g, SoundData *data) {
    uint8_t signal = UPLOAD_START;
    uint16_t size;
    uint16_t target;
    do {
        size = next_word(g, data);
        target = next_word(g, data);
        reg_write8(g, APUIO3, high_byte(target));
        reg_write8(g, APUIO2, (uint8_t)target);
        reg_write8(g, APUIO1, size != 0u ? 1u : 0u);
        reg_write8(g, APUIO0, signal);
        wait_for_port(g, APUIO0, signal);
        if (size != 0u) {
            signal = send_block(g, data, size);
        }
    } while (size != 0u);
    return target;
}

static void send_command(Game *g, uint8_t command) {
    if (command != LOAD_SAMPLES && command != LOAD_SONG) {
        crash_loop(g);
    }
    reg_write8(g, APUIO0, command);
}

static void ask_for_upload(Game *g, uint8_t command) {
    for (uint32_t i = 0u; i < SOUND_QUEUE_BYTES; i++) {
        set_ram8(g, WRAM_SOUND_QUEUE + i, 0u);
    }
    set_ram8(g, WRAM_SOUND_QUEUE_END, 0u);
    set_ram8(g, WRAM_SOUND_QUEUE_START, 0u);
    wait_for_port(g, APUIO2, ram8(g, WRAM_SOUND_COUNTER));
    send_command(g, command);
}

ROUTINE(sound_upload) {
    uint8_t command = (uint8_t)g->y;
    uint32_t entry = (g->a & 0xFFu) * 3u;
    SoundData data = {
        .bank = (uint8_t)(rom8(g, SOUND_UPLOAD_DATA + entry + 2u) + SOUND_BANK),
        .at = rom16(g, SOUND_UPLOAD_DATA + entry) & 0x7FFFu,
    };
    set_ram8(g, UPLOAD_COMMAND, command);
    if (entry != 0u) {
        ask_for_upload(g, command);
    }
    while (reg_read16(g, APUIO0) != DRIVER_READY) {
        send_command(g, command);
        wait_a_little(g);
    }
    g->a = (uint16_t)((send_blocks(g, &data) & 0xFF00u) | 1u);
    set_ram8(g, WRAM_SOUND_COUNTER, 1u);
    g->x = 0u;
    g->y = (uint8_t)data.at;
}

ROUTINE(sound_play_song_long) {
    uint16_t page = g->dp;
    g->dp = 0u;
    sound_play_song(g);
    g->dp = page;
}

ROUTINE(sound_play_song) {
    if ((ram8(g, WRAM_PROGRESS_FLAGS) & 3u) != 0u) {
        return;
    }
    uint8_t value_2 = rom8(g, RAM_IRQ_STUB - 2u + (uint8_t)g->a);
    uint8_t value = 0u;
    if (rom8(g, SOUND_PLAY_SONG_DATA + value_2) == 0u) {
        if ((uint8_t)g->x == ram8(g, 0xFFFDu)) {
            set_a8(g, 0xFBu);
            sound_queue(g);
            return;
        }
        value = (uint8_t)g->x;
    } else {
        g->y = value_2;
        sound_load_samples(g);
        value = rom8(g, SOUND_PLAY_SONG_DATA + value_2);
    }
    set_ram8(g, 0xFFFDu, value);
    set_a8(g, value);
    g->y = 0x00FAu;
    sound_upload(g);
}

static uint8_t load_song_samples(Game *g, uint8_t song) {
    uint8_t record = rom8(g, SOUND_PLAY_SONG_DATA - FIRST_SONG + song);
    uint8_t number = rom8(g, SOUND_PLAY_SONG_DATA + record);
    if (number != 0u) {
        g->y = record;
        sound_load_samples(g);
    }
    return number;
}

ROUTINE(sound_load_samples) {
    uint8_t at = (uint8_t)g->y;
    uint8_t number;
    while ((number = rom8(g, SOUND_LOAD_SAMPLES_DATA + at)) != NO_MORE_SAMPLES) {
        set_a8(g, number);
        g->y = LOAD_SAMPLES;
        sound_upload(g);
        at++;
    }
}

ROUTINE(sound_upload_long) {
    uint16_t page = g->dp;
    g->dp = 0u;
    g->y = LOAD_SAMPLES;
    sound_upload(g);
    g->dp = page;
}

ROUTINE(sound_load_samples_fade_in_long) {
    uint16_t page = g->dp;
    g->dp = 0u;
    set_obj8(g, FADE_TIME, (uint8_t)g->y);
    sound_load_samples_fade_in(g);
    g->dp = page;
}

ROUTINE(sound_load_samples_fade_in) {
    uint8_t other = (uint8_t)g->x;
    uint8_t number = load_song_samples(g, (uint8_t)g->a);
    set_ram8(g, WRAM_SONG, number != 0u ? number : other);
    g->y = obj8(g, FADE_TIME);
    set_a8(g, FADE_IN_SONG);
    sound_queue_with(g);
}

static void queue_music_command(Game *g, uint8_t command) {
    set_a8(g, command);
    g->y &= 0xFFu;
    sound_queue_with(g);
}

ROUTINE(sound_lower_music) {
    queue_music_command(g, LOWER_MUSIC);
}

ROUTINE(sound_raise_music) {
    queue_music_command(g, RAISE_MUSIC);
}

ROUTINE(sound_fade_out) {
    queue_music_command(g, FADE_OUT_SONG);
}

ROUTINE(sound_stop_all) {
    queue_music_command(g, STOP_ALL);
}

static uint8_t add_to_queue(Game *g, uint8_t command, uint8_t value) {
    uint8_t at = ram8(g, WRAM_SOUND_QUEUE_END);
    set_ram8(g, WRAM_SOUND_QUEUE + at, command);
    set_ram8(g, WRAM_SOUND_QUEUE + 1u + at, value);
    at = (uint8_t)(at + 2u);
    set_ram8(g, WRAM_SOUND_QUEUE_END, at & QUEUE_PLACE);
    return at;
}

ROUTINE(sound_queue_long) {
    add_to_queue(g, (uint8_t)g->a, (uint8_t)g->y);
}

ROUTINE(sound_queue) {
    g->y = 0u;
    sound_queue_with(g);
}

ROUTINE(sound_queue_with) {
    g->x = add_to_queue(g, (uint8_t)g->a, (uint8_t)g->y);
    set_a8(g, g->x & QUEUE_PLACE);
}
