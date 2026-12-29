#include "origin.h"

#include <stdlib.h>
#include <string.h>

#define ROM_BYTES 0x200000u
#define RAM_BYTES 0x20000u
#define CX4_BYTES 0x2000u
#define DMA_BYTES 0x80u
#define SLOTS (RAM_BYTES + CX4_BYTES + DMA_BYTES)
#define NO_SLOT 0xFFFFFFFFu
#define NOWHERE 0xFFFFFFFFu
#define MAX_LEAVES 4u
#define SET_SLOTS 0x100000u
#define USE_SLOTS 0x80000u
#define MAX_BUS 16u
#define CX4_AT RAM_BYTES
#define DMA_AT (RAM_BYTES + CX4_BYTES)
#define CX4_REGISTERS 0x1F80u
#define SPRITE_COUNT 0x620u
#define SPRITE_LIST 0x220u
#define SPRITE_POINTER 7u
#define WIREFRAME_PAGE 8u

typedef struct {
    uint32_t leaf[MAX_LEAVES];
} Set;

typedef struct {
    uint32_t node[2];
} Word;

enum { USE_DATA, USE_JUMP, USE_RETURN, USE_DMA, USE_HDMA, USE_CX4 };

typedef struct {
    uint32_t low;
    uint32_t high;
    uint32_t bank;
    uint32_t user;
    uint32_t target;
    uint8_t kind;
    bool used;
} Use;

typedef struct {
    uint32_t address;
    uint32_t node;
    uint8_t value;
} Read;

struct Origin {
    const uint8_t *ram;
    Set *sets;
    uint32_t set_count;
    Use *uses;
    uint32_t use_count;
    uint32_t *shadow;
    uint8_t cx4[CX4_BYTES];
    uint8_t dma[DMA_BYTES];
    Word a;
    Word x;
    Word y;
    Word d;
    uint32_t bank;
    Read reads[MAX_BUS];
    uint32_t read_count;
    uint32_t writes[MAX_BUS];
    uint32_t write_count;
    uint32_t pc;
    uint32_t user;
    uint8_t opcode;
    bool active;
    bool m8;
    bool x8;
    bool overflow;
};

Origin *origin_new(const uint8_t *ram) {
    Origin *origin = calloc(1u, sizeof(*origin));
    if (!origin) {
        return NULL;
    }
    origin->ram = ram;
    origin->sets = calloc(SET_SLOTS, sizeof(Set));
    origin->uses = calloc(USE_SLOTS, sizeof(Use));
    origin->shadow = calloc(SLOTS, sizeof(uint32_t));
    if (!origin->sets || !origin->uses || !origin->shadow) {
        origin_free(origin);
        return NULL;
    }
    return origin;
}

void origin_free(Origin *origin) {
    if (origin) {
        free(origin->sets);
        free(origin->uses);
        free(origin->shadow);
        free(origin);
    }
}

static uint32_t mix(uint32_t hash, uint32_t value) {
    return (hash ^ value) * 0x9E3779B1u + (hash >> 15);
}

static Set leaves_of(const Origin *origin, uint32_t node) {
    Set set = { { 0u, 0u, 0u, 0u } };
    if (node > ROM_BYTES) {
        return origin->sets[node - ROM_BYTES - 1u];
    }
    set.leaf[0] = node;
    return set;
}

static uint32_t node_of(Origin *origin, const Set *set) {
    if (set->leaf[1] == 0u) {
        return set->leaf[0];
    }
    uint32_t hash = 0u;
    for (uint32_t i = 0u; i < MAX_LEAVES; i++) {
        hash = mix(hash, set->leaf[i]);
    }
    uint32_t at = (hash >> 7) & (SET_SLOTS - 1u);
    while (origin->sets[at].leaf[0] && memcmp(&origin->sets[at], set, sizeof(*set)) != 0) {
        at = (at + 1u) & (SET_SLOTS - 1u);
    }
    if (origin->sets[at].leaf[0] == 0u) {
        if (origin->set_count >= SET_SLOTS / 4u * 3u) {
            origin->overflow = true;
            return set->leaf[0];
        }
        origin->sets[at] = *set;
        origin->set_count++;
    }
    return ROM_BYTES + 1u + at;
}

