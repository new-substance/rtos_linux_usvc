ifneq ($(KERNELRELEASE),)

obj-m += amp_core.o
ccflags-y := -I$(src)/inc
ccflags-y += -I$(src)/include
ccflags-y += -I$(src)/common/ipc
ccflags-y += -I$(src)/common/mailbox

else

ARCH ?= arm
CROSS_COMPILE ?= $(HOME)/temp/gcc-arm-8.3-2019.03-x86_64-arm-linux-gnueabihf/bin/arm-linux-gnueabihf-
KDIR ?= $(abspath $(CURDIR)/../../kernel/adi-linux-2)
PWD := $(CURDIR)

.PHONY: all clean

all:
	$(MAKE) -C $(KDIR) M=$(PWD) ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) modules

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) clean

endif
