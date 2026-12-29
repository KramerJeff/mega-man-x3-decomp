#include "facts.h"

#include <stdio.h>
#include <stdlib.h>

#include "cx4.h"
#include "origin.h"

#define ROM_BYTES 0x200000u
#define RAM_BYTES 0x20000u
#define PLACES (ROM_BYTES + RAM_BYTES)
#define NOWHERE 0xFFFFFFFFu
#define MAX_DBS 8u
#define MAX_DPS 96u
#define PAIR_SLOTS 0x40000u
#define CHANNELS 8u
#define DMA_START 0x420Bu
#define HDMA_START 0x420Cu

typedef struct {
    uint8_t dbs[MAX_DBS];
    uint8_t db_count;
    uint8_t dp_count;
    uint8_t m_seen;
    uint8_t x_seen;
    uint16_t dps[MAX_DPS];
    uint16_t x_min;
    uint16_t x_max;
    uint16_t y_min;
    uint16_t y_max;
} OpFacts;

typedef struct {
    uint64_t *slots;
    uint32_t count;
} Pairs;

struct Facts {
    Origin *origin;
    const uint8_t *rom;
    const uint8_t *ram;
    OpFacts *ops;
    uint8_t *cx4;
    Pairs jumps;
    Pairs reads;
    Pairs transfers;
    uint32_t reader;
    uint32_t jump_from;
    bool overflow;
};

uint32_t place_of(uint32_t address) {
    uint32_t bank = (address >> 16) & 0x7Fu;
    uint32_t low = address & 0xFFFFu;
    if (((address >> 16) & 0xFEu) == 0x7Eu) {
        return ROM_BYTES + (address & 0x1FFFFu);
    }
    if (bank < 0x40u && low < 0x2000u) {
        return ROM_BYTES + low;
    }
    if (low < 0x8000u) {
        return NOWHERE;
    }
    return ((bank << 15) | (low & 0x7FFFu)) & (ROM_BYTES - 1u);
}

uint32_t address_of(uint32_t place) {
    if (place >= ROM_BYTES) {
        return 0x7E0000u + place - ROM_BYTES;
    }
    return ((place & 0x1F8000u) << 1) | 0x8000u | (place & 0x7FFFu);
}

static void add_pair(Facts *facts, Pairs *pairs, uint32_t first, uint32_t second) {
    uint64_t pair = ((uint64_t)(first + 1u) << 32) | second;
    uint32_t at = (uint32_t)((pair * 0x9E3779B97F4A7C15u) >> 46) & (PAIR_SLOTS - 1u);
    while (pairs->slots[at] != 0u && pairs->slots[at] != pair) {
        at = (at + 1u) & (PAIR_SLOTS - 1u);
    }
    if (pairs->slots[at] == pair) {
        return;
    }
    if (pairs->count >= PAIR_SLOTS / 4u * 3u) {
        facts->overflow = true;
        return;
    }
    pairs->slots[at] = pair;
    pairs->count++;
}

Facts *facts_new(const uint8_t *rom, const uint8_t *ram) {
    Facts *facts = calloc(1u, sizeof(*facts));
    if (!facts) {
        return NULL;
    }
    facts->rom = rom;
    facts->ram = ram;
    facts->reader = NOWHERE;
    facts->jump_from = NOWHERE;
    facts->origin = origin_new(ram);
    facts->ops = calloc(PLACES, sizeof(*facts->ops));
    facts->cx4 = calloc(0x200000u, 1u);
    facts->jumps.slots = calloc(PAIR_SLOTS, sizeof(uint64_t));
    facts->reads.slots = calloc(PLACES, sizeof(uint64_t));
    facts->transfers.slots = calloc(PAIR_SLOTS, sizeof(uint64_t));
    if (!facts->origin || !facts->ops || !facts->cx4 || !facts->jumps.slots || !facts->reads.slots || !facts->transfers.slots) {
        facts_free(facts);
        return NULL;
    }
    return facts;
}

void facts_free(Facts *facts) {
    if (facts) {
        origin_free(facts->origin);
        free(facts->ops);
        free(facts->cx4);
        free(facts->jumps.slots);
        free(facts->reads.slots);
        free(facts->transfers.slots);
        free(facts);
    }
}

