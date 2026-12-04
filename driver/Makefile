# FILE: Makefile (WITH CAPITAL M!!)
obj-m := mygpio.o
ccflags-y := -std=gnu99 -Wno-declaration-after-statement

# Build against the headers of the running kernel (instead of ~/linux)
# KERNELDIR ?= ~/linux
KERNELDIR = /lib/modules/$(shell uname -r)/build

all default: modules
install: modules_install

modules modules_install help clean:
	$(MAKE) -C $(KERNELDIR) M=$(shell pwd) $@

# Activity 3: build the device tree overlay with `make dtb`
dtb:
	dtc -@ -I dts -O dtb -o mygpio-dt.dtbo mygpio-dt.dts
