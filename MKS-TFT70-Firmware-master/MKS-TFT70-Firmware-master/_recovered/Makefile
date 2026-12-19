######################################
# MKS TFT70 - GCC + OpenOCD build
######################################

TARGET = mkstft70
BUILD_DIR = build
TOP = ..

######################################
# Toolchain
######################################
PREFIX = arm-none-eabi-
CC = $(PREFIX)gcc
CXX = $(PREFIX)g++
AS = $(PREFIX)gcc -x assembler-with-cpp
CP = $(PREFIX)objcopy
SZ = $(PREFIX)size
AR = $(PREFIX)ar

######################################
# MCU flags
######################################
CPU = -mcpu=cortex-m4
FPU = -mfpu=fpv4-sp-d16
FLOAT-ABI = -mfloat-abi=hard
MCU = $(CPU) -mthumb $(FPU) $(FLOAT-ABI)

######################################
# Defines / includes
######################################
C_DEFS = \
	-DUSE_HAL_DRIVER \
	-DSTM32F407xx \
	-DSTM32F40_41xxx \
	-DUSE_HAL_LIB \
	-DTFT70

C_INCLUDES = \
	-I$(TOP)/Inc \
	-I$(TOP)/Drivers/STM32F4xx_HAL_Driver/Inc \
	-I$(TOP)/Drivers/STM32F4xx_HAL_Driver/Inc/Legacy \
	-I$(TOP)/Middlewares/Third_Party/FatFs/src/drivers \
	-I$(TOP)/Middlewares/ST/STM32_USB_Host_Library/Core/Inc \
	-I$(TOP)/Middlewares/ST/STM32_USB_Host_Library/Class/MSC/Inc \
	-I$(TOP)/Drivers/CMSIS/Device/ST/STM32F4xx/Include \
	-I$(TOP)/Middlewares/Third_Party/FatFs/src \
	-I$(TOP)/Drivers/CMSIS/Include \
	-I$(TOP)/Drivers/STM32F4xx_MKS_Driver/Inc \
	-I$(TOP)/Drivers/STM32F4xx_MKS_Driver/Src \
	-I$(TOP)/Drivers/libstmf4 \
	-I$(TOP)/Drivers/libstmf4/include \
	-I$(TOP)/User/ui \
	-I$(TOP)/User/others \
	-I$(TOP)/User/uart_model \
	-I$(TOP)/User/others/Multi_language \
	-I$(TOP)/User/others/QRENCODE \
	-I$(TOP)/Middlewares/GUI

