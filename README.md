# libbenjie

![Benjie S5 running bare-metal Hello World via libbenjie](docs/hero_clean.jpg)

Bare-metal C SDK for the **Benjie S5** MP3 player (**Actions Semiconductor ATJ2127**, MIPS32/MIPS16e little-endian).

Runs 100% in **SRAM via USB ADFU** — **zero writes to internal NAND flash**.

## Features (all verified on real hardware)

- **SSD1306 128×64 OLED driver** — hardware init, contrast, invert, sleep, 1 KB framebuffer, primitives (`rect`, `box`, `round_box`, `line`, `circle`, 5×7 bitmap font, 24×24 icons)
- **Full input driver** — all 6 capacitive touch keys (bit-banged I2C), 3 physical `LRADC` buttons (`OK`, `VOL+`, `VOL-`), `HOLD` slide switch (`GPIOA1`), and `BATADC` battery reading
- **Audio DAC & headphone PA** — 48 kHz stereo PCM output, hardware volume (`0..63`), simple tone/beep generator
- **microSD (SDSC/SDHC) & read-only FAT16/FAT32** — DMA2 sector reads, MBR & superfloppy support, FAT cluster chaining, LFN & 8.3 directory listing
- **Zero libc / zero floating-point dependencies** — compact MIPS16e freestanding C99

## Repository Layout

```text
libbenjie/
├── include/
│   ├── benjie.h         # Unified public API
│   └── benjie_regs.h    # Verified ATJ2127 MMIO register map
├── src/
│   ├── start.S          # MIPS32 entry stub (sets stack, zeros .bss, calls main)
│   ├── core.c           # Delay, watchdog, memcpy/memset, bj_init()
│   ├── oled.c           # SSD1306 driver & graphics primitives
│   ├── font5x7.h        # Crisp 5x7 ASCII bitmap font
│   ├── input.c          # I2C touch, LRADC, HOLD switch, BATADC
│   ├── audio.c          # DAC + headphone PA driver
│   ├── sd.c             # SD/MMC host controller + DMA2 driver
│   └── fat.c            # Read-only FAT16/FAT32 parser (LFN + 8.3)
├── ld/
│   └── benjie_ram.ld    # 48 KB RAM linker script (0xbfc19000)
├── examples/
│   ├── 01_hello_oled/   # Hello World + battery + HOLD status
│   ├── 02_synth_beep/   # Interactive DAC tone generator
│   └── 03_sd_list/      # microSD FAT16/FAT32 root browser
├── docs/
│   └── HARDWARE.md      # Detailed hardware pinout & notes
├── Makefile
└── LICENSE              # MIT
```

## Quick Start

### 1. Toolchain

Install a bare-metal `mipsel-none-elf-gcc` toolchain (tested with GCC 13.1.0).

### 2. Build library & examples

```sh
make
```

Outputs `build/libbenjie.a` and:
- `build/01_hello_oled.bin`
- `build/02_synth_beep.bin`
- `build/03_sd_list.bin`

### 3. Run in RAM via ADFU (Safe — no NAND writes)

Enter ADFU mode on the Benjie S5 (`Reset`, then hold `Vol-` while connecting USB; device appears as `10d6:10d6`).

On Windows (with WinUSB driver installed via Zadig) or Linux:

```sh
actions_dump chip 2127 simple_switch 0xbfc18000 adfus.bin simple_exec 0xbfc19000 build/01_hello_oled.bin 2000
```

Resetting the player always returns it immediately to stock firmware.

## Minimal Example

```c
#include "benjie.h"

int main(void) {
    bj_oled_init();
    bj_input_init();

    bj_fb_clear();
    bj_fb_round_box(4, 4, 120, 56, 1);
    bj_fb_str_center(28, "HELLO BENJIE!", 0);
    bj_oled_flush();

    for (;;) {
        bj_wdt_kick();
        bj_delay_ms(50);
    }
}
```

## Credits & Related Projects

- [ilyakurdyukov/actions_flash](https://github.com/ilyakurdyukov/actions_flash) & [kilicdev/actions_flash](https://github.com/kilicdev/actions_flash) — ADFU loader (`actions_dump` / `adfus.bin`), NAND dumping, and ATJ2127 research
- [nfd/atj2127decrypt](https://github.com/nfd/atj2127decrypt) — ATJ2127 firmware decryption utilities
- [Suber/PD196_ATJ2127](https://github.com/Suber/PD196_ATJ2127) — ATJ2127 / US212A documentation archive
- [Rockbox `atjboottool`](https://github.com/Rockbox/rockbox/tree/master/utils/atj2137/atjboottool) — Actions `.fw` container tools

## License

MIT — see [LICENSE](LICENSE).
