TARGET_MASTER = pong_master
TARGET_SLAVE  = pong_slave

PREFIX = arm-none-eabi-
CC      = $(PREFIX)gcc
AS      = $(PREFIX)gcc -x assembler-with-cpp
OBJCOPY = $(PREFIX)objcopy
SIZE    = $(PREFIX)size

MCU = -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard

C_DEFS = \
	-DUSE_HAL_DRIVER \
	-DSTM32F446xx

C_INCLUDES = \
	-IApp/Inc \
	-ICore/Inc \
	-IDrivers/STM32F4xx_HAL_Driver/Inc \
	-IDrivers/STM32F4xx_HAL_Driver/Inc/Legacy \
	-IDrivers/CMSIS/Device/ST/STM32F4xx/Include \
	-IDrivers/CMSIS/Include

CFLAGS_COMMON = $(MCU) $(C_DEFS) $(C_INCLUDES) -O2 -Wall -Wextra -fdata-sections -ffunction-sections -g3
ASFLAGS = $(MCU) -Wall -fdata-sections -ffunction-sections -g3
LDSCRIPT = STM32F446ZETX_FLASH.ld
LDFLAGS = $(MCU) -specs=nano.specs -T$(LDSCRIPT) -lc -lm -lnosys -Wl,--gc-sections -Wl,-Map=$@.map

APP_SOURCES = \
	App/Src/adc_pot.c \
	App/Src/confetti.c \
	App/Src/game_engine.c \
	App/Src/pong_app.c \
	App/Src/protocol.c \
	App/Src/renderer.c \
	App/Src/uart_link.c

CORE_SOURCES = \
	Core/Src/adc.c \
	Core/Src/gpio.c \
	Core/Src/i2c.c \
	Core/Src/main.c \
	Core/Src/OLED.c \
	Core/Src/OLED_fonts.c \
	Core/Src/stm32f4xx_hal_msp.c \
	Core/Src/stm32f4xx_it.c \
	Core/Src/syscalls.c \
	Core/Src/sysmem.c \
	Core/Src/system_stm32f4xx.c

HAL_SOURCES = \
	Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal.c \
	Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_adc.c \
	Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_adc_ex.c \
	Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_cortex.c \
	Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_dma.c \
	Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_dma_ex.c \
	Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_exti.c \
	Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_flash.c \
	Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_flash_ex.c \
	Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_flash_ramfunc.c \
	Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_gpio.c \
	Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_i2c.c \
	Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_i2c_ex.c \
	Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_pwr.c \
	Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_pwr_ex.c \
	Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_rcc.c \
	Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_rcc_ex.c \
	Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_tim.c \
	Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_tim_ex.c

ASM_SOURCES = Core/Startup/startup_stm32f446zetx.s
C_SOURCES = $(APP_SOURCES) $(CORE_SOURCES) $(HAL_SOURCES)

MASTER_DIR = build/master
SLAVE_DIR  = build/slave

MASTER_OBJS = $(addprefix $(MASTER_DIR)/,$(C_SOURCES:.c=.o) $(ASM_SOURCES:.s=.o))
SLAVE_OBJS  = $(addprefix $(SLAVE_DIR)/,$(C_SOURCES:.c=.o) $(ASM_SOURCES:.s=.o))

.PHONY: all master slave clean

all: master slave

master: $(MASTER_DIR)/$(TARGET_MASTER).elf $(MASTER_DIR)/$(TARGET_MASTER).hex $(MASTER_DIR)/$(TARGET_MASTER).bin
slave:  $(SLAVE_DIR)/$(TARGET_SLAVE).elf $(SLAVE_DIR)/$(TARGET_SLAVE).hex $(SLAVE_DIR)/$(TARGET_SLAVE).bin

$(MASTER_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) -c $(CFLAGS_COMMON) -DPONG_NODE_ROLE=1U $< -o $@

$(MASTER_DIR)/%.o: %.s
	@mkdir -p $(dir $@)
	$(AS) -c $(ASFLAGS) $< -o $@

$(SLAVE_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) -c $(CFLAGS_COMMON) -DPONG_NODE_ROLE=2U $< -o $@

$(SLAVE_DIR)/%.o: %.s
	@mkdir -p $(dir $@)
	$(AS) -c $(ASFLAGS) $< -o $@

$(MASTER_DIR)/$(TARGET_MASTER).elf: $(MASTER_OBJS) $(LDSCRIPT)
	$(CC) $(MASTER_OBJS) $(LDFLAGS) -o $@
	$(SIZE) $@

$(SLAVE_DIR)/$(TARGET_SLAVE).elf: $(SLAVE_OBJS) $(LDSCRIPT)
	$(CC) $(SLAVE_OBJS) $(LDFLAGS) -o $@
	$(SIZE) $@

%.hex: %.elf
	$(OBJCOPY) -O ihex $< $@

%.bin: %.elf
	$(OBJCOPY) -O binary -S $< $@

clean:
	rm -rf build
