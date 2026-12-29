#include "steps.h"

#include "draw_lines.h"

#define SCHEDULER_WAITS 0x8103u
#define SCHEDULER_WAIT_BRANCH 0x8106u
#define CRASH_LOOP 0x80F5u
#define LATE_CHECK 0x8189u
#define FRAME_FLAG 0x09CEu
#define IRQ_TARGET 0x1FF8u
#define SPLIT_IRQ_LOW 0xAEu
#define SPLIT_IRQ_HIGH 0x24u
#define SPLIT_COUNT 0x1FDCu
#define NMI_DONE 0xFFu
#define IRQ_DONE 1u
#define MOST_OPCODES 60000000u

typedef struct {
    uint16_t h;
    uint16_t v;
    uint32_t frames;
    bool vblank;
} ChipTime;

static ChipTime chip_time(const Snes *snes) {
    return (ChipTime){snes->hPos, snes->vPos, snes->frames, snes->inVblank};
}

static void set_chip_time(Snes *snes, const ChipTime *time) {
    snes->hPos = time->h;
    snes->vPos = time->v;
    snes->frames = time->frames;
    snes->inVblank = time->vblank;
    snes->apuCatchupCycles = 0.0;
    snes->inIrq = false;
    snes->cpu->irqWanted = false;
    snes->cpu->nmiWanted = false;
}

static void run_sound_chip(Snes *snes) {
    apu_runCycles(snes->apu, (int)snes->apuCatchupCycles);
    snes->apuCatchupCycles = 0.0;
}

static bool is_at(const Cpu *cpu, uint16_t pc) {
    return (cpu->k & 0x7Fu) == 0u && cpu->pc == pc;
}

static bool run_until_idle(Console *console, StepKind kind, uint32_t cut) {
    Snes *snes = console->snes;
    Cpu *cpu = snes->cpu;
    ChipTime time = chip_time(snes);
    bool is_cut = false;
    run_sound_chip(snes);
    console->is_held = true;
    for (uint32_t i = 0u; i < MOST_OPCODES; i++) {
        if (cut != 0u && is_at(cpu, LATE_CHECK) && --cut == 0u) {
            snes->ram[FRAME_FLAG] = NMI_DONE;
            is_cut = true;
        }
        console_opcode(console);
        cpu->intWanted = false;
        set_chip_time(snes, &time);
        if (is_at(cpu, CRASH_LOOP)) {
            break;
        }
        bool waits = is_at(cpu, SCHEDULER_WAITS) || is_at(cpu, SCHEDULER_WAIT_BRANCH);
        if (waits && (is_cut || kind != STEP_PLAYED)) {
            snes->ram[FRAME_FLAG] = 0u;
        }
        if (is_at(cpu, SCHEDULER_WAITS) && snes->ram[FRAME_FLAG] == 0u) {
            console->is_held = false;
            return true;
        }
    }
    console->is_held = false;
    return false;
}

static bool is_split_tick(const Snes *snes) {
    return snes->ram[IRQ_TARGET] == SPLIT_IRQ_LOW && snes->ram[IRQ_TARGET + 1u] == SPLIT_IRQ_HIGH && (snes->ram[SPLIT_COUNT] & 1u) == 0u;
}

bool console_start_steps(Console *console) {
    static const ChipTime first = {10u, 226u, 0u, true};
    draw_lines = false;
    set_chip_time(console->snes, &first);
    return run_until_idle(console, STEP_PLAYED, 0u);
}

bool console_step(Console *console, uint32_t buttons, uint32_t kind, uint32_t cut) {
    Snes *snes = console->snes;
    Cpu *cpu = snes->cpu;
    snes->input1->currentState = (uint16_t)buttons;
    console->polls = 0u;
    for (bool ticks = false; !ticks;) {
        for (uint32_t i = 0u; !cpu->intWanted; i++) {
            if (i == MOST_OPCODES) {
                return false;
            }
            console_opcode(console);
        }
        bool is_nmi = cpu->nmiWanted;
        ticks = is_nmi || is_split_tick(snes);
        if (ticks && kind == STEP_LAGGED) {
            snes->ram[FRAME_FLAG] = is_nmi ? NMI_DONE : IRQ_DONE;
        }
        snes->autoJoyTimer = 0u;
        if (!run_until_idle(console, ticks ? (StepKind)kind : STEP_PLAYED, ticks ? cut : 0u)) {
            return false;
        }
    }
    return true;
}

uint32_t console_pc(const Console *console) {
    return (uint32_t)console->snes->cpu->k << 16 | console->snes->cpu->pc;
}
