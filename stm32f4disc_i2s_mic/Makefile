TARGET = sadc
DEBUG = 1
OPT = -Og
BUILD_DIR = build
# C sources
C_SOURCES =  \
base/Core/Src/main.c \
base/Core/Src/stm32f4xx_it.c \
base/Core/Src/stm32f4xx_hal_msp.c \
base/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_ll_usb.c \
base/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_rcc.c \
base/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_rcc_ex.c \
base/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_flash.c \
base/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_flash_ex.c \
base/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_flash_ramfunc.c \
base/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_gpio.c \
base/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_dma_ex.c \
base/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_dma.c \
base/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_pwr.c \
base/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_pwr_ex.c \
base/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_cortex.c \
base/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal.c \
base/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_exti.c \
base/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_i2c.c \
base/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_i2c_ex.c \
base/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_i2s.c \
base/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_i2s_ex.c \
base/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_spi.c \
base/Core/Src/system_stm32f4xx.c \
base/Core/Src/sysmem.c \
base/Core/Src/syscalls.c \
base/USB_DEVICE/App/usb_device.c \
base/USB_DEVICE/App/usbd_desc.c \
base/USB_DEVICE/App/usbd_audio_if.c \
base/USB_DEVICE/Target/usbd_conf.c \
base/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_pcd.c \
base/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_pcd_ex.c \
base/Middlewares/ST/STM32_USB_Device_Library/Core/Src/usbd_core.c \
base/Middlewares/ST/STM32_USB_Device_Library/Core/Src/usbd_ctlreq.c \
base/Middlewares/ST/STM32_USB_Device_Library/Core/Src/usbd_ioreq.c \
base/Middlewares/ST/STM32_USB_Device_Library/Class/AUDIO/Src/usbd_audio.c



# ASM sources
ASM_SOURCES = base/startup_stm32f407xx.s

PREFIX = arm-none-eabi-
ifdef GCC_PATH
CC = $(GCC_PATH)/$(PREFIX)gcc
AS = $(GCC_PATH)/$(PREFIX)gcc -x assembler-with-cpp
CP = $(GCC_PATH)/$(PREFIX)objcopy
SZ = $(GCC_PATH)/$(PREFIX)size
else
CC = $(PREFIX)gcc
AS = $(PREFIX)gcc -x assembler-with-cpp
CP = $(PREFIX)objcopy
SZ = $(PREFIX)size
endif
HEX = $(CP) -O ihex
BIN = $(CP) -O binary -S
 
CPU = -mcpu=cortex-m4
FPU = -mfpu=fpv4-sp-d16
FLOAT-ABI = -mfloat-abi=hard
MCU = $(CPU) -mthumb $(FPU) $(FLOAT-ABI)

C_DEFS =  \
-DUSE_HAL_DRIVER \
-DSTM32F407xx

# C includes
C_INCLUDES =  \
-Ibase/Core/Inc \
-Ibase/Drivers/STM32F4xx_HAL_Driver/Inc \
-Ibase/Drivers/STM32F4xx_HAL_Driver/Inc/Legacy \
-Ibase/Drivers/CMSIS/Device/ST/STM32F4xx/Include \
-Ibase/Drivers/CMSIS/Include \
-Ibase/USB_DEVICE/App \
-Ibase/USB_DEVICE/Target \
-Ibase/Middlewares/ST/STM32_USB_Device_Library/Core/Inc \
-Ibase/Middlewares/ST/STM32_USB_Device_Library/Class/AUDIO/Inc


ASFLAGS = $(MCU) $(AS_DEFS) $(AS_INCLUDES) $(OPT) -Wall -fdata-sections -ffunction-sections
CFLAGS += $(MCU) $(C_DEFS) $(C_INCLUDES) $(OPT) -Wall -fdata-sections -ffunction-sections

ifeq ($(DEBUG), 1)
CFLAGS += -g -gdwarf-2
endif

CFLAGS += -MMD -MP -MF"$(@:%.o=%.d)"

LDSCRIPT = base/stm32f407vgtx_flash.ld

LIBS = -lc -lm -lnosys 
LDFLAGS = $(MCU) -specs=nano.specs -T$(LDSCRIPT) $(LIBDIR) $(LIBS) -Wl,-Map=$(BUILD_DIR)/$(TARGET).map,--cref -Wl,--gc-sections

all: $(BUILD_DIR)/$(TARGET).elf $(BUILD_DIR)/$(TARGET).hex $(BUILD_DIR)/$(TARGET).bin


OBJECTS = $(addprefix $(BUILD_DIR)/,$(notdir $(C_SOURCES:.c=.o)))
vpath %.c $(sort $(dir $(C_SOURCES)))
OBJECTS += $(addprefix $(BUILD_DIR)/,$(notdir $(ASM_SOURCES:.s=.o)))
vpath %.s $(sort $(dir $(ASM_SOURCES)))
OBJECTS += $(addprefix $(BUILD_DIR)/,$(notdir $(ASMM_SOURCES:.S=.o)))
vpath %.S $(sort $(dir $(ASMM_SOURCES)))

$(BUILD_DIR)/%.o: %.c Makefile | $(BUILD_DIR) 
	$(CC) -c $(CFLAGS) -Wa,-a,-ad,-alms=$(BUILD_DIR)/$(notdir $(<:.c=.lst)) $< -o $@

$(BUILD_DIR)/%.o: %.s Makefile | $(BUILD_DIR)
	$(AS) -c $(CFLAGS) $< -o $@
$(BUILD_DIR)/%.o: %.S Makefile | $(BUILD_DIR)
	$(AS) -c $(CFLAGS) $< -o $@

$(BUILD_DIR)/$(TARGET).elf: $(OBJECTS) Makefile
	$(CC) $(OBJECTS) $(LDFLAGS) -o $@
	$(SZ) $@

$(BUILD_DIR)/%.hex: $(BUILD_DIR)/%.elf | $(BUILD_DIR)
	$(HEX) $< $@
	
$(BUILD_DIR)/%.bin: $(BUILD_DIR)/%.elf | $(BUILD_DIR)
	$(BIN) $< $@	
	
$(BUILD_DIR):
	mkdir $@

clean:
	-rm -fR $(BUILD_DIR)
  
-include $(wildcard $(BUILD_DIR)/*.d)

flash: $(BUILD_DIR)/$(TARGET).bin
	@openocd -d0 -f target/stm32f4xx.cfg -c "program $< 0x08000000 verify reset exit" 

ds:
	@openocd -d0 -f target/stm32f4xx.cfg

debug:
	@set _NO_DEBUG_HEAP=1
	@echo "file $(BUILD_DIR)/$(TARGET).elf" > .gdbinit
	@echo "set auto-load safe-path /" >> .gdbinit
	@echo "set confirm off" >> .gdbinit
	@echo "target extended-remote :3333" >> .gdbinit
	@arm-none-eabi-gdb -q -x .gdbinit
