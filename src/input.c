#include "benjie.h"

static bj_input_t g_prev;

static void i2c_delay(void) { bj_delay_loops(28u); }
static void sda_out(void)   { GPIOA_INEN &= ~BJ_PIN_I2C_SDA; GPIOA_OUTEN |= BJ_PIN_I2C_SDA; }
static void sda_in(void)    { GPIOA_OUTEN &= ~BJ_PIN_I2C_SDA; GPIOA_INEN |= BJ_PIN_I2C_SDA; }
static void sda_set(int v)  { if (v) GPIOA_DATA |= BJ_PIN_I2C_SDA; else GPIOA_DATA &= ~BJ_PIN_I2C_SDA; }
static void scl_set(int v)  { if (v) GPIOA_DATA |= BJ_PIN_I2C_SCL; else GPIOA_DATA &= ~BJ_PIN_I2C_SCL; }
static int  sda_get(void)   { return (GPIOA_DATA & BJ_PIN_I2C_SDA) ? 1 : 0; }

void bj_input_init(void) {
    LRADC_CTL |= 0x20u;
    bj_delay_ms(15);
    MFP_CTL1 |= 0x000001f8u;
    GPIOA_OUTEN |= BJ_PIN_I2C_SCL | BJ_PIN_I2C_SDA;
    GPIOA_DATA &= ~BJ_PIN_I2C_SDA;
    PMU_CTL_18 &= (uint8_t)~0x21u;
    GPIOA_OUTEN |= BJ_PIN_TOUCH_EN;
    GPIOA_DATA &= ~BJ_PIN_TOUCH_EN; /* active LOW powers touch IC */
    GPIOA_OUTEN &= ~BJ_PIN_HOLD;
    GPIOA_INEN  |=  BJ_PIN_HOLD;
    bj_delay_ms(15);
    sda_set(1);
    scl_set(1);
    i2c_delay();
}

static void i2c_start(void) {
    sda_out(); sda_set(1); i2c_delay(); scl_set(1); i2c_delay();
    sda_set(0); i2c_delay(); scl_set(0); i2c_delay();
}

static void i2c_stop(void) {
    sda_out(); scl_set(0); i2c_delay(); sda_set(0); i2c_delay();
    scl_set(1); i2c_delay(); sda_set(1); i2c_delay();
}

static void i2c_write(uint8_t b) {
    sda_out();
    for (int i = 0; i < 8; i++) {
        scl_set(0);
        sda_set((b & 0x80u) ? 1 : 0);
        i2c_delay();
        scl_set(1);
        i2c_delay();
        b <<= 1;
    }
    scl_set(0);
}

static void i2c_wait_ack(void) {
    sda_in(); sda_set(1); i2c_delay(); scl_set(1); i2c_delay();
    (void)sda_get();
    scl_set(0); i2c_delay(); sda_out();
}

static uint8_t i2c_read(void) {
    uint8_t v = 0;
    sda_in();
    for (int i = 0; i < 8; i++) {
        v <<= 1;
        scl_set(0); i2c_delay(); scl_set(1); i2c_delay();
        if (sda_get()) v |= 1u;
    }
    scl_set(0);
    return v;
}

static void i2c_ack(int ack) {
    sda_out(); scl_set(0); i2c_delay();
    sda_set(ack ? 0 : 1); i2c_delay();
    scl_set(1); i2c_delay(); scl_set(0); i2c_delay();
}

static uint8_t touch_read_raw(void) {
    i2c_start(); i2c_write(0x58u); i2c_wait_ack();
    i2c_write(0x31u); i2c_wait_ack();
    i2c_start(); i2c_write(0x59u); i2c_wait_ack();
    (void)i2c_read(); i2c_ack(1);
    uint8_t b1 = i2c_read(); i2c_ack(0);
    i2c_stop();
    return b1;
}

int bj_bat_percent(uint8_t raw) {
    const int min_adc = 0x46, max_adc = 0x68;
    if ((int)raw <= min_adc) return 0;
    if ((int)raw >= max_adc) return 100;
    return (((int)raw - min_adc) * 100) / (max_adc - min_adc);
}

void bj_input_poll(bj_input_t *in) {
    uint8_t t = touch_read_raw();
    uint8_t a = (uint8_t)(LRADC_DATA & 0x3fu);
    uint8_t b = (uint8_t)(BATADC_DATA & 0x7fu);
    uint8_t h = (GPIOA_DATA & BJ_PIN_HOLD) ? 1u : 0u;

    in->touch   = t;
    in->lradc   = a;
    in->bat_raw = b;
    in->bat_pct = (uint8_t)bj_bat_percent(b);
    in->hold    = h;

    in->up       = (t & BJ_KEY_UP)    ? 1u : 0u;
    in->down     = (t & BJ_KEY_DOWN)  ? 1u : 0u;
    in->left     = (t & BJ_KEY_LEFT)  ? 1u : 0u;
    in->right    = (t & BJ_KEY_RIGHT) ? 1u : 0u;
    in->back     = (t & BJ_KEY_BACK)  ? 1u : 0u;
    in->menu     = (t & BJ_KEY_MENU)  ? 1u : 0u;
    in->ok       = (a < 0x10u) ? 1u : 0u;
    in->vol_down = (a >= 0x18u && a <= 0x29u) ? 1u : 0u;
    in->vol_up   = (a >= 0x2au && a <= 0x35u) ? 1u : 0u;

    if (h) {
        in->e_up = in->e_down = in->e_left = in->e_right = 0;
        in->e_back = in->e_menu = in->e_ok = in->e_vol_up = in->e_vol_down = 0;
    } else {
        in->e_up       = (in->up       && !g_prev.up);
        in->e_down     = (in->down     && !g_prev.down);
        in->e_left     = (in->left     && !g_prev.left);
        in->e_right    = (in->right    && !g_prev.right);
        in->e_back     = (in->back     && !g_prev.back);
        in->e_menu     = (in->menu     && !g_prev.menu);
        in->e_ok       = (in->ok       && !g_prev.ok);
        in->e_vol_up   = (in->vol_up   && !g_prev.vol_up);
        in->e_vol_down = (in->vol_down && !g_prev.vol_down);
    }
    g_prev = *in;
}