C_SOURCES = \
	$(TOP)/Src/adc.c \
	$(TOP)/Src/bsp_driver_sd.c \
	$(TOP)/Src/dac.c \
	$(TOP)/Src/dma.c \
	$(TOP)/Src/fatfs.c \
	$(TOP)/Src/fsmc.c \
	$(TOP)/Src/gpio.c \
	$(TOP)/Src/i2c.c \
	$(TOP)/Src/iwdg.c \
	$(TOP)/Src/rtc.c \
	$(TOP)/Src/sdio.c \
	$(TOP)/Src/spi.c \
	$(TOP)/Src/stm32f4xx_hal_msp.c \
	$(TOP)/Src/stm32f4xx_it.c \
	$(TOP)/Src/tim.c \
	$(TOP)/Src/usart.c \
	$(TOP)/Src/usb_host.c \
	$(TOP)/Src/usbh_conf.c \
	$(TOP)/Drivers/CMSIS/Device/ST/STM32F4xx/Source/Templates/system_stm32f4xx.c \
	$(TOP)/Drivers/libstmf4/source/misc.c \
	$(TOP)/Drivers/libstmf4/source/stm32f4xx_exti.c \
	$(TOP)/Drivers/libstmf4/source/stm32f4xx_fsmc.c \
	$(TOP)/Drivers/libstmf4/source/stm32f4xx_gpio.c \
	$(TOP)/Drivers/libstmf4/source/stm32f4xx_spi.c \
	$(TOP)/Drivers/libstmf4/source/stm32f4xx_usart.c \
	$(TOP)/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal.c \
	$(TOP)/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_adc.c \
	$(TOP)/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_adc_ex.c \
	$(TOP)/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_cortex.c \
	$(TOP)/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_dac.c \
	$(TOP)/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_dac_ex.c \
	$(TOP)/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_dma.c \
	$(TOP)/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_dma_ex.c \
	$(TOP)/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_flash.c \
	$(TOP)/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_flash_ex.c \
	$(TOP)/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_flash_ramfunc.c \
	$(TOP)/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_gpio.c \
	$(TOP)/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_hcd.c \
	$(TOP)/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_i2c.c \
	$(TOP)/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_i2c_ex.c \
	$(TOP)/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_iwdg.c \
	$(TOP)/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_pwr.c \
	$(TOP)/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_pwr_ex.c \
	$(TOP)/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_rcc.c \
	$(TOP)/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_rcc_ex.c \
	$(TOP)/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_rtc.c \
	$(TOP)/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_rtc_ex.c \
	$(TOP)/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_sd.c \
	$(TOP)/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_spi.c \
	$(TOP)/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_sram.c \
	$(TOP)/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_tim.c \
	$(TOP)/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_tim_ex.c \
	$(TOP)/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_uart.c \
	$(TOP)/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_ll_fsmc.c \
	$(TOP)/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_ll_sdmmc.c \
	$(TOP)/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_ll_usb.c \
	$(TOP)/Drivers/STM32F4xx_MKS_Driver/Src/spi_flash.c \
	$(TOP)/Middlewares/Third_Party/FatFs/src/diskio.c \
	$(TOP)/Middlewares/Third_Party/FatFs/src/ff.c \
	$(TOP)/Middlewares/Third_Party/FatFs/src/ff_gen_drv.c \
	$(TOP)/Middlewares/Third_Party/FatFs/src/option/mycc936.c \
	$(TOP)/Middlewares/Third_Party/FatFs/src/drivers/sd_diskio.c \
	$(TOP)/Middlewares/Third_Party/FatFs/src/option/syscall.c \
	$(TOP)/Middlewares/Third_Party/FatFs/src/drivers/usbh_diskio.c \
	$(TOP)/Middlewares/ST/STM32_USB_Host_Library/Core/Src/usbh_core.c \
	$(TOP)/Middlewares/ST/STM32_USB_Host_Library/Core/Src/usbh_ctlreq.c \
	$(TOP)/Middlewares/ST/STM32_USB_Host_Library/Core/Src/usbh_ioreq.c \
	$(TOP)/Middlewares/ST/STM32_USB_Host_Library/Class/MSC/Src/usbh_msc.c \
	$(TOP)/Middlewares/ST/STM32_USB_Host_Library/Class/MSC/Src/usbh_msc_bot.c \
	$(TOP)/Middlewares/ST/STM32_USB_Host_Library/Class/MSC/Src/usbh_msc_scsi.c \
	$(TOP)/Middlewares/ST/STM32_USB_Host_Library/Core/Src/usbh_pipes.c \
	$(TOP)/User/others/Multi_language/Font24_MS.c \
	$(TOP)/User/others/fontHz18.c \
	$(TOP)/User/others/ili9320.c \
	$(TOP)/User/others/mks_fontHz14.c \
	$(TOP)/User/others/mks_touch_screen.c \
	$(TOP)/User/others/pic.c \
	$(TOP)/User/others/string_deal.c \
	$(TOP)/User/others/QRENCODE/bitstream.c \
	$(TOP)/User/others/QRENCODE/mask.c \
	$(TOP)/User/others/QRENCODE/mmask.c \
	$(TOP)/User/others/QRENCODE/mqrspec.c \
	$(TOP)/User/others/QRENCODE/QR_Encode.c \
	$(TOP)/User/others/QRENCODE/qrencode.c \
	$(TOP)/User/others/QRENCODE/qrinput.c \
	$(TOP)/User/others/QRENCODE/qrspec.c \
	$(TOP)/User/others/QRENCODE/rscode.c \
	$(TOP)/User/others/QRENCODE/split.c \
	$(TOP)/User/uart_model/mks_tft_function.c \
	$(TOP)/User/uart_model/mks_tft_protocol.c \
	$(TOP)/User/ui/id_manage.c

