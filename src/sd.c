#include "benjie.h"

static uint32_t g_is_sdhc = 0;

static uint32_t sd_rsp32(void) {
    return ((SD_RSP1 & 0xffu) << 24) | (SD_RSP0 >> 8);
}

static uint32_t sd_cmd(uint32_t cmd, uint32_t arg, uint32_t ctl_mode) {
    SD_CMD = cmd;
    SD_ARG = arg;
    SD_CTL = ctl_mode | 0x80u;
    int t = 80000;
    while ((SD_CTL & 0x80u) && --t > 0) bj_wdt_kick();
    return SD_STATE;
}

int bj_sd_is_sdhc(void) {
    return (int)g_is_sdhc;
}

int bj_sd_init(void) {
    /* Mandatory pad & power gating setup from ATJ2127 SD driver */
    GPIOB_INEN   &= 0xfffff0f8u;
    GPIOB_OUTEN  &= 0xfffff0f8u;
    MFP_CTL2     &= 0x8007ffffu;
    CMU_PAD_PWR  |= 0x03000000u;
    PAD_CTL_40   |= 0x180u;

    CMU_SDCLK     = 2u;
    CMU_DEVRST   |= 8u;
    CMU_DEVCLKEN &= ~8u;
    bj_delay_ms(2);
    CMU_DEVCLKEN |= 8u;
    bj_delay_ms(2);

    PAD_CTL_50   |= 0x48000000u;
    PAD_CTL_54   |= 0x00015400u;
    SD_EN         = 0xc0u; /* Never write 0x80 here */

    /* Send 75 idle clocks */
    SD_CTL = 0x001f00e8u;
    int t = 16000;
    while ((SD_CTL & 0x80u) && --t > 0) bj_wdt_kick();

    sd_cmd(0, 0, 0x20u);
    sd_cmd(8, 0x000001aau, 0x01u);

    uint32_t ocr = 0;
    for (int i = 0; i < 60; i++) {
        sd_cmd(55, 0, 0x01u);
        sd_cmd(41, 0x40ff8000u, 0x03u);
        ocr = sd_rsp32();
        if (ocr & 0x80000000u) break;
        bj_delay_ms(8);
    }
    if (!(ocr & 0x80000000u)) return -1;

    g_is_sdhc = (ocr & 0x40000000u) ? 1u : 0u;
    sd_cmd(2, 0, 0x02u);
    sd_cmd(3, 0, 0x01u);
    uint32_t rca = sd_rsp32() & 0xffff0000u;
    sd_cmd(7, rca, 0x01u);
    if (!g_is_sdhc) sd_cmd(16, 512u, 0x01u);
    CMU_SDCLK = 0x08u;
    return 0;
}

void bj_sd_read_lba(uint32_t lba, uint8_t *buf_kseg1) {
    uint32_t addr = g_is_sdhc ? lba : (lba << 9);
    DMA2_CTL  = 0u;
    DMA_CTL   = 0x44u;
    DMA_IRQEN &= ~4u;
    DMA2_CTL  = 0x60u;
    DMA2_DST  = (uint32_t)buf_kseg1;
    DMA2_CNT  = 512u;

    SD_ARG      = addr;
    SD_CMD      = 17u;
    SD_CTL      = 0xbf6b0004u;
    SD_BLK_NUM  = 1u;
    SD_BLK_SIZE = 512u;
    SD_CTL     |= 0x80u;
    DMA2_CTL   |= 1u;

    int t = 150000;
    while (((SD_CTL & 0x80u) || (DMA2_CTL & 1u)) && --t > 0) bj_wdt_kick();
    DMA2_CTL &= ~1u;
}
