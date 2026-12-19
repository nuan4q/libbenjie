#include "benjie.h"

void bj_audio_set_vol(uint32_t vol) {
    if (vol > 63u) vol = 63u;
    DAC_ANACTL = (DAC_ANACTL & 0xffc0ffffu) | (vol << 16);
}

void bj_audio_init(uint32_t vol) {
    CMU_DEVRST   |= 0x00002000u;
    CMU_DEVCLKEN |= 0x00000800u;
    bj_delay_ms(5);

    DAC_ANACTL |= 0x00000800u; bj_delay_ms(5);
    DAC_ANACTL |= 0x20000000u; bj_delay_ms(5);
    DAC_ANACTL &= 0xffc0ffffu;

    DAC_PA |= 0x00004000u;
    DAC_PA = (DAC_PA & ~0x00003001u) | 0x00003000u; bj_delay_ms(10);
    DAC_ANACTL |= 0x00400000u; bj_delay_ms(10);
    DAC_PA |= 0x00008000u; bj_delay_ms(15);
    DAC_PA |= 0x00000200u;
    DAC_PA &= ~0x00008001u;
    DAC_PA &= ~0x00004001u;

    CMU_AUDCLK   = 0x00000500u;  /* 48 kHz + audio PLL enable */
    DAC_DIGCTL   = 0x00000003u;
    DAC_FIFOCTL  = 0x1bc00001u;
    DAC_ANACTL  |= 0xc4000000u;  /* bit 26 enables analog DAC output */
    DAC_FIFOCTL |= 0x80000001u;  /* bit 31 starts DAC FIFO drain */
    bj_audio_set_vol(vol);
}

void bj_audio_push_stereo(int16_t sample) {
    uint32_t w = ((uint32_t)(int32_t)sample) << 16;
    int t = 4000;
    while ((DAC_FIFOCTL & 0x10u) && --t > 0) bj_wdt_kick();
    DAC_DAT = w;
    t = 4000;
    while ((DAC_FIFOCTL & 0x10u) && --t > 0) bj_wdt_kick();
    DAC_DAT = w;
}

void bj_audio_beep(uint16_t freq_hz, uint16_t duration_ms) {
    if (freq_hz == 0) return;
    uint32_t total = (uint32_t)duration_ms * 48u;
    uint32_t half  = 24000u / (uint32_t)freq_hz;
    if (half < 4u) half = 4u;
    uint32_t cnt = 0;
    int sign = 1;
    for (uint32_t i = 0; i < total; i++) {
        bj_audio_push_stereo(sign ? 8000 : -8000);
        if (++cnt >= half) { cnt = 0; sign = !sign; }
    }
}
