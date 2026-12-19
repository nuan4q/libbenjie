#include "benjie.h"
#include "font5x7.h"

static uint8_t g_sleeping = 0;

static void oled_cmd(uint8_t cmd) {
    LCD_STATUS &= ~1u;
    LCD_DATA = cmd;
    bj_delay_loops(30u);
}

static void oled_data(uint8_t d) {
    LCD_STATUS |= 1u;
    LCD_DATA = d;
    bj_delay_loops(4u);
}

static void oled_set_pos(uint8_t page, uint8_t col) {
    oled_cmd((uint8_t)(0xB0u | (page & 0x07u)));
    oled_cmd((uint8_t)(0x10u | ((col >> 4) & 0x0Fu)));
    oled_cmd((uint8_t)(col & 0x0Fu));
}

/* Verified SSD1306 init sequence from Benjie S5 bootloader (internal charge pump 0x8D 0x14) */
static const uint8_t ssd1306_init_cmds[] = {
    0xae, 0x00, 0x10, 0x40, 0x81, 0xdf, 0xa1, 0xc8,
    0xa6, 0xa8, 0x3f, 0xd3, 0x00, 0xd5, 0x80, 0xd9,
    0xf1, 0xda, 0x12, 0xdd, 0x30, 0x20, 0x02, 0x8d,
    0x14, 0xa4, 0xaf
};

void bj_oled_init(void) {
    MFP_CTL0 = (MFP_CTL0 & 0xfc03ffffu) | 0x01140000u;
    MFP_CTL1 = (MFP_CTL1 & 0xc003ffffu) | 0x09240000u;
    MFP_CTL2 = (MFP_CTL2 & ~0x00000fffu) | 0x00000249u;

    CMU_DEVRST   |= 0x100u;
    CMU_DEVCLKEN |= 0x80u;
    CMU_LCDCLK   &= ~7u;
    LCD_OUT = 0;
    LCD_CFG = 0;
    CMU_MEMCLKSEL = (CMU_MEMCLKSEL & ~0x13u) | 0x02u;

    GPIOA_OUTEN |= BJ_PIN_OLED_CS;
    LCD_STATUS = (LCD_STATUS & 0x1fffffffu) | 0xa0000000u;
    GPIOA_DATA &= ~BJ_PIN_OLED_CS;

    GPIOA_OUTEN |= BJ_PIN_OLED_RST;
    GPIOA_DATA |= BJ_PIN_OLED_RST;  bj_delay_ms(10);
    GPIOA_DATA &= ~BJ_PIN_OLED_RST; bj_delay_ms(15);
    GPIOA_DATA |= BJ_PIN_OLED_RST;  bj_delay_ms(80);

    oled_cmd(ssd1306_init_cmds[0]);
    bj_delay_ms(80);
    for (uint32_t i = 1; i < sizeof(ssd1306_init_cmds); i++) {
        oled_cmd(ssd1306_init_cmds[i]);
    }
    g_sleeping = 0;
}

void bj_oled_set_contrast(uint8_t contrast) { oled_cmd(0x81u); oled_cmd(contrast); }
void bj_oled_set_invert(uint8_t invert)     { oled_cmd(invert ? 0xa7u : 0xa6u); }
void bj_oled_set_sleep(uint8_t sleep)       { g_sleeping = sleep; oled_cmd(sleep ? 0xaeu : 0xafu); }

void bj_oled_flush(void) {
    if (g_sleeping) return;
    for (uint8_t p = 0; p < 8; p++) {
        oled_set_pos(p, 0);
        const uint8_t *row = &BJ_FB_ADDR[(uint32_t)p << 7];
        for (int x = 0; x < 128; x++) oled_data(row[x]);
    }
}

void bj_fb_clear(void) {
    uint32_t *w = (uint32_t *)BJ_FB_ADDR;
    for (int i = 0; i < 256; i++) w[i] = 0;
}

void bj_fb_pixel(int x, int y, int on) {
    if ((unsigned)x >= 128u || (unsigned)y >= 64u) return;
    uint8_t m = (uint8_t)(1u << (y & 7));
    if (on) BJ_FB_ADDR[((y >> 3) << 7) + x] |= m;
    else    BJ_FB_ADDR[((y >> 3) << 7) + x] &= (uint8_t)~m;
}

void bj_fb_rect(int x, int y, int w, int h, int on) {
    for (int dy = 0; dy < h; dy++)
        for (int dx = 0; dx < w; dx++)
            bj_fb_pixel(x + dx, y + dy, on);
}

void bj_fb_box(int x, int y, int w, int h, int on) {
    bj_fb_rect(x, y, w, 1, on);
    bj_fb_rect(x, y + h - 1, w, 1, on);
    bj_fb_rect(x, y, 1, h, on);
    bj_fb_rect(x + w - 1, y, 1, h, on);
}

