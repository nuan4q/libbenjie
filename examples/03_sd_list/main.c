#include "benjie.h"

#define MAX_LIST 16

int main(void) {
    bj_oled_init();
    bj_input_init();

    bj_fat_t vol;
    bj_dirent_t items[MAX_LIST];
    int err = bj_fat_mount(&vol);
    int count = (err == 0) ? bj_fat_list_dir(&vol, 0, items, MAX_LIST) : 0;

    int sel = 0, scroll = 0;
    bj_input_t in = {0};
    for (;;) {
        bj_input_poll(&in);
        if (!in.hold && count > 0) {
            if ((in.e_up || in.e_vol_up) && sel > 0) { sel--; if (sel < scroll) scroll = sel; }
            if ((in.e_down || in.e_vol_down) && sel < count - 1) { sel++; if (sel >= scroll + 4) scroll = sel - 3; }
        }

        bj_fb_clear();
        bj_fb_rect(0, 0, 128, 9, 1);
        bj_fb_str(2, 1, "SD ROOT", 1);

        if (err != 0) {
            bj_fb_str_center(26, "NO SD CARD", 0);
        } else if (count == 0) {
            bj_fb_str_center(26, "EMPTY", 0);
        } else {
            for (int r = 0; r < 4 && (scroll + r) < count; r++) {
                int idx = scroll + r;
                int y = 13 + r * 12;
                int is_sel = (idx == sel);
                if (is_sel) bj_fb_rect(0, y - 1, 128, 9, 1);
                bj_fb_str_n(2, y, items[idx].name, 16, is_sel);
                if (items[idx].is_dir) bj_fb_str(106, y, "DIR", is_sel);
            }
        }
        bj_oled_flush();
        bj_delay_ms(30);
    }
}
