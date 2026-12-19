#include "benjie.h"

void bj_wdt_kick(void) {
    WDT_CTL |= 1u;
}

void bj_delay_loops(volatile uint32_t loops) {
    while (loops--) __asm__ volatile("nop");
}

void bj_delay_ms(uint32_t ms) {
    while (ms--) {
        bj_wdt_kick();
        bj_delay_loops(1000u);
    }
}

void bj_init(void) {
    bj_oled_init();
    bj_input_init();
    bj_audio_init(36u);
}

void *memcpy(void *dst, const void *src, unsigned int n) {
    uint8_t *d = (uint8_t *)dst;
    const uint8_t *s = (const uint8_t *)src;
    while (n--) *d++ = *s++;
    return dst;
}

void *memset(void *dst, int c, unsigned int n) {
    uint8_t *d = (uint8_t *)dst;
    while (n--) *d++ = (uint8_t)c;
    return dst;
}
