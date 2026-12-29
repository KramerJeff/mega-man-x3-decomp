#include "console.h"

#include <stdlib.h>

#include "draw_lines.h"

#define LOROM 1
#define ROM_BYTES 0x200000u
#define SOUND_PORTS 0x2140u
#define SOUND_CYCLES_A_READ 16
#define BLANKING 0x4212u

static uint8_t read_held(Console *console, uint32_t address) {
    static const uint8_t blanking[] = {0x00u, 0x40u, 0x80u, 0xC0u};
    Snes *snes = console->snes;
    if ((address & 0x40FFFCu) == SOUND_PORTS) {
        apu_runCycles(snes->apu, SOUND_CYCLES_A_READ);
        return snes->apu->outPorts[address & 3u];
    }
    if ((address & 0x40FFFFu) == BLANKING) {
        return blanking[console->polls++ & 3u];
    }
    return snes_cpuRead(snes, address);
}

static uint8_t read_memory(void *mem, uint32_t address) {
    Console *console = mem;
    uint8_t value = console->is_held ? read_held(console, address) : snes_cpuRead(console->snes, address);
    if (console->facts) {
        facts_read(console->facts, address, value);
    }
    return value;
}

static void write_memory(void *mem, uint32_t address, uint8_t value) {
    Console *console = mem;
    if (console->facts) {
        facts_store(console->facts, console->snes, address, value);
    }
    if (console->is_held) {
        console->snes->apuCatchupCycles = 0.0;
    }
    snes_cpuWrite(console->snes, address, value);
}

static void idle_memory(void *mem, bool waiting) {
    snes_cpuIdle(((Console *)mem)->snes, waiting);
}

Console *console_new(const uint8_t *rom, uint32_t rom_size) {
    Console *console = calloc(1u, sizeof(*console));
    if (!console || rom_size != ROM_BYTES) {
        free(console);
        return NULL;
    }
    console->snes = snes_init();
    cart_load(console->snes->cart, LOROM, (uint8_t *)rom, (int)ROM_BYTES, 0);
    Cpu *cpu = console->snes->cpu;
    cpu->mem = console;
    cpu->read = read_memory;
    cpu->write = write_memory;
    cpu->idle = idle_memory;
    snes_reset(console->snes, true);
    return console;
}

void console_free(Console *console) {
    snes_free(console->snes);
    facts_free(console->facts);
    free(console);
}

void console_opcode(Console *console) {
    Cpu *cpu = console->snes->cpu;
    if (!console->facts) {
        cpu_runOpcode(cpu);
        return;
    }
    facts_op(console->facts, cpu);
    cpu_runOpcode(cpu);
    facts_op_done(console->facts, cpu);
}

static void run_logged(Console *console) {
    Snes *snes = console->snes;
    while (snes->inVblank) {
        console_opcode(console);
    }
    uint32_t frame = snes->frames;
    while (!snes->inVblank && frame == snes->frames) {
        console_opcode(console);
    }
}

void console_frame(Console *console, uint32_t buttons, bool draw) {
    draw_lines = draw;
    console->snes->input1->currentState = (uint16_t)buttons;
    if (console->facts) {
        run_logged(console);
    } else {
        snes_runFrame(console->snes);
    }
}

uint8_t *console_ram(Console *console) {
    return console->snes->ram;
}

uint16_t *console_vram(Console *console) {
    return console->snes->ppu->vram;
}

uint16_t *console_cgram(Console *console) {
    return console->snes->ppu->cgram;
}

uint16_t *console_oam(Console *console) {
    return console->snes->ppu->oam;
}

void console_picture(Console *console, uint8_t *pixels) {
    snes_setPixels(console->snes, pixels);
}

uint32_t console_save(Console *console, uint8_t *data) {
    return (uint32_t)snes_saveState(console->snes, data);
}

bool console_load(Console *console, uint8_t *data, uint32_t size) {
    return snes_loadState(console->snes, data, (int)size);
}

bool console_log(Console *console) {
    Board *board = (Board *)console->snes->cart;
    console->facts = facts_new(board->cart.rom, console->snes->ram);
    if (!console->facts) {
        return false;
    }
    board->cx4_seen = facts_cx4(console->facts);
    board->chip.seen = board->cx4_seen;
    return true;
}

bool console_write_facts(Console *console, const char *path) {
    return facts_write(console->facts, path);
}