static uint32_t join(Origin *origin, uint32_t first, uint32_t second) {
    if (first == second || second == 0u) {
        return first;
    }
    if (first == 0u) {
        return second;
    }
    Set all = leaves_of(origin, first);
    Set more = leaves_of(origin, second);
    for (uint32_t i = 0u; i < MAX_LEAVES && more.leaf[i]; i++) {
        uint32_t leaf = more.leaf[i];
        uint32_t at = 0u;
        while (at < MAX_LEAVES && all.leaf[at] && all.leaf[at] != leaf) {
            at++;
        }
        if (at == MAX_LEAVES || all.leaf[at] == leaf) {
            continue;
        }
        while (at > 0u && all.leaf[at - 1u] > leaf) {
            all.leaf[at] = all.leaf[at - 1u];
            at--;
        }
        all.leaf[at] = leaf;
    }
    return node_of(origin, &all);
}

static uint32_t slot_of(uint32_t address, uint32_t ram_port) {
    uint32_t place = place_of(address);
    if (place != NOWHERE) {
        return place >= ROM_BYTES ? place - ROM_BYTES : NO_SLOT;
    }
    if (address & 0x400000u) {
        return NO_SLOT;
    }
    uint32_t low = address & 0xFFFFu;
    if (low == 0x2180u) {
        return ram_port & (RAM_BYTES - 1u);
    }
    if (low >= 0x6000u && low < 0x8000u) {
        return CX4_AT + low - 0x6000u;
    }
    if (low >= 0x4300u && low < 0x4380u) {
        return DMA_AT + low - 0x4300u;
    }
    return NO_SLOT;
}

static void add_use(Origin *origin, uint8_t kind, uint32_t low, uint32_t high, uint32_t bank, uint32_t target) {
    if (low == 0u && high == 0u) {
        return;
    }
    uint32_t at = (mix(mix(mix(kind, low), high), bank) >> 9) & (USE_SLOTS - 1u);
    Use *use = &origin->uses[at];
    while (use->used && !(use->kind == kind && use->low == low && use->high == high && use->bank == bank)) {
        at = (at + 1u) & (USE_SLOTS - 1u);
        use = &origin->uses[at];
    }
    if (use->used) {
        return;
    }
    if (origin->use_count >= USE_SLOTS / 4u * 3u) {
        origin->overflow = true;
        return;
    }
    *use = (Use){ low, high, bank, origin->user, target, kind, true };
    origin->use_count++;
}

static bool in_rom(uint32_t address) {
    return place_of(address) < ROM_BYTES;
}

void origin_before(Origin *origin, const Cpu *cpu) {
    origin->active = !(cpu->intWanted || cpu->resetWanted || cpu->waiting || cpu->stopped);
    origin->read_count = 0u;
    origin->write_count = 0u;
    origin->pc = ((uint32_t)cpu->k << 16) | cpu->pc;
    origin->user = origin->pc;
    origin->m8 = cpu->mf;
    origin->x8 = cpu->xf;
}

void origin_read(Origin *origin, uint32_t address, uint8_t value) {
    if (origin->read_count == MAX_BUS) {
        return;
    }
    uint32_t place = place_of(address);
    uint32_t slot = slot_of(address, 0u);
    uint32_t node = place < ROM_BYTES ? place + 1u : slot != NO_SLOT ? origin->shadow[slot] : 0u;
    origin->reads[origin->read_count++] = (Read){ address, node, value };
}

static uint32_t cx4_address(const Origin *origin, uint32_t at) {
    return origin->cx4[at] | ((uint32_t)origin->cx4[at + 1u] << 8) | ((uint32_t)origin->cx4[at + 2u] << 16);
}

static void cx4_use(Origin *origin, uint32_t at) {
    const uint32_t *shadow = &origin->shadow[CX4_AT + at];
    uint32_t target = cx4_address(origin, at);
    if (in_rom(target)) {
        add_use(origin, USE_CX4, shadow[0], shadow[1], shadow[2], target);
    }
}

static void cx4_dma(Origin *origin) {
    cx4_use(origin, 0x1F40u);
    uint32_t source = cx4_address(origin, 0x1F40u);
    uint32_t size = origin->cx4[0x1F43u] | ((uint32_t)origin->cx4[0x1F44u] << 8);
    uint32_t target = (cx4_address(origin, 0x1F45u) & 0xFFFFu) - 0x6000u;
    for (uint32_t i = 0u; i < size && target + i < 0xC00u; i++) {
        uint32_t place = place_of(source + i);
        origin->shadow[CX4_AT + target + i] = place < ROM_BYTES ? place + 1u : 0u;
    }
}

