#include "play.h"

#include <stdio.h>
#include <string.h>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "chip.h"
#include "chip_registry.h"
#include "game.h"
#include "registry.h"

#define TASK_STACK_BYTES 0x100000u
#define START_DMA 0x420Bu
#define BLANKING 0x4212u
#define PROGRAM_BASE 0x09u

static void fail(CSide *side) {
    side->failed = true;
    for (;;) {
        SwitchToFiber(side->main);
    }
}

static void run_chip(CSide *side) {
    Board *board = (Board *)side->console->snes->cart;
    Cx4 *cx4 = &board->chip;
    uint32_t base = cx4->ports[PROGRAM_BASE] | ((uint32_t)cx4->ports[PROGRAM_BASE + 1u] << 8) | ((uint32_t)cx4->ports[PROGRAM_BASE + 2u] << 16);
    uint32_t address = base + cx4->page * 0x200u + cx4->pc * 2u;
    cx4->running = false;
    for (uint32_t i = 0u; i < chip_registry_count; i++) {
        if (chip_registry[i].address == address) {
            Chip chip = {.ram = cx4->ram, .rom = side->game.rom};
            memcpy(chip.r, cx4->general, sizeof(chip.r));
            chip_registry[i].run(&chip);
            memcpy(cx4->general, chip.r, sizeof(chip.r));
            return;
        }
    }
    say(side->message, "no C for the Cx4 job at $%06X;", address);
    fail(side);
}

static void run_dma(Snes *snes) {
    ChipTime time = chip_time(snes);
    do {
        snes_cpuIdle(snes, false);
        set_chip_time(snes, &time);
    } while (snes->dma->dmaState != 0);
}

static bool is_sound_port(uint32_t address) {
    return (address & 0x40FFFCu) == 0x2140u;
}

static uint8_t read_register(Game *g, uint32_t address) {
    CSide *side = g->host;
    Snes *snes = side->console->snes;
    if (is_sound_port(address)) {
        sound_host_run(&side->sound, SOUND_CYCLES_A_READ);
        return snes->apu->outPorts[address & 3u];
    }
    if ((address & 0x40FFFFu) == BLANKING) {
        return poll_blanking(&side->polls);
    }
    return snes_read(snes, address);
}

static void write_register(Game *g, uint32_t address, uint8_t value) {
    CSide *side = g->host;
    Snes *snes = side->console->snes;
    Cx4 *cx4 = &((Board *)snes->cart)->chip;
    snes->apuCatchupCycles = 0.0;
    snes_write(snes, address, value);
    if ((address & 0x40FFFFu) == START_DMA && value != 0u) {
        run_dma(snes);
    }
    cx4->dma_clocks = 0u;
    cx4->clocks = 0;
    if (cx4->running) {
        run_chip(side);
    }
}

static void call_missing(Game *g, uint32_t number) {
    CSide *side = g->host;
    say(side->message, "no C for the routine at $%06X;", registry[number].address);
    fail(side);
}

static void pass_time(Game *g) {
    (void)g;
}

typedef struct {
    CSide *side;
    uint16_t address;
} Start;

static Start starting;

static void __stdcall task_entry(void *param) {
    Start start = *(Start *)param;
    CSide *side = start.side;
    for (uint32_t i = 0u; i < registry_count; i++) {
        if (registry[i].address == start.address && registry[i].run) {
            registry[i].run(&side->game);
            say(side->message, "the task at $%04X returned;", start.address);
            fail(side);
        }
    }
    say(side->message, "no C for the task at $%04X;", start.address);
    fail(side);
}

void c_side_start_task(CSide *side, uint8_t slot, uint16_t address) {
    void **task = &side->tasks[slot >> 4];
    if (*task) {
        DeleteFiber(*task);
    }
    starting = (Start){side, address};
    *task = CreateFiber(TASK_STACK_BYTES, task_entry, &starting);
    SwitchToFiber(*task);
}