uint8_t *facts_cx4(Facts *facts) {
    return facts->cx4;
}

static uint8_t byte_at(const Facts *facts, uint32_t place) {
    return place >= ROM_BYTES ? facts->ram[place - ROM_BYTES] : facts->rom[place];
}

static bool follows_call(const Facts *facts, uint32_t place) {
    uint32_t start = place >= ROM_BYTES ? place - ROM_BYTES : place & 0x7FFFu;
    uint8_t near_call = start < 3u ? 0u : byte_at(facts, place - 3u);
    uint8_t far_call = start < 4u ? 0u : byte_at(facts, place - 4u);
    return near_call == 0x20u || near_call == 0xFCu || far_call == 0x22u;
}

static bool is_return(uint8_t opcode) {
    return opcode == 0x60u || opcode == 0x6Bu;
}

static bool is_indirect(uint8_t opcode) {
    return opcode == 0x6Cu || opcode == 0x7Cu || opcode == 0xFCu || opcode == 0xDCu;
}

static void add_jump(Facts *facts, uint32_t place) {
    uint32_t from = facts->jump_from;
    facts->jump_from = NOWHERE;
    if (from != NOWHERE && !(is_return(byte_at(facts, from)) && follows_call(facts, place))) {
        add_pair(facts, &facts->jumps, from, place);
    }
}

void facts_op_done(Facts *facts, const Cpu *cpu) {
    origin_after(facts->origin, cpu);
}

void facts_op(Facts *facts, const Cpu *cpu) {
    origin_before(facts->origin, cpu);
    if (cpu->intWanted || cpu->resetWanted || cpu->waiting || cpu->stopped) {
        facts->reader = NOWHERE;
        facts->jump_from = NOWHERE;
        return;
    }
    facts->reader = ((uint32_t)cpu->k << 16) | cpu->pc;
    uint32_t place = place_of(facts->reader);
    if (place == NOWHERE) {
        facts->jump_from = NOWHERE;
        return;
    }
    add_jump(facts, place);
    uint8_t opcode = byte_at(facts, place);
    if (is_return(opcode) || is_indirect(opcode)) {
        facts->jump_from = place;
    }
    OpFacts *op = &facts->ops[place];
    if (op->db_count == 0u) {
        op->x_min = 0xFFFFu;
        op->y_min = 0xFFFFu;
    }
    uint32_t i = 0u;
    while (i < op->db_count && op->dbs[i] != cpu->db) {
        i++;
    }
    if (i == op->db_count && i < MAX_DBS) {
        op->dbs[op->db_count++] = cpu->db;
    }
    i = 0u;
    while (i < op->dp_count && op->dps[i] != cpu->dp) {
        i++;
    }
    if (i == op->dp_count && i < MAX_DPS) {
        op->dps[op->dp_count++] = cpu->dp;
    }
    op->m_seen |= cpu->mf ? 2u : 1u;
    op->x_seen |= cpu->xf ? 2u : 1u;
    op->x_min = cpu->x < op->x_min ? cpu->x : op->x_min;
    op->x_max = cpu->x > op->x_max ? cpu->x : op->x_max;
    op->y_min = cpu->y < op->y_min ? cpu->y : op->y_min;
    op->y_max = cpu->y > op->y_max ? cpu->y : op->y_max;
}

void facts_read(Facts *facts, uint32_t address, uint8_t value) {
    origin_read(facts->origin, address, value);
    if (facts->reader == NOWHERE) {
        return;
    }
    bool fetch = ((address ^ facts->reader) & 0xFF0000u) == 0u && ((address - facts->reader) & 0xFFFFu) < 4u;
    uint32_t place = place_of(address);
    if (!fetch && place < ROM_BYTES && facts->reads.slots[place] == 0u) {
        facts->reads.slots[place] = place_of(facts->reader) + 1u;
    }
}

