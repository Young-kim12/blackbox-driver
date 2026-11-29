obj-m      := blackbox.o
blackbox-y := bb_main.o bb_iface.o

BR_DIR ?= $(HOME)/buildroot
KDIR   ?= $(BR_DIR)/output/build/linux-6.12.27
CROSS  ?= $(BR_DIR)/output/host/bin/aarch64-buildroot-linux-gnu-

all:
	$(MAKE) -C $(KDIR) M=$(CURDIR) ARCH=arm64 CROSS_COMPILE=$(CROSS) modules

clean:
	$(MAKE) -C $(KDIR) M=$(CURDIR) ARCH=arm64 CROSS_COMPILE=$(CROSS) clean

.PHONY: all clean
