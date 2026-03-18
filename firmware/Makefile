# BikeCharger Firmware Makefile
# Usage:
#   make                - Build target firmware (STM32F103)
#   make test           - Build and run host-side unit tests
#   make clean          - Remove build artifacts

# ─── Common ────────────────────────────────────────────────────────────
PROJECT   = bikecharger
BUILD_DIR = build

SRC_DIRS  = src/app src/drivers src/hal src/measurement src/persist src/gsm src/ui
INC_DIRS  = src/app src/config src/hal src/measurement src/persist src/gsm src/ui src/drivers

C_STD     = -std=c23
WARNINGS  = -Wall -Werror -Wextra -pedantic

# ─── Target Build (ARM Cortex-M3) ─────────────────────────────────────
TARGET_CC      = arm-none-eabi-gcc
TARGET_OBJCOPY = arm-none-eabi-objcopy
TARGET_SIZE    = arm-none-eabi-size

TARGET_CFLAGS  = $(C_STD) $(WARNINGS) -mcpu=cortex-m3 -mthumb \
                 -ffunction-sections -fdata-sections -Os \
                 $(addprefix -I,$(INC_DIRS))

TARGET_LDFLAGS = -mcpu=cortex-m3 -mthumb \
                 -Tlinker/stm32f103.ld \
                 -Wl,--gc-sections -Wl,-Map=$(BUILD_DIR)/$(PROJECT).map \
                 --specs=nosys.specs --specs=nano.specs

TARGET_BUILD   = $(BUILD_DIR)/target
TARGET_SRCS    = $(foreach d,$(SRC_DIRS),$(wildcard $(d)/*.c))
TARGET_OBJS    = $(patsubst %.c,$(TARGET_BUILD)/%.o,$(TARGET_SRCS))
STARTUP_SRC    = startup/startup_stm32f103.s
STARTUP_OBJ    = $(TARGET_BUILD)/startup/startup_stm32f103.o

.PHONY: all target test clean

all: target

target: $(BUILD_DIR)/$(PROJECT).elf $(BUILD_DIR)/$(PROJECT).hex $(BUILD_DIR)/$(PROJECT).bin
	@$(TARGET_SIZE) $(BUILD_DIR)/$(PROJECT).elf

$(BUILD_DIR)/$(PROJECT).elf: $(TARGET_OBJS) $(STARTUP_OBJ)
	@mkdir -p $(dir $@)
	$(TARGET_CC) $(TARGET_LDFLAGS) -o $@ $^

$(BUILD_DIR)/$(PROJECT).hex: $(BUILD_DIR)/$(PROJECT).elf
	$(TARGET_OBJCOPY) -O ihex $< $@

$(BUILD_DIR)/$(PROJECT).bin: $(BUILD_DIR)/$(PROJECT).elf
	$(TARGET_OBJCOPY) -O binary $< $@

$(TARGET_BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	$(TARGET_CC) $(TARGET_CFLAGS) -c -o $@ $<

$(TARGET_BUILD)/startup/%.o: startup/%.s
	@mkdir -p $(dir $@)
	$(TARGET_CC) -mcpu=cortex-m3 -mthumb -c -o $@ $<

# ─── Host Test Build (gcc x86/x64) ────────────────────────────────────
HOST_CC       = gcc
HOST_CFLAGS   = $(C_STD) $(WARNINGS) -g -O0 -DUNIT_TEST \
                $(addprefix -I,$(INC_DIRS)) \
                -I../tests/unity -I../tests/hal_sim

TEST_BUILD    = $(BUILD_DIR)/test

UNITY_SRC     = ../tests/unity/unity.c
HAL_SIM_SRCS  = $(wildcard ../tests/hal_sim/*.c)
APP_SRCS      = $(foreach d,src/app src/measurement src/persist src/gsm src/ui,$(wildcard $(d)/*.c))
TEST_SRCS     = $(wildcard ../tests/unit/*.c)

TEST_COMMON_OBJS = $(patsubst %.c,$(TEST_BUILD)/%.o,$(UNITY_SRC) $(HAL_SIM_SRCS) $(APP_SRCS))

test: $(patsubst ../tests/unit/%.c,$(TEST_BUILD)/%,$(TEST_SRCS))
	@echo "=== Running all tests ==="
	@for t in $^; do echo "--- $$t ---"; ./$$t || exit 1; done
	@echo "=== All tests passed ==="

$(TEST_BUILD)/%: ../tests/unit/%.c $(TEST_COMMON_OBJS)
	@mkdir -p $(dir $@)
	$(HOST_CC) $(HOST_CFLAGS) -o $@ $^

$(TEST_BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	$(HOST_CC) $(HOST_CFLAGS) -c -o $@ $<

# ─── Clean ──────────────────────────────────────────────────────────────
clean:
	rm -rf $(BUILD_DIR)
