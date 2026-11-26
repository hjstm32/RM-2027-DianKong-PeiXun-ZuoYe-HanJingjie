# ---------------------------------------------------------------------------
# Makefile - STM32F103C8T6 SG90 舵机作业
#
# 依赖 arm-none-eabi-gcc（CLion 自带）与 mingw32-make
#   make          编译生成 build/firmware.elf / .hex / .bin
#   make flash    用 OpenOCD + ST-Link 烧录
#   make clean    清理
# ---------------------------------------------------------------------------
TARGET  := firmware
BUILD   := build

PREFIX  := arm-none-eabi-
CC      := $(PREFIX)gcc
OBJCOPY := $(PREFIX)objcopy
SIZE    := $(PREFIX)size

# 如果工具链不在 PATH 里，取消下面一行的注释并改成自己的路径
# export PATH := D:/CLion/CLion2026.2.2/arm/bin:$(PATH)

C_SOURCES := \
	startup/startup.c \
	Core/Src/main.c \
	Core/Src/oled.c \
	Core/Src/font8x16.c

C_INCLUDES := -ICore/Inc

OPT     := -O2
DEBUG   := -g3 -gdwarf-2
CPU     := -mcpu=cortex-m3 -mthumb

CFLAGS  := $(CPU) -std=gnu11 $(OPT) $(DEBUG) $(C_INCLUDES) \
           -Wall -Wextra -Wshadow \
           -ffunction-sections -fdata-sections \
           -fno-common -fstack-usage

LDSCRIPT := stm32f103c8.ld
LDFLAGS  := $(CPU) -T$(LDSCRIPT) -nostartfiles \
            -Wl,--gc-sections -Wl,-Map=$(BUILD)/$(TARGET).map,--cref \
            -Wl,--print-memory-usage
LIBS     := -lc -lgcc

OBJECTS := $(addprefix $(BUILD)/,$(notdir $(C_SOURCES:.c=.o)))
vpath %.c $(sort $(dir $(C_SOURCES)))

all: $(BUILD)/$(TARGET).elf $(BUILD)/$(TARGET).hex $(BUILD)/$(TARGET).bin

$(BUILD)/%.o: %.c | $(BUILD)
	$(CC) -c $(CFLAGS) $< -o $@

$(BUILD)/$(TARGET).elf: $(OBJECTS) $(LDSCRIPT) | $(BUILD)
	$(CC) $(OBJECTS) $(LDFLAGS) $(LIBS) -o $@
	$(SIZE) $@

$(BUILD)/%.hex: $(BUILD)/%.elf
	$(OBJCOPY) -O ihex $< $@

$(BUILD)/%.bin: $(BUILD)/%.elf
	$(OBJCOPY) -O binary -S $< $@

$(BUILD):
	mkdir -p $(BUILD)

flash: all
	openocd -f interface/stlink.cfg -f target/stm32f1x.cfg \
	        -c "program $(BUILD)/$(TARGET).elf verify reset exit"

clean:
	rm -rf $(BUILD)

.PHONY: all clean flash
