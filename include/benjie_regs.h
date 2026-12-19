#ifndef BENJIE_REGS_H
#define BENJIE_REGS_H

#include <stdint.h>

#define BJ_REG32(addr) (*(volatile uint32_t *)(addr))
#define BJ_REG8(addr)  (*(volatile uint8_t  *)(addr))

/* ---- Clock Management Unit (CMU) ---- */
#define CMU_DEVCLKEN   BJ_REG32(0xc0000000u)
#define CMU_MEMCLKSEL  BJ_REG32(0xc0000004u)
#define CMU_DEVRST     BJ_REG32(0xc0000008u)
#define CMU_SDCLK      BJ_REG32(0xc0000014u)
#define CMU_LCDCLK     BJ_REG32(0xc0000020u)
#define CMU_PAD_PWR    BJ_REG32(0xc0000030u)
#define CMU_AUDCLK     BJ_REG32(0xc000010cu)

/* ---- PMU / LRADC / BATADC ---- */
#define PMU_CTL_18     BJ_REG8(0xc0020018u)
#define LRADC_CTL      BJ_REG32(0xc0020030u)
#define BATADC_DATA    BJ_REG32(0xc0020034u)
#define LRADC_DATA     BJ_REG32(0xc002003cu)
#define ONOFF_KEY      BJ_REG32(0xc0020054u)

/* ---- Audio DAC & Headphone PA ---- */
#define DAC_DIGCTL     BJ_REG32(0xc0050000u)
#define DAC_FIFOCTL    BJ_REG32(0xc0050004u)
#define DAC_DAT        BJ_REG32(0xc0050008u)
#define DAC_ANACTL     BJ_REG32(0xc0050010u)
#define DAC_PA         BJ_REG32(0xc0050014u)

/* ---- SD/MMC Host Controller ---- */
#define SD_EN          BJ_REG32(0xc0060000u)
#define SD_CTL         BJ_REG32(0xc0060004u)
#define SD_STATE       BJ_REG32(0xc0060008u)
#define SD_CMD         BJ_REG32(0xc006000cu)
#define SD_ARG         BJ_REG32(0xc0060010u)
#define SD_RSP0        BJ_REG32(0xc0060014u)
#define SD_RSP1        BJ_REG32(0xc0060018u)
#define SD_BLK_SIZE    BJ_REG32(0xc006002cu)
#define SD_BLK_NUM     BJ_REG32(0xc0060030u)

/* ---- GPIO / MFP / Pads ---- */
#define GPIOA_OUTEN    BJ_REG32(0xc0090000u)
#define GPIOA_INEN     BJ_REG32(0xc0090004u)
#define GPIOA_DATA     BJ_REG32(0xc0090008u)
#define GPIOB_OUTEN    BJ_REG32(0xc0090014u)
#define GPIOB_INEN     BJ_REG32(0xc0090018u)
#define MFP_CTL0       BJ_REG32(0xc009002cu)
#define MFP_CTL1       BJ_REG32(0xc0090030u)
#define MFP_CTL2       BJ_REG32(0xc0090034u)
#define PAD_CTL_40     BJ_REG32(0xc0090040u)
#define PAD_CTL_50     BJ_REG32(0xc0090050u)
#define PAD_CTL_54     BJ_REG32(0xc0090054u)

/* ---- DMA2 (used by SD card read) ---- */
#define DMA_CTL        BJ_REG32(0xc00c0004u)
#define DMA_IRQEN      BJ_REG32(0xc00c0008u)
#define DMA2_CTL       BJ_REG32(0xc00c0050u)
#define DMA2_DST       BJ_REG32(0xc00c0060u)
#define DMA2_CNT       BJ_REG32(0xc00c0068u)

/* ---- LCD / OLED Parallel Interface ---- */
#define LCD_OUT        BJ_REG32(0xc00d0004u)
#define LCD_STATUS     BJ_REG32(0xc00d0008u)
#define LCD_CFG        BJ_REG32(0xc00d000cu)
#define LCD_DATA       BJ_REG32(0xc00d0010u)

/* ---- Watchdog Timer ---- */
#define WDT_CTL        BJ_REG32(0xc012001cu)

/* ---- Verified GPIO Pin Masks ---- */
#define BJ_PIN_OLED_RST  (1u << 0)   /* GPIOA0  */
#define BJ_PIN_HOLD      (1u << 1)   /* GPIOA1  */
#define BJ_PIN_OLED_CS   (1u << 15)  /* GPIOA15 */
#define BJ_PIN_I2C_SDA   (1u << 17)  /* GPIOA17 */
#define BJ_PIN_I2C_SCL   (1u << 18)  /* GPIOA18 */
#define BJ_PIN_TOUCH_EN  (1u << 22)  /* GPIOA22 (active LOW) */

/* ---- Verified Capacitive Touch Key Bits (I2C addr 0x2C, reg 0x31, byte 1) ---- */
#define BJ_KEY_BACK      0x01u
#define BJ_KEY_LEFT      0x02u
#define BJ_KEY_DOWN      0x04u
#define BJ_KEY_UP        0x08u
#define BJ_KEY_RIGHT     0x20u
#define BJ_KEY_MENU      0x40u

/* ---- Uncached KSEG1 SRAM scratch buffers ---- */
#define BJ_FB_ADDR       ((uint8_t *)0xbfc25400u)  /* 1024 B */
#define BJ_SD_SEC_BUF    ((uint8_t *)0xbfc25800u)  /*  512 B */
#define BJ_FAT_SEC_BUF   ((uint8_t *)0xbfc25a00u)  /*  512 B */

#endif /* BENJIE_REGS_H */