static void note_transfers(Facts *facts, const Dma *dma, uint8_t channels) {
    for (uint32_t i = 0u; i < CHANNELS; i++) {
        const DmaChannel *channel = &dma->channel[i];
        uint32_t place = place_of(((uint32_t)channel->aBank << 16) | channel->aAdr);
        if ((channels & (1u << i)) && !channel->fromB && place < ROM_BYTES) {
            uint32_t size = channel->size ? channel->size : 0x10000u;
            add_pair(facts, &facts->transfers, place, ((channel->fixed ? 1u : size) << 8) | channel->bAdr);
        }
    }
}

void facts_store(Facts *facts, const Snes *snes, uint32_t address, uint8_t value) {
    origin_write(facts->origin, address, value, snes->ramAdr);
    if ((address & 0x40FFFFu) == DMA_START) {
        note_transfers(facts, snes->dma, value);
        origin_dma(facts->origin, snes->dma, value, snes->ramAdr);
    } else if ((address & 0x40FFFFu) == HDMA_START) {
        origin_dma(facts->origin, NULL, value, 0u);
    }
}

static void write_op(FILE *file, const OpFacts *op, uint32_t place) {
    static const char *const seen[] = { "", "0", "1", "0;1" };
    fprintf(file, "op %06X %s %s ", (unsigned)address_of(place), seen[op->m_seen], seen[op->x_seen]);
    for (uint32_t i = 0u; i < op->db_count; i++) {
        fprintf(file, "%s%02X", i ? ";" : "", (unsigned)op->dbs[i]);
    }
    for (uint32_t i = 0u; i < op->dp_count; i++) {
        fprintf(file, "%s%04X", i ? ";" : " ", (unsigned)op->dps[i]);
    }
    fprintf(file, " %04X %04X %04X %04X\n", (unsigned)op->x_min, (unsigned)op->x_max, (unsigned)op->y_min, (unsigned)op->y_max);
}

static void write_reads(FILE *file, const Facts *facts) {
    const uint64_t *reads = facts->reads.slots;
    for (uint32_t start = 0u, end; start < ROM_BYTES; start = end) {
        end = start + 1u;
        while (end < ROM_BYTES && (end & 0x7FFFu) && reads[end] == reads[start]) {
            end++;
        }
        if (reads[start]) {
            fprintf(file, "read %06X %u %06X\n", (unsigned)address_of(start), (unsigned)(end - start),
                    (unsigned)address_of((uint32_t)reads[start] - 1u));
        }
    }
}

static void write_cx4(FILE *file, const uint8_t *seen, uint8_t how, const char *name) {
    for (uint32_t start = 0u, end; start < ROM_BYTES; start = end) {
        end = start + 1u;
        while (end < ROM_BYTES && (end & 0x7FFFu) && (seen[end] & how) == (seen[start] & how)) {
            end++;
        }
        if (seen[start] & how) {
            fprintf(file, "%s %06X %u\n", name, (unsigned)address_of(start), (unsigned)(end - start));
        }
    }
}

bool facts_write(const Facts *facts, const char *path) {
    FILE *file = fopen(path, "w");
    if (!file || facts->overflow) {
        return false;
    }
    for (uint32_t place = 0u; place < PLACES; place++) {
        if (facts->ops[place].db_count) {
            write_op(file, &facts->ops[place], place);
        }
    }
    write_reads(file, facts);
    for (uint32_t i = 0u; i < PAIR_SLOTS; i++) {
        uint64_t jump = facts->jumps.slots[i];
        uint64_t transfer = facts->transfers.slots[i];
        if (jump) {
            fprintf(file, "jump %06X %06X\n", (unsigned)address_of((uint32_t)(jump >> 32) - 1u), (unsigned)address_of((uint32_t)jump));
        }
        if (transfer) {
            fprintf(file, "dma %06X %u %02X\n", (unsigned)address_of((uint32_t)(transfer >> 32) - 1u),
                    (unsigned)((uint32_t)transfer >> 8), (unsigned)(transfer & 0xFFu));
        }
    }
    write_cx4(file, facts->cx4, CX4_SEEN_CODE, "cx4code");
    write_cx4(file, facts->cx4, CX4_SEEN_DATA, "cx4read");
    bool ok = origin_print(facts->origin, file) && !ferror(file);
    return fclose(file) == 0 && ok;
}
