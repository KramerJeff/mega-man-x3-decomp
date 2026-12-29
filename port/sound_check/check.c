#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "apu.h"
#include "console.h"
#include "draw_lines.h"
#include "sound.h"

#define RAM_BYTES 0x10000u
#define MOST_WRITES 4096u
#define MESSAGE_BYTES 1024u
#define MOST_OPCODES 200000u
#define DRIVER_AT 0x02C0u
#define DRIVER_END 0x0DA0u
#define MAIN_LOOP 0x02F9u
#define FIRST_TRACK 0x0DD0u
#define TICK 0x0308u
#define COMMAND 0x0475u
#define COMMAND_END 0x048Cu
#define STACK_LOW 0x0190u
#define STACK_TOP 0x01CFu
#define CHIP_ADDRESS 0xF2u
#define CHIP_DATA 0xF3u
#define PORTS 0xF4u
#define DATA_PORT 0xF5u

enum { START, TICKS, COMMANDS, UPLOADS, KINDS };

typedef struct {
    uint8_t place;
    uint8_t value;
} Write;

typedef struct {
    uint32_t count;
    uint32_t answers;
    Write writes[MOST_WRITES];
    Write answered[MOST_WRITES];
} Log;

typedef struct {
    uint32_t same;
    uint32_t different;
    uint32_t outside;
    char message[MESSAGE_BYTES];
} Tally;

typedef struct {
    uint8_t want[RAM_BYTES];
    uint8_t got[RAM_BYTES];
    uint8_t chip[128];
    uint8_t in[4];
    uint8_t chip_address;
    uint8_t covered[RAM_BYTES];
    bool left_code;
    bool in_tick;
    Spc *spc;
    Sound sound;
    Log original;
    Log port;
    Tally tallies[KINDS];
    Console *console;
    bool uploading;
    uint32_t frame;
} Checker;

static void add(Write *list, uint32_t *count, uint8_t place, uint8_t value) {
    if (*count < MOST_WRITES) {
        list[*count] = (Write){place, value};
    }
    (*count)++;
}

static uint8_t box_read(void *owner, uint16_t at) {
    Checker *c = owner;
    if (c->in_tick && at >= 0xF0u && at <= 0xFFu && at != CHIP_ADDRESS && at != CHIP_DATA) {
        c->left_code = true;
    }
    if (at >= PORTS && at < PORTS + 4u) {
        return c->in[at - PORTS];
    }
    if (at == CHIP_ADDRESS) {
        return c->chip_address;
    }
    if (at == CHIP_DATA) {
        return c->chip[c->chip_address & 0x7Fu];
    }
    return c->want[at];
}

static void box_write(void *owner, uint16_t at, uint8_t value) {
    Checker *c = owner;
    if (at == CHIP_ADDRESS) {
        c->chip_address = value;
    } else if (at == CHIP_DATA) {
        add(c->original.writes, &c->original.count, c->chip_address, value);
    } else if (at >= PORTS && at < PORTS + 4u) {
        add(c->original.answered, &c->original.answers, (uint8_t)(at - PORTS), value);
    } else if (at < 0xF0u || at > 0xFFu) {
        c->want[at] = value;
        if (at >= DRIVER_AT && at < DRIVER_END) {
            c->left_code = true;
        }
    }
}

static void box_idle(void *owner, bool waiting) {
    (void)owner;
    (void)waiting;
}

static void port_write(void *owner, uint8_t reg, uint8_t value) {
    Checker *c = owner;
    add(c->port.writes, &c->port.count, reg, value);
}

static uint8_t port_read(void *owner, uint8_t reg) {
    return ((Checker *)owner)->chip[reg & 0x7Fu];
}

static void port_answer(void *owner, uint8_t port, uint8_t value) {
    Checker *c = owner;
    add(c->port.answered, &c->port.answers, port, value);
}

static void say(Tally *tally, const char *format, ...) {
    size_t used = strlen(tally->message);
    va_list items;
    va_start(items, format);
    vsnprintf(tally->message + used, MESSAGE_BYTES - used, format, items);
    va_end(items);
}

static bool is_scratch(uint32_t at) {
    return (at >= 0xA0u && at <= 0xAFu) || at == 0xB3u || at == 0xC4u || (at >= 0xF0u && at <= 0xFFu) || (at >= STACK_LOW && at <= STACK_TOP);
}

