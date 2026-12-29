#include "play.h"

#define DRIVER_AT 0x02C0u
#define TIMER_TARGET 0xFAu
#define CONTROL 0xF1u
#define TICK_LENGTH 0x40u
#define START_TIMER 0xF1u
#define CLEAR_PORTS 0x31u
#define CYCLES_A_POLL 16u

static void write_chip(void *owner, uint8_t reg, uint8_t value) {
    dsp_write(((SoundHost *)owner)->apu->dsp, reg, value);
}

static uint8_t read_chip(void *owner, uint8_t reg) {
    return dsp_read(((SoundHost *)owner)->apu->dsp, reg);
}

static void answer(void *owner, uint8_t port, uint8_t value) {
    ((SoundHost *)owner)->apu->outPorts[port] = value;
}

static void start_driver(SoundHost *host) {
    Apu *apu = host->apu;
    apu->spc->stopped = true;
    host->is_c = true;
    host->ticks = 0u;
    host->driver = (Sound){.ram = apu->ram, .owner = host, .write_chip = write_chip, .read_chip = read_chip, .answer = answer};
    sound_start(&host->driver);
    apu_write(apu, TIMER_TARGET, TICK_LENGTH);
    apu_write(apu, CONTROL, START_TIMER);
}

static void poll(SoundHost *host) {
    Apu *apu = host->apu;
    Sound *driver = &host->driver;
    for (uint32_t i = 0u; i < 4u; i++) {
        driver->in[i] = apu->inPorts[i];
    }
    if (driver->receiving != 0u) {
        if (!sound_receive(driver)) {
            apu_write(apu, CONTROL, CLEAR_PORTS);
        }
        apu->timer[0].counter = 0u;
        return;
    }
    if (driver->in[0] != 0u && !sound_command(driver, driver->in[0])) {
        apu_write(apu, CONTROL, CLEAR_PORTS);
    }
    host->ticks += apu->timer[0].counter;
    apu->timer[0].counter = 0u;
    if (host->ticks != 0u && driver->receiving == 0u) {
        host->ticks--;
        sound_tick(driver);
    }
}

void sound_host_open(SoundHost *host, Apu *apu, bool wants_c) {
    *host = (SoundHost){.apu = apu, .wants_c = wants_c};
}

void sound_host_run(SoundHost *host, uint32_t cycles) {
    Apu *apu = host->apu;
    uint32_t end = apu->cycles + cycles;
    while ((int32_t)(end - apu->cycles) > 0) {
        if (host->is_c && apu->cycles % CYCLES_A_POLL == 0u) {
            poll(host);
        }
        spc_runOpcode(apu->spc);
        if (host->wants_c && !host->is_c && apu->spc->pc == DRIVER_AT) {
            start_driver(host);
        }
    }
}
