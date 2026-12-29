#include <stdlib.h>
#include <string.h>

#include "draw_lines.h"
#include "play.h"

#define RAM_BYTES 0x20000u
#define SOUND_QUEUE 0x09A2u
#define MOST_SAID 12u
#define MOST_EVENTS 16u

static bool is_compared(uint32_t at) {
    bool is_stack = at >= 0x0100u && at < 0x0300u;
    bool is_saved_stack = at >= 0x30u && at < 0xA0u && ((at & 0x0Fu) == 4u || (at & 0x0Fu) == 5u);
    return at >= 0x20u && !is_stack && !is_saved_stack;
}

static bool is_unused_parameter(const uint8_t *ram, uint32_t at) {
    uint8_t command = ram[at - 1u];
    bool is_queue = at > SOUND_QUEUE && at < SOUND_QUEUE + 32u && ((at - SOUND_QUEUE) & 1u) != 0u;
    return is_queue && command >= 0xF0u && command < 0xFCu && command != 0xF5u && command != 0xF6u;
}

static uint32_t differ(Play *play, const char *what, const void *want, const void *got, uint32_t bytes, bool is_ram) {
    const uint8_t *w = want;
    const uint8_t *g = got;
    uint32_t found = 0u;
    if (memcmp(w, g, bytes) == 0) {
        return 0u;
    }
    for (uint32_t i = 0u; i < bytes; i++) {
        if (w[i] != g[i] && (!is_ram || (is_compared(i) && !is_unused_parameter(w, i))) && found++ < MOST_SAID) {
            say(play->message, " %s %05X is %02X not %02X;", what, i, g[i], w[i]);
        }
    }
    return found;
}

static void copy_saved_stacks(Play *play) {
    const Snes *rom = play->rom.console->snes;
    for (uint32_t slot = 0u; slot < TASK_SLOTS; slot++) {
        uint32_t at = rom->cpu->dp + 0x30u + slot * 0x10u;
        uint32_t stack = rom->ram[at + 4u] | ((uint32_t)rom->ram[at + 5u] << 8);
        if (rom->ram[at] == 2u && stack >= 0x0100u && stack < 0x0300u) {
            memcpy(&play->c.console->snes->ram[at + 4u], &rom->ram[at + 4u], 2u);
        }
    }
}

static bool compare(Play *play) {
    copy_saved_stacks(play);
    const Snes *want = play->rom.console->snes;
    const Snes *got = play->c.console->snes;
    const Ppu *w = want->ppu;
    const Ppu *g = got->ppu;
    uint32_t found = differ(play, "RAM", want->ram, got->ram, RAM_BYTES, true);
    found += differ(play, "VRAM", w->vram, g->vram, sizeof(w->vram), false);
    found += differ(play, "CGRAM", w->cgram, g->cgram, sizeof(w->cgram), false);
    found += differ(play, "OAM", w->oam, g->oam, sizeof(w->oam), false);
    found += differ(play, "high OAM", w->highOam, g->highOam, sizeof(w->highOam), false);
    found += differ(play, "Cx4 RAM", ((const Board *)want->cart)->chip.ram, ((const Board *)got->cart)->chip.ram, CX4_RAM_BYTES, false);
    if (want->cpu->dp != play->c.game.dp || want->cpu->db != play->c.game.db) {
        say(play->message, " D and DB are %04X %02X not %04X %02X;", play->c.game.dp, play->c.game.db, want->cpu->dp, want->cpu->db);
        found++;
    }
    return found == 0u;
}

static void match_sound(Play *play, int more) {
    Snes *rom = play->rom.console->snes;
    Snes *c = play->c.console->snes;
    uint32_t end = rom->apu->cycles;
    if (play->verify && (int32_t)(rom->apu->cycles - c->apu->cycles) < 0) {
        end = c->apu->cycles;
    }
    run_sound_to(rom, end + (uint32_t)more);
    run_sound_to(c, end + (uint32_t)more);
}

static bool step(Play *play, Event *event, Timing timing) {
    *event = c_side_next(&play->c, timing);
    if (play->c.failed) {
        return false;
    }
    if (!play->verify) {
        sound_host_run(&play->c.sound, *event == EVENT_IRQ ? 0u : SOUND_CYCLES_A_FRAME);
        return true;
    }
    Event wanted = rom_side_next(&play->rom, timing, play->message);
    if (wanted != *event) {
        say(play->message, " the C game had event %d, the ROM %d;", (int)*event, (int)wanted);
        return false;
    }
    match_sound(play, *event == EVENT_IRQ ? 0 : SOUND_CYCLES_A_FRAME);
    return compare(play);
}

void play_free(Play *play) {
    c_side_close(&play->c);
    if (play->verify) {
        console_free(play->rom.console);
    }
    free(play);
}

Play *play_new(const uint8_t *rom, uint32_t rom_size, bool verify) {
    Play *play = calloc(1u, sizeof(*play));
    play->verify = verify;
    draw_lines = false;
    if (verify && !rom_side_open(&play->rom, rom, rom_size, play->message)) {
        return play;
    }
    if (c_side_open(&play->c, rom, rom_size, !verify, play->message) && verify) {
        match_sound(play, 0);
        compare(play);
    }
    return play;
}

static bool begin(Play *play, uint32_t buttons, bool draw) {
    if (play->message[0] != '\0') {
        return false;
    }
    draw_lines = draw;
    play->c.console->snes->input1->currentState = (uint16_t)buttons;
    if (play->verify) {
        play->rom.console->snes->input1->currentState = (uint16_t)buttons;
    }
    return true;
}

bool play_frame(Play *play, uint32_t buttons, bool draw) {
    Event event = EVENT_NONE;
    if (!begin(play, buttons, draw)) {
        return false;
    }
    for (uint32_t i = 0u; i < MOST_EVENTS && event != EVENT_NMI && event != EVENT_VBLANK; i++) {
        if (!step(play, &event, (Timing){STEP_PLAYED, 0u})) {
            return false;
        }
    }
    play->frame++;
    return true;
}

bool play_step(Play *play, uint32_t buttons, uint32_t kind, uint32_t cut, bool draw) {
    const uint8_t *ram = play->c.console->snes->ram;
    Event event = EVENT_NONE;
    if (!begin(play, buttons, draw)) {
        return false;
    }
    for (uint32_t i = 0u; i < MOST_EVENTS; i++) {
        if (!step(play, &event, (Timing){(StepKind)kind, cut})) {
            return false;
        }
        if (event == EVENT_NMI || (event == EVENT_IRQ && (ram[SPLIT_COUNT] & 1u) != 0u)) {
            play->frame++;
            return true;
        }
    }
    say(play->message, "no interrupt starts a frame;");
    return false;
}

const char *play_message(const Play *play) {
    return play->message;
}

uint8_t *play_ram(Play *play, bool rom) {
    return rom ? play->rom.console->snes->ram : play->c.console->snes->ram;
}

void play_picture(Play *play, uint8_t *pixels) {
    console_picture(play->c.console, pixels);
}

void play_sound(const Play *play, int16_t *samples, uint32_t count) {
    dsp_getSamples(play->c.console->snes->apu->dsp, samples, (int)count);
}

bool play_is_c_sound(const Play *play) {
    return play->c.sound.is_c;
}