static uint32_t compare_writes(const Write *want, uint32_t wanted, const Write *got, uint32_t given, const char *what, Tally *tally) {
    uint32_t most = wanted > given ? wanted : given;
    for (uint32_t i = 0u; i < most && i < MOST_WRITES; i++) {
        bool same = i < wanted && i < given && want[i].place == got[i].place && want[i].value == got[i].value;
        if (!same) {
            if (tally) {
                say(tally, " %s %u of %u is", what, i, wanted);
                if (i < given) {
                    say(tally, " %02X=%02X", got[i].place, got[i].value);
                } else {
                    say(tally, " missing");
                }
                if (i < wanted) {
                    say(tally, " not %02X=%02X;", want[i].place, want[i].value);
                } else {
                    say(tally, " not wanted;");
                }
            }
            return 1u;
        }
    }
    return 0u;
}

static uint32_t compare(const Checker *c, const uint8_t *want, uint32_t skip_from, uint32_t skip_to, Tally *tally) {
    uint32_t found = 0u;
    for (uint32_t at = 0u; at < RAM_BYTES; at++) {
        if (want[at] != c->got[at] && !is_scratch(at) && (at < skip_from || at >= skip_to)) {
            found++;
            if (tally && found < 9u) {
                say(tally, " %04X is %02X not %02X;", at, c->got[at], want[at]);
            }
        }
    }
    found += compare_writes(c->original.writes, c->original.count, c->port.writes, c->port.count, "chip write", tally);
    found += compare_writes(c->original.answered, c->original.answers, c->port.answered, c->port.answers, "answer", tally);
    return found;
}

static void judge(Checker *c, uint32_t kind, const uint8_t *want, uint32_t skip_from, uint32_t skip_to, uint32_t note) {
    Tally *tally = &c->tallies[kind];
    if (compare(c, want, skip_from, skip_to, NULL) == 0u) {
        tally->same++;
        return;
    }
    if (tally->different++ == 0u) {
        say(tally, "frame %u, given %06X:", c->frame, note);
        compare(c, want, skip_from, skip_to, tally);
    }
}

static void clear_logs(Checker *c) {
    c->original.count = c->original.answers = 0u;
    c->port.count = c->port.answers = 0u;
}

static bool run_original(Checker *c, uint16_t from, uint16_t to, uint8_t a) {
    Spc *spc = c->spc;
    c->left_code = false;
    spc->resetWanted = false;
    spc->stopped = false;
    spc->p = false;
    spc->a = a;
    spc->sp = (uint8_t)STACK_TOP;
    spc->pc = from;
    for (uint32_t i = 0u; i < MOST_OPCODES; i++) {
        if (i > 0u && spc->pc == to && spc->sp == (uint8_t)STACK_TOP) {
            return !c->left_code;
        }
        if (spc->pc < DRIVER_AT || spc->pc >= DRIVER_END) {
            return false;
        }
        c->covered[spc->pc] = 1u;
        spc_runOpcode(spc);
    }
    return false;
}

static void match(Checker *c) {
    memcpy(c->got, c->want, RAM_BYTES);
}

void sc_start(Checker *c) {
    clear_logs(c);
    if (!run_original(c, DRIVER_AT, MAIN_LOOP, 0u)) {
        c->tallies[START].outside++;
        return;
    }
    sound_start(&c->sound);
    judge(c, START, c->want, 0u, 0u, 0u);
    match(c);
}

static void push_return(Checker *c) {
    c->want[STACK_TOP] = (uint8_t)(MAIN_LOOP >> 8);
    c->want[STACK_TOP - 1u] = (uint8_t)MAIN_LOOP;
}

static bool has_stray_track(const Checker *c) {
    for (uint32_t i = 0u; i < 16u; i++) {
        uint32_t at = i < 8u ? i : i + 0x48u;
        uint32_t track = c->want[at] | ((uint32_t)c->want[at + 8u] << 8);
        if (track != 0u && track < FIRST_TRACK) {
            return true;
        }
    }
    return false;
}

bool sc_tick(Checker *c) {
    clear_logs(c);
    push_return(c);
    bool is_stray = has_stray_track(c);
    c->in_tick = true;
    bool is_done = run_original(c, TICK, MAIN_LOOP, 0u);
    c->in_tick = false;
    if (!is_done || is_stray || has_stray_track(c)) {
        c->tallies[TICKS].outside++;
        return false;
    }
    sound_tick(&c->sound);
    judge(c, TICKS, c->want, 0u, 0u, 0u);
    match(c);
    return true;
}

bool sc_command(Checker *c, uint32_t command, uint32_t first, uint32_t second, uint32_t third) {
    clear_logs(c);
    push_return(c);
    c->in[0] = (uint8_t)command;
    c->in[1] = (uint8_t)first;
    c->in[2] = (uint8_t)second;
    c->in[3] = (uint8_t)third;
    if (!run_original(c, COMMAND, COMMAND_END, (uint8_t)command)) {
        c->tallies[COMMANDS].outside++;
        return false;
    }
    memcpy(c->sound.in, c->in, 4u);
    sound_command(&c->sound, (uint8_t)command);
    judge(c, COMMANDS, c->want, 0u, 0u, command << 16 | first << 8 | second);
    match(c);
    return true;
}

