#ifndef MMX3_ENGINE_HARDWARE_H
#define MMX3_ENGINE_HARDWARE_H

#include "helpers.h"

#define INIDISP 0x2100u
#define OAMADDL 0x2102u
#define OAMADDH 0x2103u
#define BGMODE 0x2105u
#define MOSAIC 0x2106u
#define BG1SC 0x2107u
#define BG2SC 0x2108u
#define BG3SC 0x2109u
#define BG12NBA 0x210Bu
#define BG34NBA 0x210Cu
#define BG1HOFS 0x210Du
#define BG1VOFS 0x210Eu
#define BG2HOFS 0x210Fu
#define BG2VOFS 0x2110u
#define BG3HOFS 0x2111u
#define BG3VOFS 0x2112u
#define VMAIN 0x2115u
#define VMADDL 0x2116u
#define VMADDH 0x2117u
#define VMDATAL 0x2118u
#define M7A 0x211Bu
#define M7B 0x211Cu
#define CGADD 0x2121u
#define W12SEL 0x2123u
#define W34SEL 0x2124u
#define WOBJSEL 0x2125u
#define TM 0x212Cu
#define TS 0x212Du
#define TMW 0x212Eu
#define TSW 0x212Fu
#define CGWSEL 0x2130u
#define CGADSUB 0x2131u
#define COLDATA 0x2132u
#define STAT78 0x213Fu
#define APUIO0 0x2140u
#define APUIO1 0x2141u
#define APUIO2 0x2142u
#define APUIO3 0x2143u
#define NMITIMEN 0x4200u
#define HTIMEL 0x4207u
#define HTIMEH 0x4208u
#define VTIMEL 0x4209u
#define VTIMEH 0x420Au
#define MDMAEN 0x420Bu
#define HDMAEN 0x420Cu
#define RDNMI 0x4210u
#define TIMEUP 0x4211u
#define HVBJOY 0x4212u
#define JOY1L 0x4218u
#define JOY2L 0x421Au
#define DMAP0 0x4300u
#define BBAD0 0x4301u
#define A1T0L 0x4302u
#define A1T0H 0x4303u
#define A1B0 0x4304u
#define DAS0L 0x4305u
#define DAS0H 0x4306u
#define DASB0 0x4307u
#define CX4_ROM_SOURCE 0x7F40u
#define CX4_COPY_SIZE 0x7F43u
#define CX4_COPY_TARGET 0x7F45u
#define CX4_COPY_START 0x7F47u
#define CX4_CACHE_PAGE 0x7F48u
#define CX4_PROGRAM_BASE 0x7F49u
#define CX4_LOCK_PAGES 0x7F4Cu
#define CX4_PAGE 0x7F4Du
#define CX4_RUN 0x7F4Fu
#define CX4_WAIT_STATES 0x7F50u
#define CX4_IRQ_OFF 0x7F51u
#define CX4_ROM_MODE 0x7F52u
#define CX4_STATUS 0x7F5Eu
#define CX4_NMI_VECTOR 0x7F6Au
#define CX4_IRQ_VECTOR 0x7F6Eu
#define CX4_REGISTERS 0x7F80u
#define CX4_RAM 0x6000u
#define TILE_PORT 0x18u
#define COLOUR_PORT 0x22u
#define NMI_ON 0x80u
#define PAD_READ_ON 0x01u
#define DMA_START_CYCLES 2u

static inline void start_dma(Game *g) {
    reg_write8(g, MDMAEN, 1u);
    for (uint32_t i = 0u; i < DMA_START_CYCLES; i++) {
        wait_a_little(g);
    }
}

static inline void copy_ram(Game *g, uint32_t to, uint32_t from, uint32_t size) {
    for (uint32_t i = 0u; i < size; i++) {
        set_ram8(g, to + i, ram8(g, from + i));
    }
}

static inline void mark_ram8(Game *g, uint32_t at, uint8_t bits) {
    set_ram8(g, at, ram8(g, at) | bits);
}

#endif