CPP_SOURCES = \
	$(TOP)/Src/main.cpp \
	$(TOP)/User/others/fs_usr.cpp \
	$(TOP)/User/others/mks_cfg.cpp \
	$(TOP)/User/others/Multi_language/multi_language.cpp \
	$(TOP)/User/others/pic_manager.cpp \
	$(TOP)/User/others/sd_usr.cpp \
	$(TOP)/User/others/touch_calibrate.cpp \
	$(TOP)/User/others/wifi_module.cpp \
	$(TOP)/User/others/wifi_upload.cpp \
	$(TOP)/User/uart_model/mks_tft_fifo.cpp \
	$(TOP)/User/uart_model/mks_tft_gcode.cpp \
	$(TOP)/User/uart_model/mks_tft_reprint.cpp \
	$(TOP)/User/uart_model/mks_tft_test.cpp \
	$(TOP)/User/uart_model/MKS_USART2_IT.cpp \
	$(TOP)/User/ui/draw_about.cpp \
	$(TOP)/User/ui/draw_babyStep.cpp \
	$(TOP)/User/ui/draw_bind.cpp \
	$(TOP)/User/ui/draw_change_speed.cpp \
	$(TOP)/User/ui/draw_dialog.cpp \
	$(TOP)/User/ui/draw_disk.cpp \
	$(TOP)/User/ui/draw_extrusion.cpp \
	$(TOP)/User/ui/draw_fan.cpp \
	$(TOP)/User/ui/draw_filamentchange.cpp \
	$(TOP)/User/ui/draw_FileTransfer_ui.cpp \
	$(TOP)/User/ui/draw_language.cpp \
	$(TOP)/User/ui/draw_log_ui.cpp \
	$(TOP)/User/ui/draw_machine.cpp \
	$(TOP)/User/ui/draw_main.cpp \
	$(TOP)/User/ui/draw_manual_leveling.cpp \
	$(TOP)/User/ui/draw_more.cpp \
	$(TOP)/User/ui/draw_move_motor.cpp \
	$(TOP)/User/ui/draw_operate.cpp \
	$(TOP)/User/ui/draw_pause_ui.cpp \
	$(TOP)/User/ui/draw_pre_heat.cpp \
	$(TOP)/User/ui/draw_print_file.cpp \
	$(TOP)/User/ui/draw_printing.cpp \
	$(TOP)/User/ui/draw_printing_moremenu.cpp \
	$(TOP)/User/ui/draw_ready_print.cpp \
	$(TOP)/User/ui/draw_set.cpp \
	$(TOP)/User/ui/draw_Sprayer.cpp \
	$(TOP)/User/ui/draw_temp_ui.cpp \
	$(TOP)/User/ui/draw_tool.cpp \
	$(TOP)/User/ui/draw_ui.cpp \
	$(TOP)/User/ui/draw_wifi.cpp \
	$(TOP)/User/ui/draw_zero.cpp \
	$(TOP)/User/ui/draw_zoffset.cpp

ASM_SOURCES = \
	startup_stm32f407xx.s

LDSCRIPT = STM32F407VE.ld
LIBS = -L$(TOP)/Middlewares/GUI -lGUI
LIBDIR =

######################################
# Compiler flags
######################################
OPT = -Os
CFLAGS = $(MCU) $(C_DEFS) $(C_INCLUDES) $(OPT) -Wall -fdata-sections -ffunction-sections -include $(TOP)/Inc/dump_define.h
CXXFLAGS = $(CFLAGS) -std=gnu++11 -fno-exceptions -fno-rtti
ASFLAGS = $(MCU) $(OPT) -Wall -fdata-sections -ffunction-sections
LDFLAGS = $(MCU) -specs=nano.specs -T$(LDSCRIPT) $(LIBDIR) $(LIBS) -Wl,-Map=$(BUILD_DIR)/$(TARGET).map,--cref -Wl,--gc-sections

######################################
# Objects
######################################
OBJECTS = $(addprefix $(BUILD_DIR)/,$(notdir $(C_SOURCES:.c=.o)))
vpath %.c $(sort $(dir $(C_SOURCES)))
OBJECTS += $(addprefix $(BUILD_DIR)/,$(notdir $(CPP_SOURCES:.cpp=.o)))
vpath %.cpp $(sort $(dir $(CPP_SOURCES)))
OBJECTS += $(addprefix $(BUILD_DIR)/,$(notdir $(ASM_SOURCES:.s=.o)))
vpath %.s $(sort $(dir $(ASM_SOURCES)))

######################################
# Rules
######################################
all: $(BUILD_DIR)/$(TARGET).elf $(BUILD_DIR)/$(TARGET).bin $(BUILD_DIR)/$(TARGET).hex size

$(BUILD_DIR)/%.o: %.c Makefile | $(BUILD_DIR)
	$(CC) -c $(CFLAGS) -Wa,-a,-ad,-alms=$(BUILD_DIR)/$(notdir $(<:.c=.lst)) $< -o $@

$(BUILD_DIR)/%.o: %.cpp Makefile | $(BUILD_DIR)
	$(CXX) -c $(CXXFLAGS) -Wa,-a,-ad,-alms=$(BUILD_DIR)/$(notdir $(<:.cpp=.lst)) $< -o $@

$(BUILD_DIR)/%.o: %.s Makefile | $(BUILD_DIR)
	$(AS) -c $(ASFLAGS) $< -o $@

$(BUILD_DIR)/$(TARGET).elf: $(OBJECTS) Makefile
	$(CXX) $(OBJECTS) $(LDFLAGS) -o $@

$(BUILD_DIR)/%.hex: $(BUILD_DIR)/%.elf | $(BUILD_DIR)
	$(CP) -O ihex $< $@

$(BUILD_DIR)/%.bin: $(BUILD_DIR)/%.elf | $(BUILD_DIR)
	$(CP) -O binary -S $< $@

$(BUILD_DIR):
	mkdir $@

size: $(BUILD_DIR)/$(TARGET).elf
	$(SZ) $<

flash: $(BUILD_DIR)/$(TARGET).bin
	openocd -f openocd.cfg -c "program $(BUILD_DIR)/$(TARGET).bin 0x0800C000 verify reset exit"

clean:
	rm -rf $(BUILD_DIR)

.PHONY: all clean flash size
