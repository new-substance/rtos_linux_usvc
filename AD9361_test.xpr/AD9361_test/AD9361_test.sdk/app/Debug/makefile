################################################################################
# Automatically-generated file. Do not edit!
################################################################################

-include ../makefile.init

RM := rm -rf

# All of the sources participating in the build are defined here
-include sources.mk
-include src/usr/anos/usr/subdir.mk
-include src/usr/anos/driver/xbsp/sgdma/subdir.mk
-include src/usr/anos/driver/xbsp/phy/subdir.mk
-include src/usr/anos/driver/xbsp/eth/subdir.mk
-include src/usr/anos/driver/xbsp/subdir.mk
-include src/usr/anos/driver/hasch/subdir.mk
-include src/usr/anos/driver/hamac/rat/subdir.mk
-include src/usr/anos/driver/hamac/cat/subdir.mk
-include src/usr/anos/driver/hamac/subdir.mk
-include src/usr/anos/core/utils/elshell/eltest/subdir.mk
-include src/usr/anos/core/utils/elshell/subdir.mk
-include src/usr/anos/core/utils/coretest/anosmsg_test/subdir.mk
-include src/usr/anos/core/utils/coretest/subdir.mk
-include src/usr/anos/core/utils/anostwtim/subdir.mk
-include src/usr/anos/core/utils/anostw/subdir.mk
-include src/usr/anos/core/utils/anostask/subdir.mk
-include src/usr/anos/core/utils/anosshell/anos_dump/subdir.mk
-include src/usr/anos/core/utils/anosshell/subdir.mk
-include src/usr/anos/core/usvc/anos_usvc/tos/subdir.mk
-include src/usr/anos/core/usvc/anos_usvc/nstack/subdir.mk
-include src/usr/anos/core/usvc/anos_usvc/linux_rtos/subdir.mk
-include src/usr/anos/core/usvc/anos_usvc/ha_trx/subdir.mk
-include src/usr/anos/core/usvc/anos_usvc/ha_nic/subdir.mk
-include src/usr/anos/core/usvc/anos_usvc/ha_mac/subdir.mk
-include src/usr/anos/core/usvc/anos_usvc/e0_trx/subdir.mk
-include src/usr/anos/core/usvc/anos_usvc/e0_nic/subdir.mk
-include src/usr/anos/core/usvc/anos_usvc/anos_pot/subdir.mk
-include src/usr/anos/core/usvc/subdir.mk
-include src/usr/anos/core/trans/udp/subdir.mk
-include src/usr/anos/core/net/route/common/subdir.mk
-include src/usr/anos/core/net/route/cfgparser/subdir.mk
-include src/usr/anos/core/net/route/subdir.mk
-include src/usr/anos/core/net/ipv6/subdir.mk
-include src/usr/anos/core/net/ipv4/subdir.mk
-include src/usr/anos/core/net/arp/subdir.mk
-include src/usr/anos/core/net/subdir.mk
-include src/usr/anos/core/mac/slot_scheduler/subdir.mk
-include src/usr/anos/core/mac/hybrid/ratlmac/subdir.mk
-include src/usr/anos/core/mac/hybrid/catlmac/subdir.mk
-include src/usr/anos/core/mac/subdir.mk
-include src/usr/anos/core/crypto/wpa3/wolfssl/subdir.mk
-include src/usr/anos/core/crypto/wpa3/subdir.mk
-include src/usr/anos/core/subdir.mk
-include src/subdir.mk
-include subdir.mk
-include objects.mk

ifneq ($(MAKECMDGOALS),clean)
ifneq ($(strip $(S_UPPER_DEPS)),)
-include $(S_UPPER_DEPS)
endif
ifneq ($(strip $(C_DEPS)),)
-include $(C_DEPS)
endif
endif

-include ../makefile.defs

# Add inputs and outputs from these tool invocations to the build variables 
ELFSIZE += \
app.elf.size \


# All Target
all: pre-build main-build

# Main-build Target
main-build: app.elf secondary-outputs

# Tool invocations
app.elf: $(OBJS) ../src/lscript.ld $(USER_OBJS)
	@echo 'Building target: $@'
	@echo 'Invoking: ARM v7 gcc linker'
	arm-none-eabi-gcc -mcpu=cortex-a9 -mfpu=vfpv3 -mfloat-abi=hard -Wl,-build-id=none -specs=Xilinx.spec -Wl,-T -Wl,../src/lscript.ld -L../../app_bsp/ps7_cortexa9_1/lib -o "app.elf" $(OBJS) $(USER_OBJS) $(LIBS)
	@echo 'Finished building target: $@'
	@echo ' '

app.elf.size: app.elf
	@echo 'Invoking: ARM v7 Print Size'
	arm-none-eabi-size app.elf  |tee "app.elf.size"
	@echo 'Finished building: $@'
	@echo ' '

# Other Targets
clean:
	-$(RM) $(EXECUTABLES)$(OBJS)$(S_UPPER_DEPS)$(C_DEPS)$(ELFSIZE) app.elf
	-@echo ' '

pre-build:
	-a9-linaro-pre-build-step
	-@echo ' '

secondary-outputs: $(ELFSIZE)

.PHONY: all clean dependents
.SECONDARY: main-build pre-build

-include ../makefile.targets
