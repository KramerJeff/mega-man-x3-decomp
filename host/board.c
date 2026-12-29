#include <stdlib.h>
#include <string.h>

#include "board.h"

#define CX4_HZ 20000000u
#define MASTER_HZ 21477272u

Cart *cart_init(Snes *snes) {
    Board *board = calloc(1u, sizeof(*board));
    if (board) {
        board->cart.snes = snes;
    }
    return &board->cart;
}

void cart_free(Cart *cart) {
    free(cart->rom);
    free(cart);
}

void cart_reset(Cart *cart) {
    Board *board = (Board *)cart;
    cx4_init(&board->chip, cart->rom, cart->romSize);
    board->chip.seen = board->cx4_seen;
    board->clocks_given = 0u;
}

bool cart_handleTypeState(Cart *cart, StateHandler *sh) {
    uint32_t size = cart->romSize;
    sh_handleInts(sh, &size, NULL);
    return size == cart->romSize;
}

void cart_handleState(Cart *cart, StateHandler *sh) {
    Board *board = (Board *)cart;
    board->chip.rom = NULL;
    board->chip.seen = NULL;
    sh_handleByteArray(sh, (uint8_t *)&board->chip, (int)sizeof(board->chip));
    sh_handleLongLongs(sh, &board->clocks_given, NULL);
    board->chip.rom = cart->rom;
    board->chip.seen = board->cx4_seen;
}

void cart_load(Cart *cart, int type, uint8_t *rom, int size, int ram_size) {
    (void)ram_size;
    free(cart->rom);
    cart->type = (uint8_t)type;
    cart->rom = malloc((size_t)size);
    cart->romSize = cart->rom ? (uint32_t)size : 0u;
    if (cart->rom) {
        memcpy(cart->rom, rom, (size_t)size);
    }
}

bool cart_handleBattery(Cart *cart, bool save, uint8_t *data, int *size) {
    (void)cart;
    (void)data;
    if (save) {
        *size = 0;
    }
    return *size == 0;
}

static bool is_cx4(uint8_t bank, uint16_t address) {
    return (bank & 0x40u) == 0u && address >= 0x6000u && address < 0x8000u;
}

static void catch_up(Board *board) {
    uint64_t clocks = board->cart.snes->cycles * CX4_HZ / MASTER_HZ;
    if (clocks > board->clocks_given) {
        cx4_run(&board->chip, (uint32_t)(clocks - board->clocks_given));
        board->clocks_given = clocks;
    }
}

uint8_t cart_read(Cart *cart, uint8_t bank, uint16_t address) {
    Board *board = (Board *)cart;
    if (is_cx4(bank, address)) {
        catch_up(board);
        return cx4_read(&board->chip, address);
    }
    if (address >= 0x8000u) {
        return cart->rom[(((uint32_t)(bank & 0x7Fu) << 15) | (address & 0x7FFFu)) & (cart->romSize - 1u)];
    }
    return (bank & 0x70u) == 0x70u ? 0u : cart->snes->openBus;
}

void cart_write(Cart *cart, uint8_t bank, uint16_t address, uint8_t value) {
    Board *board = (Board *)cart;
    if (is_cx4(bank, address)) {
        catch_up(board);
        cx4_write(&board->chip, address, value);
    }
}
