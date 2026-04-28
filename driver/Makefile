ARCH ?= arm
CROSS_COMPILE ?= $(HOME)/temp/gcc-arm-8.3-2019.03-x86_64-arm-linux-gnueabihf/bin/arm-linux-gnueabihf-
KDIR ?= $(CURDIR)/../kernel/adi-linux-2

AMP_DIR := $(CURDIR)/amp_core
SDR_DIR := $(CURDIR)/sdr
AMP_SYMVERS := $(AMP_DIR)/Module.symvers

.PHONY: all amp_core sdr clean

all: amp_core sdr

amp_core:
	$(MAKE) -C $(AMP_DIR) ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) KDIR=$(KDIR)

sdr: amp_core
	$(MAKE) -C $(SDR_DIR) ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) KDIR=$(KDIR) KBUILD_EXTRA_SYMBOLS=$(AMP_SYMVERS)

clean:
	$(MAKE) -C $(AMP_DIR) clean
	$(MAKE) -C $(SDR_DIR) clean
