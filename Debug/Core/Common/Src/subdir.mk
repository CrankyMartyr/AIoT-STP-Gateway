################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Core/Common/Src/es_wifi.c \
../Core/Common/Src/es_wifi_io.c \
../Core/Common/Src/wifi.c 

OBJS += \
./Core/Common/Src/es_wifi.o \
./Core/Common/Src/es_wifi_io.o \
./Core/Common/Src/wifi.o 

C_DEPS += \
./Core/Common/Src/es_wifi.d \
./Core/Common/Src/es_wifi_io.d \
./Core/Common/Src/wifi.d 


# Each subdirectory must supply rules for building sources it contributes
Core/Common/Src/%.o Core/Common/Src/%.su Core/Common/Src/%.cyclo: ../Core/Common/Src/%.c Core/Common/Src/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32L4S5xx -c -I../Core/Inc -I../Drivers/STM32L4xx_HAL_Driver/Inc -I../Drivers/STM32L4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32L4xx/Include -I../Drivers/CMSIS/Include -I"C:/Users/Saad Shaikh/STM32CubeIDE/workspace_1.19.0/project1/Core/Common/Inc" -I"C:/Users/Saad Shaikh/STM32CubeIDE/workspace_1.19.0/project1/Drivers/BSP" -I"C:/Users/Saad Shaikh/STM32CubeIDE/workspace_1.19.0/project1/Drivers/BSP/B-L4S5I-IOT01" -I../X-CUBE-AI/App -I../Middlewares/ST/AI/Inc -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Core-2f-Common-2f-Src

clean-Core-2f-Common-2f-Src:
	-$(RM) ./Core/Common/Src/es_wifi.cyclo ./Core/Common/Src/es_wifi.d ./Core/Common/Src/es_wifi.o ./Core/Common/Src/es_wifi.su ./Core/Common/Src/es_wifi_io.cyclo ./Core/Common/Src/es_wifi_io.d ./Core/Common/Src/es_wifi_io.o ./Core/Common/Src/es_wifi_io.su ./Core/Common/Src/wifi.cyclo ./Core/Common/Src/wifi.d ./Core/Common/Src/wifi.o ./Core/Common/Src/wifi.su

.PHONY: clean-Core-2f-Common-2f-Src