static void cx4_start(Origin *origin) {
    uint32_t page = origin->cx4[0x1F4Du];
    if (page == 0u) {
        for (uint32_t i = 0u; i < origin->cx4[SPRITE_COUNT] && i < 64u; i++) {
            cx4_use(origin, SPRITE_LIST + i * 16u + SPRITE_POINTER);
        }
    } else if (page == WIREFRAME_PAGE) {
        cx4_use(origin, CX4_REGISTERS);
    }
    memset(&origin->shadow[CX4_AT + CX4_REGISTERS], 0, 0x30u * sizeof(uint32_t));
}

void origin_write(Origin *origin, uint32_t address, uint8_t value, uint32_t ram_port) {
    uint32_t slot = slot_of(address, ram_port);
    if (slot != NO_SLOT && slot >= DMA_AT) {
        origin->dma[slot - DMA_AT] = value;
    } else if (slot != NO_SLOT && slot >= CX4_AT) {
        origin->cx4[slot - CX4_AT] = value;
    }
    if (origin->write_count < MAX_BUS) {
        origin->writes[origin->write_count++] = slot;
    }
}

static void put(Origin *origin, uint32_t which, uint32_t node) {
    if (which >= origin->write_count || origin->writes[which] == NO_SLOT) {
        return;
    }
    uint32_t slot = origin->writes[which];
    origin->shadow[slot] = node;
    if (slot == CX4_AT + 0x1F47u) {
        cx4_dma(origin);
    } else if (slot == CX4_AT + 0x1F4Fu) {
        cx4_start(origin);
    }
}

static void store(Origin *origin, const Word *word, uint32_t width) {
    for (uint32_t i = 0u; i < width; i++) {
        put(origin, i, word->node[i]);
    }
}

static void push(Origin *origin, const Word *word, uint32_t width) {
    for (uint32_t i = 0u; i < width; i++) {
        put(origin, i, word->node[width - 1u - i]);
    }
}

static void load(Word *word, const Word *value, uint32_t width) {
    word->node[0] = value->node[0];
    if (width == 2u) {
        word->node[1] = value->node[1];
    }
}

static void load_index(Word *word, const Word *value, uint32_t width) {
    word->node[0] = value->node[0];
    word->node[1] = width == 2u ? value->node[1] : 0u;
}

static bool is_arithmetic(uint8_t opcode) {
    uint8_t low = opcode & 0x0Fu;
    return ((low & 1u) && low != 0x0Bu) || (opcode & 0x1Fu) == 0x12u;
}

static uint32_t fetched(const Origin *origin) {
    uint32_t count = 0u;
    while (count < origin->read_count && count < 4u &&
           origin->reads[count].address == ((origin->pc & 0xFF0000u) | ((origin->pc + count) & 0xFFFFu))) {
        count++;
    }
    return count;
}

static Word last_reads(const Origin *origin, uint32_t width) {
    Word word = { { 0u, 0u } };
    if (origin->read_count > width) {
        for (uint32_t i = 0u; i < width; i++) {
            word.node[i] = origin->reads[origin->read_count - width + i].node;
        }
    }
    return word;
}

static void index_use(Origin *origin, const Word *index, uint32_t bank, uint32_t fetches) {
    uint32_t base = origin->reads[1].value | ((uint32_t)origin->reads[2].value << 8);
    if (base < 0x8000u && origin->read_count > fetches && in_rom(origin->reads[fetches].address)) {
        add_use(origin, USE_DATA, index->node[0], index->node[1], bank, origin->reads[fetches].address);
    }
}

static void note_addressing(Origin *origin, uint32_t fetches) {
    const Read *data = &origin->reads[fetches];
    uint32_t count = origin->read_count - fetches;
    uint8_t opcode = origin->opcode;
    if (is_arithmetic(opcode)) {
        switch (opcode & 0x1Fu) {
            case 0x01: case 0x11: case 0x12: case 0x13:
                if (count > 2u && in_rom(data[2].address)) {
                    bool by_index = (opcode & 0x1Fu) == 0x11u && !data[0].value && !data[1].value;
                    uint32_t low = by_index ? origin->y.node[0] : data[0].node;
                    uint32_t high = by_index ? origin->y.node[1] : data[1].node;
                    add_use(origin, USE_DATA, low, high, origin->bank, data[2].address);
                }
                return;
            case 0x07: case 0x17:
                if (count > 3u && in_rom(data[3].address)) {
                    bool by_index = (opcode & 0x10u) && !data[0].value && !data[1].value;
                    uint32_t low = by_index ? origin->y.node[0] : data[0].node;
                    uint32_t high = by_index ? origin->y.node[1] : data[1].node;
                    add_use(origin, USE_DATA, low, high, data[2].node, data[3].address);
                }
                return;
            case 0x19: index_use(origin, &origin->y, origin->bank, fetches); return;
            case 0x1D: index_use(origin, &origin->x, origin->bank, fetches); return;
            case 0x1F: index_use(origin, &origin->x, origin->reads[3].node, fetches); return;
            default: return;
        }
    }
    if (opcode == 0xBCu || opcode == 0x3Cu) {
        index_use(origin, &origin->x, origin->bank, fetches);
    } else if (opcode == 0xBEu) {
        index_use(origin, &origin->y, origin->bank, fetches);
    } else if ((opcode == 0x54u || opcode == 0x44u) && count && in_rom(data[0].address)) {
        add_use(origin, USE_DATA, origin->x.node[0], origin->x.node[1], origin->reads[2].node, data[0].address);
    }
}

