ifneq ($(KERNELRELEASE),)

obj-m += sdr.o
ccflags-y += -g
ccflags-y += -I$(src)/../amp_core/include

else

ARCH ?= arm
CROSS_COMPILE ?= $(HOME)/temp/gcc-arm-8.3-2019.03-x86_64-arm-linux-gnueabihf/bin/arm-linux-gnueabihf-
KDIR ?= $(abspath $(CURDIR)/../../kernel/adi-linux-2)
PWD := $(CURDIR)
AMP_CORE_DIR ?= $(abspath $(CURDIR)/../amp_core)
AMP_SYMVERS ?= $(AMP_CORE_DIR)/Module.symvers
KBUILD_EXTRA_SYMBOLS ?= $(AMP_SYMVERS)

.PHONY: all clean prepare_amp_symbols

all: prepare_amp_symbols
	$(MAKE) -C $(KDIR) M=$(PWD) ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) KBUILD_EXTRA_SYMBOLS=$(KBUILD_EXTRA_SYMBOLS) modules

prepare_amp_symbols:
	@if [ ! -f "$(AMP_SYMVERS)" ]; then \
		echo "[sdr] $(AMP_SYMVERS) not found, building amp_core first..."; \
		$(MAKE) -C $(AMP_CORE_DIR) ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) KDIR=$(KDIR); \
	fi

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) clean

endif
