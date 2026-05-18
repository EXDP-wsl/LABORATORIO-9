################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Core/libreria_oled/SSD1306.c \
../Core/libreria_oled/delays.c 

OBJS += \
./Core/libreria_oled/SSD1306.o \
./Core/libreria_oled/delays.o 

C_DEPS += \
./Core/libreria_oled/SSD1306.d \
./Core/libreria_oled/delays.d 


# Each subdirectory must supply rules for building sources it contributes
Core/libreria_oled/%.o Core/libreria_oled/%.su Core/libreria_oled/%.cyclo: ../Core/libreria_oled/%.c Core/libreria_oled/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m3 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F103xB -c -I../Core/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F1xx/Include -I../Drivers/CMSIS/Include -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-Core-2f-libreria_oled

clean-Core-2f-libreria_oled:
	-$(RM) ./Core/libreria_oled/SSD1306.cyclo ./Core/libreria_oled/SSD1306.d ./Core/libreria_oled/SSD1306.o ./Core/libreria_oled/SSD1306.su ./Core/libreria_oled/delays.cyclo ./Core/libreria_oled/delays.d ./Core/libreria_oled/delays.o ./Core/libreria_oled/delays.su

.PHONY: clean-Core-2f-libreria_oled

