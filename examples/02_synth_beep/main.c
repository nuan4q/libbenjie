#include "benjie.h"

int main(void) {
    static const uint16_t freqs[5] = {262, 330, 392, 440, 523};
    int fi = 3;
    uint32_t vol = 36u;

    bj_init();

    bj_input_t in = {0};
    for (;;) {
        bj_input_poll(&in);
        if (!in.hold) {
            if (in.e_up && fi < 4) { fi++; bj_audio_beep(freqs[fi], 60); }
            if (in.e_down && fi > 0) { fi--; bj_audio_beep(freqs[fi], 60); }
            if (in.e_ok) bj_audio_beep(freqs[fi], 140);
            if (in.e_vol_up && vol < 63u) { vol = (vol + 3u > 63u) ? 63u : vol + 3u; bj_audio_set_vol(vol); }
            if (in.e_vol_down && vol > 0u) { vol = (vol > 3u) ? vol - 3u : 0u; bj_audio_set_vol(vol); }
        }

        bj_fb_clear();
        bj_fb_str_center(8, "SYNTH BEEP", 0);
        int x = bj_fb_str(18, 26, "HZ:  ", 0);
        bj_fb_uint(x, 26, freqs[fi], 0);
        x = bj_fb_str(18, 38, "VOL: ", 0);
        bj_fb_uint(x, 38, vol, 0);
        bj_fb_str_center(52, in.hold ? "LOCKED" : "OK=BEEP U/D=HZ", 0);
        bj_oled_flush();
        bj_delay_ms(30);
    }
}