static void combine(Origin *origin, uint32_t width) {
    Word value = last_reads(origin, width);
    uint32_t row = origin->opcode >> 5;
    if (row == 5u) {
        load(&origin->a, &value, width);
        return;
    }
    if (row == 6u) {
        return;
    }
    for (uint32_t i = 0u; i < width; i++) {
        if (row != 1u) {
            origin->a.node[i] = join(origin, origin->a.node[i], value.node[i]);
        } else if (origin->reads[origin->read_count - width + i].value == 0u) {
            origin->a.node[i] = 0u;
        }
    }
}

static void clear_writes(Origin *origin) {
    for (uint32_t i = 0u; i < origin->write_count; i++) {
        put(origin, i, 0u);
    }
}

static void move_origins(Origin *origin, uint32_t fetches) {
    uint32_t m = origin->m8 ? 1u : 2u;
    uint32_t x = origin->x8 ? 1u : 2u;
    uint8_t opcode = origin->opcode;
    const Word none = { { 0u, 0u } };
    Word value;
    if (is_arithmetic(opcode)) {
        if (opcode == 0x89u) {
            return;
        }
        if (opcode >> 5 == 4u) {
            store(origin, &origin->a, m);
        } else {
            combine(origin, m);
        }
        return;
    }
    switch (opcode) {
        case 0xA2: case 0xA6: case 0xAE: case 0xB6: case 0xBE:
            value = last_reads(origin, x);
            load_index(&origin->x, &value, x);
            break;
        case 0xA0: case 0xA4: case 0xAC: case 0xB4: case 0xBC:
            value = last_reads(origin, x);
            load_index(&origin->y, &value, x);
            break;
        case 0x86: case 0x8E: case 0x96: store(origin, &origin->x, x); break;
        case 0x84: case 0x8C: case 0x94: store(origin, &origin->y, x); break;
        case 0xAA: load_index(&origin->x, &origin->a, x); break;
        case 0xA8: load_index(&origin->y, &origin->a, x); break;
        case 0x8A: load(&origin->a, &origin->x, m); break;
        case 0x98: load(&origin->a, &origin->y, m); break;
        case 0x9B: load_index(&origin->y, &origin->x, x); break;
        case 0xBB: load_index(&origin->x, &origin->y, x); break;
        case 0x5B: origin->d = origin->a; break;
        case 0x7B: origin->a = origin->d; break;
        case 0x3B: origin->a = none; break;
        case 0xBA: origin->x = none; break;
        case 0xEB:
            value = origin->a;
            origin->a.node[0] = value.node[1];
            origin->a.node[1] = value.node[0];
            break;
        case 0x0A: case 0x2A: case 0x4A: case 0x6A: load(&origin->a, &none, m); break;
        case 0x48: push(origin, &origin->a, m); break;
        case 0xDA: push(origin, &origin->x, x); break;
        case 0x5A: push(origin, &origin->y, x); break;
        case 0x0B: push(origin, &origin->d, 2u); break;
        case 0x8B: put(origin, 0u, origin->bank); break;
        case 0xF4: case 0xD4:
            value = last_reads(origin, 2u);
            push(origin, &value, 2u);
            break;
        case 0x68:
            value = last_reads(origin, m);
            load(&origin->a, &value, m);
            break;
        case 0xFA:
            value = last_reads(origin, x);
            load_index(&origin->x, &value, x);
            break;
        case 0x7A:
            value = last_reads(origin, x);
            load_index(&origin->y, &value, x);
            break;
        case 0x2B: origin->d = last_reads(origin, 2u); break;
        case 0xAB: origin->bank = last_reads(origin, 1u).node[0]; break;
        case 0x54: case 0x44:
            put(origin, 0u, origin->read_count > fetches ? origin->reads[fetches].node : 0u);
            origin->bank = origin->reads[1].node;
            break;
        case 0xE6: case 0xEE: case 0xF6: case 0xFE: case 0xC6: case 0xCE: case 0xD6: case 0xDE:
        case 0x04: case 0x0C: case 0x14: case 0x1C:
            break;
        default: clear_writes(origin); break;
    }
}

