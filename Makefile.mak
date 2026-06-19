#=======================================USER CONFIGURATION===========================================#
# Enter the name of the .c file in the src directory that you want to compile and flash to STM32 (no .c extension needed)
APP_NAME = 008_dma_configuration
# Select compilation mode (Default: 0 - No Semihosting)
USE_SEMIHOSTING ?= 0

#===============================================DIRECTORIES=========================================#
# Source Files
SRC_DIR = src
DRIVER_SRC_DIR = driver/src
STARTUP_DIR = startup

# Header Files
INC_DIR = inc
CMSIS_DEVICE_DIR = CMSIS/device/inc
CMSIS_CORTEX_DIR = CMSIS/arm/inc
DRIVER_INC_DIR = driver/inc
INCLUDE_DIR = $(INC_DIR) $(DRIVER_INC_DIR) $(CMSIS_DEVICE_DIR) $(CMSIS_CORTEX_DIR)

# Folder
BUILD_DIR = build
# Application name
TARGET = $(BUILD_DIR)/$(APP_NAME)

#=================================================TOOLCHAIN========================================#
CC = arm-none-eabi-gcc
OBJCOPY = arm-none-eabi-objcopy
SIZE = arm-none-eabi-size

#===============================================MCU================================================#
CPU = cortex-m4
FPU = fpv4-sp-d16
MCU_FLAGS = -mcpu=$(CPU) -mthumb -mfloat-abi=hard -mfpu=$(FPU)

#========================================COMPILER AND LINKER FLAGS=================================#
# Compiler
# -std=gnu11: Use C11 language standard
# -Wall: Show all warnings (if any)
# -g: Embed debug symbols into .o and .elf files to help with debugging
# -Os: Optimize code 
# -ffunction-sections -fdata-sections: Separate functions and variables into their own sections so the Linker
# can remove unused code (Dead code).
# -I: Tells the compiler when it sees .h files included in .c files, search for them in the src, driver/src directories
CFLAGS = -c $(MCU_FLAGS) 
CFLAGS += -std=gnu11 
CFLAGS += -Wall 
CFLAGS += -g -Os
CFLAGS += -ffunction-sections -fdata-sections 
CFLAGS += $(addprefix -I, $(INCLUDE_DIR))

# Linker
# -Wl,-Map=...: Create a map file to view detailed addresses of sections (optional)
# -T: Provide the Linker Script
# --gc-sections: Flag instructing the Linker to remove dead code.
# -lc -lm: Standard C and math libraries
# -u _printf_float: Support displaying the floating-point number
LD_SCRIPTS = stm32f407.ld
LDFLAGS = $(MCU_FLAGS) 
LDFLAGS += -T $(LD_SCRIPTS)
LDFLAGS += -Wl,-Map=$(TARGET).map,--gc-sections
LDFLAGS += -lc -lm
# LDFLAGS += -u _printf_float

#========================================SEMIHOSTING================================================#
ifeq ($(USE_SEMIHOSTING), 1)
LDFLAGS += --specs=nano.specs --specs=rdimon.specs -lrdimon
APP_SRC = $(SRC_DIR)/$(APP_NAME).c
else
LDFLAGS += --specs=nano.specs
APP_SRC = $(SRC_DIR)/$(APP_NAME).c $(SRC_DIR)/syscalls.c
endif

#=====================================SOURCE FILES===================================================#
# Gather source files: Scan for .c files in both src/ and driver/src/
SUPPORT_SRCS = $(wildcard $(STARTUP_DIR)/*.c) $(wildcard $(DRIVER_SRC_DIR)/*.c)
SRCS = $(APP_SRC) $(SUPPORT_SRCS)

#====================================OBJECT FILES====================================================#
# C_OBJS = $(patsubst %.c, $(BUILD_DIR)/%.o, $(filter %.c, $(SRCS)))
# Syntax works as follows:
# 1. Run filter function: Filter out all .c files in $(SRCS) 
# -> This only takes .c files and avoids accidentally taking other files like .s, .txt, etc.
# 2. Run substitute function: The % character acts as a "stem" to store the filename part.
# Make takes the first word: src/main.c. It matches with %.c -> Make saves the stem % = src/main
# Assembles the found % into build/%.o -> Result created: build/src/main.o
# 3. Finally assigned to C_OBJS
C_OBJS = $(patsubst %.c, $(BUILD_DIR)/%.o, $(filter %.c, $(SRCS)))
OBJS = $(C_OBJS)

#========================================BUILD TARGETS==============================================#
all: $(BUILD_DIR) $(TARGET).elf $(TARGET).bin $(TARGET).hex size

# Create the build directory
$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

# Rule to compile .c files to .o files
# mkdir -p $(dir $@): Create the directory path of the target $(BUILD_DIR)/%.o
# Example: for build/src/main.o, it creates the build/src directory
$(BUILD_DIR)/%.o: %.c
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -o $@ $<

# Link into .elf file
$(TARGET).elf: $(OBJS)
	$(CC) $(LDFLAGS) -o $@ $^
	
# Create .bin file (Pure binary machine code)
# Syntax: objcopy [optional_flags] <input_file> <output_file>
$(TARGET).bin: $(TARGET).elf
	$(OBJCOPY) -O binary $< $@
	
# Create .hex file (Intel hex format)
$(TARGET).hex: $(TARGET).elf
	$(OBJCOPY) -O ihex $< $@
	
# Memory size
size: $(TARGET).elf
	@echo "------Size------"
	$(SIZE) $<

# Clean
clean:
	rm -rf $(BUILD_DIR)

# Flash code
flash: 
	openocd -f interface/stlink.cfg -f target/stm32f4x.cfg -c "program $(TARGET).elf verify reset exit"
	
# Debug
debug:
	openocd -f interface/stlink.cfg -f target/stm32f4x.cfg
	
# Declare phony targets (prevent conflict with physical files of the same name)
.PHONY: all clean flash size debug