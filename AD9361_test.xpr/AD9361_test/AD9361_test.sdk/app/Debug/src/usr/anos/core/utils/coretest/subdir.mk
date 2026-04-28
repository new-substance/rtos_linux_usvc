################################################################################
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../src/usr/anos/core/utils/coretest/aes_test.c \
../src/usr/anos/core/utils/coretest/anos_haudp_test.c \
../src/usr/anos/core/utils/coretest/anos_ibss_test.c \
../src/usr/anos/core/utils/coretest/anos_twtim_test.c \
../src/usr/anos/core/utils/coretest/anoshash_test.c \
../src/usr/anos/core/utils/coretest/anosibss_test.c \
../src/usr/anos/core/utils/coretest/anosmutex_test.c \
../src/usr/anos/core/utils/coretest/anosnet_transceiver_test.c \
../src/usr/anos/core/utils/coretest/anospkt_test.c \
../src/usr/anos/core/utils/coretest/anossem_test.c \
../src/usr/anos/core/utils/coretest/anossmm_test.c \
../src/usr/anos/core/utils/coretest/anossta_test.c \
../src/usr/anos/core/utils/coretest/anostask_test.c \
../src/usr/anos/core/utils/coretest/anostminfo_test.c \
../src/usr/anos/core/utils/coretest/anostw_test.c \
../src/usr/anos/core/utils/coretest/xbsp_emacps_test.c \
../src/usr/anos/core/utils/coretest/xbsp_sgdam_test.c 

OBJS += \
./src/usr/anos/core/utils/coretest/aes_test.o \
./src/usr/anos/core/utils/coretest/anos_haudp_test.o \
./src/usr/anos/core/utils/coretest/anos_ibss_test.o \
./src/usr/anos/core/utils/coretest/anos_twtim_test.o \
./src/usr/anos/core/utils/coretest/anoshash_test.o \
./src/usr/anos/core/utils/coretest/anosibss_test.o \
./src/usr/anos/core/utils/coretest/anosmutex_test.o \
./src/usr/anos/core/utils/coretest/anosnet_transceiver_test.o \
./src/usr/anos/core/utils/coretest/anospkt_test.o \
./src/usr/anos/core/utils/coretest/anossem_test.o \
./src/usr/anos/core/utils/coretest/anossmm_test.o \
./src/usr/anos/core/utils/coretest/anossta_test.o \
./src/usr/anos/core/utils/coretest/anostask_test.o \
./src/usr/anos/core/utils/coretest/anostminfo_test.o \
./src/usr/anos/core/utils/coretest/anostw_test.o \
./src/usr/anos/core/utils/coretest/xbsp_emacps_test.o \
./src/usr/anos/core/utils/coretest/xbsp_sgdam_test.o 

C_DEPS += \
./src/usr/anos/core/utils/coretest/aes_test.d \
./src/usr/anos/core/utils/coretest/anos_haudp_test.d \
./src/usr/anos/core/utils/coretest/anos_ibss_test.d \
./src/usr/anos/core/utils/coretest/anos_twtim_test.d \
./src/usr/anos/core/utils/coretest/anoshash_test.d \
./src/usr/anos/core/utils/coretest/anosibss_test.d \
./src/usr/anos/core/utils/coretest/anosmutex_test.d \
./src/usr/anos/core/utils/coretest/anosnet_transceiver_test.d \
./src/usr/anos/core/utils/coretest/anospkt_test.d \
./src/usr/anos/core/utils/coretest/anossem_test.d \
./src/usr/anos/core/utils/coretest/anossmm_test.d \
./src/usr/anos/core/utils/coretest/anossta_test.d \
./src/usr/anos/core/utils/coretest/anostask_test.d \
./src/usr/anos/core/utils/coretest/anostminfo_test.d \
./src/usr/anos/core/utils/coretest/anostw_test.d \
./src/usr/anos/core/utils/coretest/xbsp_emacps_test.d \
./src/usr/anos/core/utils/coretest/xbsp_sgdam_test.d 


# Each subdirectory must supply rules for building sources it contributes
src/usr/anos/core/utils/coretest/%.o: ../src/usr/anos/core/utils/coretest/%.c
	@echo 'Building file: $<'
	@echo 'Invoking: ARM v7 gcc compiler'
	arm-none-eabi-gcc -DUSE_AMP=1 -Wall -O0 -g3 -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\usr" -I/home/paprika/project/xilinx-linux/workspace/hybrid_arch_test/ps/linux/driver/amp_core/common/mailbox -I/home/paprika/project/xilinx-linux/workspace/hybrid_arch_test/ps/linux/driver/amp_core/common/ipc -I"F:\selfnet_new_arch\Hybired\driver\amp_core\common\ipc" -I"F:\selfnet_new_arch\Hybired\driver\amp_core\common\mailbox" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\core\usvc\anos_usvc\linux_rtos" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\core" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\core\mac" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\core\trans" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\core\trans\udp" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\core\net" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\core\net\arp" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\core\net\ipv4" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\core\net\ipv6" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\driver" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\driver\xbsp" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\driver\xbsp\phy" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\driver\xbsp\sgdma" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\driver\xbsp\eth" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\driver\hasch" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\core\utils" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\core\utils\anostask" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\core\utils\coretest" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\core\utils\anostw" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\core\utils\anostwtim" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\core\mac\ethernet" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\core\mac\hybrid" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\core\mac\hybrid\cathmac" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\core\mac\hybrid\catlmac" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\core\mac\hybrid\rathmac" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\core\mac\hybrid\ratlmac" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\core\net\route" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\core\crypto" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\core\utils\coretest\anosmsg_test" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\core\usvc" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\core\crypto\wpa3" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\core\crypto\wpa3\wolfssl" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\core\utils\elshell" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\core\usvc\anos_usvc\anos_pot" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\core\usvc\anos_usvc\e0_trx" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\core\usvc\anos_usvc\e0_nic" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\core\usvc\anos_usvc\ha_mac" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\core\usvc\anos_usvc\ha_trx" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\core\usvc\anos_usvc\ha_nic" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\core\usvc\anos_usvc\nstack" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\driver\hamac" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\driver\hamac\cat" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\driver\hamac\rat" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\core\utils\elshell\eltest" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\core\utils\anosshell" -I"F:\selfnet_new_arch\Hybired\AD9361_test.xpr\AD9361_test\AD9361_test.sdk\app\src\usr\anos\core\utils\anosshell\anos_dump" -c -fmessage-length=0 -MT"$@" -mcpu=cortex-a9 -mfpu=vfpv3 -mfloat-abi=hard -I../../app_bsp/ps7_cortexa9_1/include -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@)" -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '


