OUTPUT_FORMAT("elf32-littlemips")
OUTPUT_ARCH(mips)

/*
 * Benjie S5 (Actions ATJ2127) RAM Execution Layout
 *
 * Total SRAM: 160 KB (0xbfc00000 .. 0xbfc28000)
 * - 0xbfc18000 .. 0xbfc18800 : ADFU loader (adfus.bin)
 * - 0xbfc19000 .. 0xbfc25000 : User code, rodata, data, bss (48 KB)
 * - 0xbfc25400 .. 0xbfc26400 : Uncached OLED framebuffer & SD/FAT buffers
 * - 0xbfc27f00               : Initial stack pointer (grows down)
 */
IMAGE_START = DEFINED(IMAGE_START) ? IMAGE_START : 0xbfc19000;
IMAGE_SIZE  = 0xC000;

ENTRY(_start)
SECTIONS {
    . = IMAGE_START;
    __image_start = .;

    .text : {
        *(.text._start)
        *(.text .text.*)
        *(.rodata .rodata.* .gnu.linkonce.r.*)
        *(.data .data.* .gnu.linkonce.d.*)
    }

    .bss : {
        __bss_start = .;
        *(.sbss*)
        *(.bss .bss.* .gnu.linkonce.b.*)
        __bss_end = .;
    }

    __image_end = .;
    ASSERT(__image_end - IMAGE_START <= IMAGE_SIZE, "libbenjie image overflow (>48 KB)")

    .junk : { *(.shstrtab) }
    /DISCARD/ : { *(*) }
}
