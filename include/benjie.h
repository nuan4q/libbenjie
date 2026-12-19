#ifndef BENJIE_H
#define BENJIE_H

#include <stdint.h>
#include "benjie_regs.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ================================================================
 * Core / Timing / Watchdog
 * ================================================================ */
void bj_init(void);                /* Initializes OLED, input, and DAC */
void bj_wdt_kick(void);
void bj_delay_loops(volatile uint32_t loops);
void bj_delay_ms(uint32_t ms);

/* ================================================================
 * SSD1306 128x64 OLED Display & Graphics
 * ================================================================ */
void bj_oled_init(void);
void bj_oled_set_contrast(uint8_t contrast);
void bj_oled_set_invert(uint8_t invert);
void bj_oled_set_sleep(uint8_t sleep);
void bj_oled_flush(void);

void bj_fb_clear(void);
void bj_fb_pixel(int x, int y, int on);
void bj_fb_rect(int x, int y, int w, int h, int on);
void bj_fb_box(int x, int y, int w, int h, int on);
void bj_fb_round_box(int x, int y, int w, int h, int on);
void bj_fb_line(int x0, int y0, int x1, int y1, int on);
void bj_fb_circle(int cx, int cy, int r, int on);
void bj_fb_char(int x, int y, char ch, int inv);
int  bj_fb_str(int x, int y, const char *s, int inv);
int  bj_fb_str_n(int x, int y, const char *s, int max_chars, int inv);
void bj_fb_str_center(int y, const char *s, int inv);
int  bj_fb_uint(int x, int y, uint32_t val, int inv);
int  bj_fb_int(int x, int y, int val, int inv);
int  bj_fb_hex(int x, int y, uint32_t val, int digits, int inv);
void bj_fb_icon24(int x, int y, const uint32_t rows[24], int inv);

/* ================================================================
 * Input (6 Touch + 3 LRADC + HOLD switch + BATADC)
 * ================================================================ */
typedef struct {
    uint8_t touch;     /* raw I2C touch bitmask */
    uint8_t lradc;     /* raw LRADC value (0x00=OK, 0x26=VOL-, 0x2C=VOL+, 0x3F=idle) */
    uint8_t bat_raw;   /* raw BATADC value */
    uint8_t bat_pct;   /* estimated 0..100% */
    uint8_t hold;      /* 1 when HOLD slide switch is locked (GPIOA1) */
    /* Held flags */
    uint8_t up, down, left, right, back, menu, ok, vol_up, vol_down;
    /* Rising-edge flags (suppressed when hold == 1) */
    uint8_t e_up, e_down, e_left, e_right, e_back, e_menu, e_ok, e_vol_up, e_vol_down;
} bj_input_t;

void bj_input_init(void);
void bj_input_poll(bj_input_t *in);
int  bj_bat_percent(uint8_t raw);

/* ================================================================
 * Audio DAC & Headphone Amplifier (48 kHz stereo PCM)
 * ================================================================ */
void bj_audio_init(uint32_t vol);   /* vol: 0..63 */
void bj_audio_set_vol(uint32_t vol);
void bj_audio_push_stereo(int16_t sample);
void bj_audio_beep(uint16_t freq_hz, uint16_t duration_ms);

/* ================================================================
 * microSD Host Controller (SDSC / SDHC) & Read-Only FAT16/FAT32
 * ================================================================ */
#define BJ_FAT_NAME_MAX 28

typedef struct {
    char     name[BJ_FAT_NAME_MAX];
    uint32_t size;
    uint32_t first_clus;
    uint8_t  is_dir;
} bj_dirent_t;

typedef struct {
    uint8_t  mounted;
    uint8_t  is_fat32;
    uint8_t  spc;
    uint32_t fat_lba;
    uint32_t root_dir_lba;
    uint32_t root_dir_secs;
    uint32_t data_lba;
    uint32_t root_clus;
    uint32_t cached_fat_sec;
} bj_fat_t;

int      bj_sd_init(void);
int      bj_sd_is_sdhc(void);
void     bj_sd_read_lba(uint32_t lba, uint8_t *buf_kseg1);

int      bj_fat_mount(bj_fat_t *vol);
uint32_t bj_fat_next_clus(bj_fat_t *vol, uint32_t clus);
int      bj_fat_list_dir(bj_fat_t *vol, uint32_t clus, bj_dirent_t *out, int max_items);

#ifdef __cplusplus
}
#endif

#endif /* BENJIE_H */
