# Makefile for Minimal RTOS
# Target: ARM Cortex-M4 (STM32F4)

# Project name
PROJECT = minimal_rtos

# Toolchain
PREFIX = arm-none-eabi-
CC = $(PREFIX)gcc
AS = $(PREFIX)as
LD = $(PREFIX)ld
OBJCOPY = $(PREFIX)objcopy
OBJDUMP = $(PREFIX)objdump
SIZE = $(PREFIX)size

# Directories
SRC_DIR = src
INC_DIR = include
STARTUP_DIR = startup
BUILD_DIR = build

# Source files
C_SOURCES = \
    $(SRC_DIR)/main.c \
    $(SRC_DIR)/kernel.c \
    $(SRC_DIR)/port.c \
    $(STARTUP_DIR)/startup.c

# Include paths
INCLUDES = -I$(INC_DIR)

# Compiler flags
CPU = -mcpu=cortex-m4
FPU = -mfpu=fpv4-sp-d16
FLOAT_ABI = -mfloat-abi=hard
MCU = $(CPU) -mthumb $(FPU) $(FLOAT_ABI)

CFLAGS = $(MCU)
CFLAGS += $(INCLUDES)
CFLAGS += -Wall -Wextra
CFLAGS += -fdata-sections -ffunction-sections
CFLAGS += -g -O0  # Debug build with no optimization
CFLAGS += -std=c11

# Linker flags
LDFLAGS = $(MCU)
LDFLAGS += -T$(STARTUP_DIR)/stm32f4.ld
LDFLAGS += -Wl,--gc-sections
LDFLAGS += -Wl,-Map=$(BUILD_DIR)/$(PROJECT).map
LDFLAGS += --specs=nosys.specs
LDFLAGS += --specs=nano.specs

# Object files
OBJECTS = $(addprefix $(BUILD_DIR)/, $(notdir $(C_SOURCES:.c=.o)))

# Default target
all: $(BUILD_DIR)/$(PROJECT).elf $(BUILD_DIR)/$(PROJECT).bin $(BUILD_DIR)/$(PROJECT).hex
	@echo "Build complete!"
	@$(SIZE) $(BUILD_DIR)/$(PROJECT).elf

# Create build directory
$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

# Compile C files
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)
	@echo "Compiling $<..."
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: $(STARTUP_DIR)/%.c | $(BUILD_DIR)
	@echo "Compiling $<..."
	$(CC) $(CFLAGS) -c $< -o $@

# Link
$(BUILD_DIR)/$(PROJECT).elf: $(OBJECTS)
	@echo "Linking..."
	$(CC) $(LDFLAGS) $(OBJECTS) -o $@

# Generate binary file
$(BUILD_DIR)/$(PROJECT).bin: $(BUILD_DIR)/$(PROJECT).elf
	@echo "Creating binary..."
	$(OBJCOPY) -O binary $< $@

# Generate hex file
$(BUILD_DIR)/$(PROJECT).hex: $(BUILD_DIR)/$(PROJECT).elf
	@echo "Creating hex..."
	$(OBJCOPY) -O ihex $< $@

# Disassembly
disasm: $(BUILD_DIR)/$(PROJECT).elf
	$(OBJDUMP) -d $< > $(BUILD_DIR)/$(PROJECT).asm

# Clean
clean:
	rm -rf $(BUILD_DIR)

# Debug info
info:
	@echo "Source files: $(C_SOURCES)"
	@echo "Object files: $(OBJECTS)"

# Phony targets
.PHONY: all clean disasm info
