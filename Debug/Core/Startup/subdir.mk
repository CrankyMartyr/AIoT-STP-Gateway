################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
S_SRCS += \
../Core/Startup/startup_stm32l4s5vitx.s 

OBJS += \
./Core/Startup/startup_stm32l4s5vitx.o 

S_DEPS += \
./Core/Startup/startup_stm32l4s5vitx.d 


# Each subdirectory must supply rules for building sources it contributes
Core/Startup/%.o: ../Core/Startup/%.s Core/Startup/subdir.mk
	arm-none-eabi-gcc -mcpu=cortex-m4 -g3 -DDEBUG -c -I"C:/Users/Saad Shaikh/STM32CubeIDE/workspace_1.19.0/project1/Core/Common/Inc" -I"C:/Users/Saad Shaikh/STM32CubeIDE/workspace_1.19.0/project1/Drivers/BSP" -I"C:/Users/Saad Shaikh/STM32CubeIDE/workspace_1.19.0/project1/Drivers/BSP/B-L4S5I-IOT01" -I"C:/Users/Saad Shaikh/STM32CubeIDE/workspace_1.19.0/project1/Drivers/CMSIS/Include" -I"C:/Users/Saad Shaikh/STM32CubeIDE/workspace_1.19.0/project1/Drivers/STM32L4xx_HAL_Driver/Inc" -I"C:/Users/Saad Shaikh/STM32CubeIDE/workspace_1.19.0/project1/Drivers/CMSIS/Device/ST/STM32L4xx/Include" -x assembler-with-cpp -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@" "$<"

clean: clean-Core-2f-Startup

clean-Core-2f-Startup:
	-$(RM) ./Core/Startup/startup_stm32l4s5vitx.d ./Core/Startup/startup_stm32l4s5vitx.o

.PHONY: clean-Core-2f-Startup