static void note_jump(Origin *origin, const Cpu *cpu, uint32_t fetches) {
    const Read *data = &origin->reads[fetches];
    uint32_t count = origin->read_count - fetches;
    uint32_t target = ((uint32_t)cpu->k << 16) | cpu->pc;
    switch (origin->opcode) {
        case 0x6C:
            if (count >= 2u) {
                add_use(origin, USE_JUMP, data[0].node, data[1].node, 0u, target);
            }
            break;
        case 0xDC:
            if (count >= 3u) {
                add_use(origin, USE_JUMP, data[0].node, data[1].node, data[2].node, target);
            }
            break;
        case 0x60: case 0x6B:
            if (count >= 2u) {
                add_use(origin, USE_RETURN, data[0].node, data[1].node, count > 2u ? data[2].node : 0u, target);
            }
            break;
        default: break;
    }
}

void origin_after(Origin *origin, const Cpu *cpu) {
    if (!origin->active || origin->read_count == 0u) {
        clear_writes(origin);
        return;
    }
    origin->opcode = origin->reads[0].value;
    uint32_t fetches = fetched(origin);
    note_addressing(origin, fetches);
    move_origins(origin, fetches);
    note_jump(origin, cpu, fetches);
    if (origin->x8 || cpu->xf) {
        origin->x.node[1] = 0u;
        origin->y.node[1] = 0u;
    }
}

static void table_use(Origin *origin, uint8_t kind, uint32_t channel) {
    const uint8_t *port = &origin->dma[channel * 16u + 2u];
    const uint32_t *shadow = &origin->shadow[DMA_AT + channel * 16u + 2u];
    uint32_t target = port[0] | ((uint32_t)port[1] << 8) | ((uint32_t)port[2] << 16);
    if (in_rom(target)) {
        add_use(origin, kind, shadow[0], shadow[1], shadow[2], target);
    }
}

void origin_dma(Origin *origin, const Dma *dma, uint8_t channels, uint32_t ram_port) {
    for (uint32_t i = 0u; i < 8u; i++) {
        if (!(channels & (1u << i))) {
            continue;
        }
        if (!dma) {
            table_use(origin, USE_HDMA, i);
            continue;
        }
        const DmaChannel *channel = &dma->channel[i];
        if (channel->fromB) {
            continue;
        }
        table_use(origin, USE_DMA, i);
        if (channel->bAdr != 0x80u) {
            continue;
        }
        uint32_t size = channel->size ? channel->size : 0x10000u;
        for (uint32_t byte = 0u; byte < size; byte++) {
            uint32_t low = (channel->aAdr + (channel->fixed ? 0u : byte)) & 0xFFFFu;
            uint32_t place = place_of(((uint32_t)channel->aBank << 16) | low);
            origin->shadow[(ram_port + byte) & (RAM_BYTES - 1u)] = place < ROM_BYTES ? place + 1u : 0u;
        }
    }
}

static void print_node(const Origin *origin, FILE *file, uint32_t node) {
    Set set = leaves_of(origin, node);
    fputc(' ', file);
    if (!node) {
        fputc('-', file);
    }
    for (uint32_t i = 0u; i < MAX_LEAVES && set.leaf[i]; i++) {
        fprintf(file, "%s%06X", i ? ";" : "", (unsigned)address_of(set.leaf[i] - 1u));
    }
}

bool origin_print(const Origin *origin, FILE *file) {
    static const char *const kinds[] = { "data", "jump", "return", "dma", "hdma", "cx4" };
    for (uint32_t i = 0u; i < USE_SLOTS; i++) {
        const Use *use = &origin->uses[i];
        if (use->used) {
            fprintf(file, "ptr %s", kinds[use->kind]);
            print_node(origin, file, use->low);
            print_node(origin, file, use->high);
            print_node(origin, file, use->bank);
            fprintf(file, " %06X %06X\n", (unsigned)use->user, (unsigned)use->target);
        }
    }
    return !origin->overflow;
}