void bj_fb_round_box(int x, int y, int w, int h, int on) {
    bj_fb_rect(x + 2, y, w - 4, 1, on);
    bj_fb_rect(x + 2, y + h - 1, w - 4, 1, on);
    bj_fb_rect(x, y + 2, 1, h - 4, on);
    bj_fb_rect(x + w - 1, y + 2, 1, h - 4, on);
    bj_fb_pixel(x + 1, y + 1, on);
    bj_fb_pixel(x + w - 2, y + 1, on);
    bj_fb_pixel(x + 1, y + h - 2, on);
    bj_fb_pixel(x + w - 2, y + h - 2, on);
}

static int iabs(int v) { return (v < 0) ? -v : v; }

void bj_fb_line(int x0, int y0, int x1, int y1, int on) {
    int dx = iabs(x1 - x0), sx = (x0 < x1) ? 1 : -1;
    int dy = -iabs(y1 - y0), sy = (y0 < y1) ? 1 : -1;
    int err = dx + dy;
    for (int guard = 0; guard < 200; guard++) {
        bj_fb_pixel(x0, y0, on);
        if (x0 == x1 && y0 == y1) break;
        int e2 = err << 1;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

void bj_fb_circle(int cx, int cy, int r, int on) {
    int x = r, y = 0, err = 1 - x;
    while (x >= y) {
        bj_fb_pixel(cx + x, cy + y, on); bj_fb_pixel(cx + y, cy + x, on);
        bj_fb_pixel(cx - y, cy + x, on); bj_fb_pixel(cx - x, cy + y, on);
        bj_fb_pixel(cx - x, cy - y, on); bj_fb_pixel(cx - y, cy - x, on);
        bj_fb_pixel(cx + y, cy - x, on); bj_fb_pixel(cx + x, cy - y, on);
        y++;
        if (err < 0) err += 2 * y + 1;
        else { x--; err += 2 * (y - x) + 1; }
    }
}

void bj_fb_char(int x, int y, char ch, int inv) {
    if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 32);
    if (ch < 32 || ch > 95) ch = '?';
    const uint8_t *g = font5x7[ch - 32];
    for (int c = 0; c < 5; c++)
        for (int r = 0; r < 7; r++)
            bj_fb_pixel(x + c, y + r, inv ? !(g[c] & (1u << r)) : !!(g[c] & (1u << r)));
    if (inv) {
        for (int r = 0; r < 7; r++) bj_fb_pixel(x + 5, y + r, 1);
    }
}

int bj_fb_str(int x, int y, const char *s, int inv) {
    while (*s && x < 126) { bj_fb_char(x, y, *s++, inv); x += 6; }
    return x;
}

int bj_fb_str_n(int x, int y, const char *s, int max_chars, int inv) {
    int n = 0;
    while (*s && n < max_chars && x < 126) { bj_fb_char(x, y, *s++, inv); x += 6; n++; }
    return x;
}

void bj_fb_str_center(int y, const char *s, int inv) {
    int len = 0;
    while (s[len]) len++;
    int x = (128 - len * 6) >> 1;
    if (x < 0) x = 0;
    bj_fb_str(x, y, s, inv);
}

int bj_fb_uint(int x, int y, uint32_t val, int inv) {
    char buf[11];
    int n = 0;
    if (val == 0) { bj_fb_char(x, y, '0', inv); return x + 6; }
    while (val > 0 && n < 10) { buf[n++] = (char)('0' + (val % 10)); val /= 10; }
    while (n > 0) { bj_fb_char(x, y, buf[--n], inv); x += 6; }
    return x;
}

int bj_fb_int(int x, int y, int val, int inv) {
    if (val < 0) { bj_fb_char(x, y, '-', inv); x += 6; val = -val; }
    return bj_fb_uint(x, y, (uint32_t)val, inv);
}

int bj_fb_hex(int x, int y, uint32_t val, int digits, int inv) {
    static const char hx[] = "0123456789ABCDEF";
    for (int i = digits - 1; i >= 0; i--) {
        bj_fb_char(x, y, hx[(val >> (i * 4)) & 0xfu], inv);
        x += 6;
    }
    return x;
}

void bj_fb_icon24(int x, int y, const uint32_t rows[24], int inv) {
    for (int ry = 0; ry < 24; ry++) {
        uint32_t row = rows[ry];
        for (int rx = 0; rx < 24; rx++) {
            int bit = (int)((row >> rx) & 1u);
            if (inv) bit = !bit;
            if (bit) bj_fb_pixel(x + rx, y + ry, 1);
            else if (inv) bj_fb_pixel(x + rx, y + ry, 0);
        }
    }
}