void sc_load(Checker *c, const uint8_t *ram) {
    memcpy(c->want, ram, RAM_BYTES);
    match(c);
}

void sc_poke(Checker *c, uint32_t at, uint32_t value) {
    c->want[at & 0xFFFFu] = (uint8_t)value;
    c->got[at & 0xFFFFu] = (uint8_t)value;
}

uint32_t sc_peek(const Checker *c, uint32_t at) {
    return c->want[at & 0xFFFFu];
}

static void take_state(Checker *c, const Apu *apu) {
    memcpy(c->want, apu->ram, RAM_BYTES);
    match(c);
    for (uint32_t i = 0u; i < 128u; i++) {
        c->chip[i] = dsp_read(apu->dsp, (uint8_t)i);
    }
    memcpy(c->in, apu->inPorts, 4u);
    memcpy(c->sound.in, apu->inPorts, 4u);
}

static void end_upload(Checker *c, const Apu *apu) {
    uint32_t from = (uint32_t)dsp_read(apu->dsp, 0x6Du) << 8;
    uint32_t bytes = (uint32_t)(dsp_read(apu->dsp, 0x7Du) & 0x0Fu) << 11;
    c->uploading = false;
    judge(c, UPLOADS, apu->ram, from, from + (bytes ? bytes : 4u), c->sound.command);
}

static uint8_t live_read(void *owner, uint16_t at) {
    Checker *c = owner;
    Apu *apu = c->console->snes->apu;
    uint8_t value = apu_spcRead(apu, at);
    bool fetch = apu->spc->pc == (uint16_t)(at + 1u);
    if (fetch && at == TICK) {
        take_state(c, apu);
        sc_tick(c);
    } else if (fetch && at == DRIVER_AT) {
        take_state(c, apu);
        sc_start(c);
    } else if (fetch && at == COMMAND) {
        uint8_t command = apu->spc->a;
        take_state(c, apu);
        if (command == 0xF9u || command == 0xFAu) {
            clear_logs(c);
            c->uploading = true;
            sound_command(&c->sound, command);
        } else {
            sc_command(c, command, c->in[1], c->in[2], c->in[3]);
        }
    } else if (c->uploading && fetch && at == COMMAND_END) {
        end_upload(c, apu);
    } else if (c->uploading && at == DATA_PORT) {
        memcpy(c->sound.in, apu->inPorts, 4u);
        sound_receive(&c->sound);
    }
    return value;
}

static void live_write(void *owner, uint16_t at, uint8_t value) {
    Checker *c = owner;
    Apu *apu = c->console->snes->apu;
    if (c->uploading && at == CHIP_DATA) {
        add(c->original.writes, &c->original.count, apu->dspAdr, value);
    }
    if (c->uploading && at >= PORTS && at < PORTS + 4u) {
        add(c->original.answered, &c->original.answers, (uint8_t)(at - PORTS), value);
    }
    apu_spcWrite(apu, at, value);
}

static void live_idle(void *owner, bool waiting) {
    apu_spcIdle(((Checker *)owner)->console->snes->apu, waiting);
}

Checker *sc_new(void) {
    Checker *c = calloc(1u, sizeof(*c));
    c->spc = spc_init(c, box_read, box_write, box_idle);
    spc_reset(c->spc, true);
    c->sound = (Sound){.ram = c->got, .owner = c, .write_chip = port_write, .read_chip = port_read, .answer = port_answer};
    return c;
}

void sc_watch(Checker *c, const uint8_t *rom, uint32_t rom_size) {
    draw_lines = false;
    c->console = console_new(rom, rom_size);
    Spc *spc = c->console->snes->apu->spc;
    spc->mem = c;
    spc->read = live_read;
    spc->write = live_write;
    spc->idle = live_idle;
}

uint8_t *sc_work_ram(const Checker *c) {
    return c->console->snes->ram;
}

void sc_frame(Checker *c, uint32_t buttons) {
    console_frame(c->console, buttons, false);
    c->frame++;
}

void sc_free(Checker *c) {
    if (c->console) {
        console_free(c->console);
    }
    spc_free(c->spc);
    free(c);
}

void sc_tally(const Checker *c, uint32_t kind, uint32_t *counts, char *message) {
    const Tally *tally = &c->tallies[kind];
    counts[0] = tally->same;
    counts[1] = tally->different;
    counts[2] = tally->outside;
    memcpy(message, tally->message, MESSAGE_BYTES);
}

const uint8_t *sc_covered(const Checker *c) {
    return c->covered;
}
