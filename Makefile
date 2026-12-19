CROSS   ?= mipsel-none-elf-
CC      := $(CROSS)gcc
AR      := $(CROSS)ar
OBJCOPY := $(CROSS)objcopy
SIZE    := $(CROSS)size

BUILD   := build
LD      := ld/benjie_ram.ld
ADDR    := 0xbfc19000

CFLAGS  := -Os -G 0 -std=c99 -fno-PIE -ffreestanding -mno-abicalls -mips16 \
           -fno-strict-aliasing -fno-builtin -Wall -Wextra -Iinclude
LDFLAGS := -nostartfiles -nodefaultlibs -nostdlib -Wl,-T,$(LD) -Wl,-z,notext \
           -Wl,--defsym,IMAGE_START=$(ADDR)

LIB_SRCS := src/core.c src/oled.c src/input.c src/audio.c src/sd.c src/fat.c
LIB_OBJS := $(patsubst src/%.c,$(BUILD)/lib/%.o,$(LIB_SRCS))
START_O  := $(BUILD)/lib/start.o

EXAMPLES := 01_hello_oled 02_synth_beep 03_sd_list
EX_BINS  := $(patsubst %,$(BUILD)/%.bin,$(EXAMPLES))

.PHONY: all clean lib examples

all: lib examples

lib: $(BUILD)/libbenjie.a

examples: $(EX_BINS)

$(BUILD)/lib:
	@mkdir -p $(BUILD)/lib

$(START_O): src/start.S | $(BUILD)/lib
	$(CC) -G 0 -mno-abicalls -fno-PIE -c $< -o $@

$(BUILD)/lib/%.o: src/%.c include/benjie.h include/benjie_regs.h | $(BUILD)/lib
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/libbenjie.a: $(LIB_OBJS)
	$(AR) rcs $@ $^

$(BUILD)/%.elf: examples/%/main.c $(START_O) $(BUILD)/libbenjie.a $(LD)
	$(CC) $(CFLAGS) -c $< -o $(BUILD)/$*.o
	$(CC) $(LDFLAGS) $(START_O) $(BUILD)/$*.o $(BUILD)/libbenjie.a -o $@
	$(SIZE) $@

$(BUILD)/%.bin: $(BUILD)/%.elf
	$(OBJCOPY) -O binary $< $@

clean:
	rm -rf $(BUILD)
