# Benjie S5 (Actions ATJ2127) Hardware Reference

All values below were reverse-engineered from firmware dumps and **verified live on real hardware**.

## Memory Map (160 KB SRAM)

| Range | Purpose |
| --- | --- |
| `0xbfc00000 .. 0xbfc17fff` | Boot ROM (read-only) |
| `0xbfc18000 .. 0xbfc187ff` | `adfus.bin` USB ADFU loader |
| `0xbfc19000 .. 0xbfc24fff` | User bare-metal image (`48 KB`) |
| `0xbfc25400 .. 0xbfc257ff` | OLED 128×64 framebuffer (`1024 B`, uncached KSEG1) |
| `0xbfc25800 .. 0xbfc259ff` | SD sector buffer (`512 B`, uncached KSEG1) |
| `0xbfc25a00 .. 0xbfc25bff` | FAT sector cache (`512 B`, uncached KSEG1) |
| `0xbfc27f00` | Initial stack pointer (grows down) |

## OLED Display (SSD1306 128×64)

- **Panel controller:** SSD1306 (requires internal charge pump `0x8D 0x14`, NOT SH1106).
- **MFP setup:**
  - `0xc009002c = (x & 0xfc03ffff) | 0x01140000`
  - `0xc0090030 = (x & 0xc003ffff) | 0x09240000`
  - `0xc0090034 = (x & ~0x00000fff) | 0x00000249`
- **CMU:** `0xc0000008 |= 0x100`, `0xc0000000 |= 0x80`, `0xc0000020 &= ~7`, `0xc0000004 = (x & ~0x13) | 2`.
- **Control pins:** `GPIOA15` = `CS#` (LOW), `GPIOA0` = `RST#` (`1→0→1`), `0xc00d0008` bit 0 = `D/C` (`0`=CMD, `1`=DATA), bits `[31:29]` = `0b101`.

## Input & PMU

- **Touch IC (bit-banged I2C):** `SDA = GPIOA17`, `SCL = GPIOA18`, power enable `GPIOA22` = **LOW**, `LRADC_CTL |= 0x20`, `MFP_CTL1 |= 0x1f8`.
- **I2C protocol:** addr `0x2C` (`0x58` W / `0x59` R), reg `0x31`, read **2nd byte `b1`** (do not abort on NACK).
  - `UP=0x08`, `DOWN=0x04`, `LEFT=0x02`, `RIGHT=0x20`, `BACK=0x01`, `MENU=0x40`.
- **LRADC physical keys (`0xc002003c & 0x3f`):** idle `0x3F`, `PLAY/OK=0x00`, `VOL-=0x26`, `VOL+=0x2C`.
- **HOLD slide switch:** `GPIOA1` (`0xc0090008 & 0x02`, input enabled).
- **Power button:** `ONOFF_KEY (0xc0020054)` bit 31.
- **Battery:** `BATADC (0xc0020034 & 0x7f)`.

## microSD & DMA2

- **Host base:** `0xc0060000` (`SD_EN=0xc0060000` — set `0xc0`, **never write `0x80`**).
- **Mandatory pad power:** `0xc0000030 |= 0x03000000`, `GPIOB_INEN/OUTEN &= 0xfffff0f8`, `MFP_CTL2 &= 0x8007ffff`.
- **32-bit R1/R3/R6/R7 response:** `((SD_RSP1 & 0xff) << 24) | (SD_RSP0 >> 8)`.
- **CMD17 read via DMA2 (`0xc00c0050`):** `DMA_CTL=0x44`, `DMA_IRQEN &= ~4`, `DMA2_CTL=0x60` (do NOT write `DMA2_SRC`), `DMA2_DST=buf_kseg1`, `DMA2_CNT=512`, `SD_CTL=0xbf6b0004`, set `SD_CTL |= 0x80` and `DMA2_CTL |= 1`.

## Audio DAC & Headphone PA

- **MMIO base:** `0xc0050000`.
- `CMU_DEVRST |= 0x2000`, `CMU_DEVCLKEN |= 0x0800`, `CMU_AUDCLK (0xc000010c) = 0x0500`.
- `DAC_DIGCTL (0xc0050000) = 3`, `DAC_FIFOCTL (0xc0050004) = 0x1bc00001`, then `|= 0x80000001` (bit 31 = FIFO RUN, bit 4 `0x10` = FIFO FULL).
- `DAC_ANACTL (0xc0050010)`: set `0x00000800`, `0x20000000`, `0x00400000`, `0xc4000000` (bit 26 = analog DAC enable); volume in bits `[21:16]` (`0..63`).
- `DAC_PA (0xc0050014)`: set `0x4000`, `(x & ~0x3001) | 0x3000`, `0x8000`, `0x0200` (PA ON), clear `0x8001` and `0x4001`.
- `DAC_DAT (0xc0050008)`: write `((int32_t)sample16) << 16` twice (L then R) while `!(DAC_FIFOCTL & 0x10)`.

## Wireless / Connectivity

No Bluetooth or Wi-Fi hardware is present on the Benjie S5 (USB 2.0 Device/OTG, FM radio receiver, 3.5 mm audio out, mic/line-in only).