void c_side_resume_task(CSide *side, uint8_t slot) {
    SwitchToFiber(side->tasks[slot >> 4]);
}

void c_side_check_late(CSide *side) {
    if (side->cut != 0u && --side->cut == 0u) {
        set_ram8(&side->game, FRAME_FLAG, NMI_DONE);
        side->is_cut = true;
    }
}

void c_side_pause_task(CSide *side) {
    if (side->is_cut) {
        side->is_cut = false;
        set_ram8(&side->game, FRAME_FLAG, 0u);
    }
    SwitchToFiber(side->loop);
}

void c_side_wait_frame(CSide *side) {
    SwitchToFiber(side->main);
}

static void __stdcall loop_entry(void *param) {
    CSide *side = param;
    reset(&side->game);
    say(side->message, "the C scheduler returned;");
    fail(side);
}

static void run_game(CSide *side) {
    Snes *snes = side->console->snes;
    ChipTime time = chip_time(snes);
    SwitchToFiber(side->loop);
    set_chip_time(snes, &time);
}

bool c_side_open(CSide *side, const uint8_t *rom, uint32_t rom_size, bool wants_c_sound, char *message) {
    side->message = message;
    side->console = console_new(rom, rom_size);
    Snes *snes = side->console->snes;
    sound_host_open(&side->sound, snes->apu, wants_c_sound);
    side->machine = (Machine){.read = read_register, .write = write_register, .call = call_missing, .pass_time = pass_time};
    side->game = (Game){.ram = snes->ram, .rom = rom, .machine = &side->machine, .host = side};
    side->main = IsThreadAFiber() ? GetCurrentFiber() : ConvertThreadToFiber(NULL);
    side->loop = CreateFiber(TASK_STACK_BYTES, loop_entry, side);
    snes->cpu->resetWanted = false;
    start_in_vblank(snes);
    run_game(side);
    return !side->failed;
}

static void serve(CSide *side, bool is_nmi, Timing timing) {
    Snes *snes = side->console->snes;
    ChipTime time = chip_time(snes);
    Game kept = side->game;
    snes->autoJoyTimer = 0u;
    if (timing.kind == STEP_LAGGED) {
        set_ram8(&side->game, FRAME_FLAG, is_nmi ? NMI_DONE : IRQ_DONE);
    }
    if (is_nmi) {
        nmi_handler(&side->game);
    } else {
        irq_split_screen(&side->game);
    }
    side->game = kept;
    set_chip_time(snes, &time);
    if (timing.kind != STEP_PLAYED) {
        set_ram8(&side->game, FRAME_FLAG, 0u);
    } else if (!side->failed) {
        side->cut = timing.cut;
        run_game(side);
    }
}

static bool wants_irq(CSide *side) {
    return side->console->snes->cpu->irqWanted && ram16(&side->game, IRQ_TARGET) == SPLIT_SCREEN_IRQ;
}

Event c_side_next(CSide *side, Timing timing) {
    Snes *snes = side->console->snes;
    Cpu *cpu = snes->cpu;
    while (!cpu->nmiWanted && !wants_irq(side)) {
        bool was_blank = snes->inVblank;
        snes_cpuIdle(snes, false);
        if (!was_blank && snes->inVblank && !cpu->nmiWanted && !wants_irq(side)) {
            return EVENT_VBLANK;
        }
    }
    bool is_nmi = cpu->nmiWanted;
    bool ticks = is_nmi || is_split_tick(snes->ram);
    serve(side, is_nmi, ticks ? timing : (Timing){STEP_PLAYED, 0u});
    return is_nmi ? EVENT_NMI : EVENT_IRQ;
}

void c_side_close(CSide *side) {
    for (uint32_t i = 0u; i < TASK_SLOTS; i++) {
        if (side->tasks[i]) {
            DeleteFiber(side->tasks[i]);
        }
    }
    DeleteFiber(side->loop);
    console_free(side->console);
}
