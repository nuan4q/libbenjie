#include "benjie.h"

int main(void) {
    bj_oled_init();
    bj_input_init();

    bj_input_t in = {0};
    for (;;) {
        bj_input_poll(&in);

        bj_fb_clear();
        bj_fb_round_box(4, 4, 120, 56, 1);
        bj_fb_str_center(14, "HELLO WORLD!", 0);
        bj_fb_str_center(26, "LIBBENJIE SDK", 0);

        int x = bj_fb_str(18, 42, "BAT:", 0);
        x = bj_fb_uint(x, 42, in.bat_pct, 0);
        bj_fb_str(x, 42, "%", 0);
        bj_fb_str(74, 42, in.hold ? "LOCK" : "OPEN", 0);

        bj_oled_flush();
        bj_delay_ms(40);
    }
}
