ifneq ($(KERNELRELEASE),)
obj-m := am02_fan.o
else
KDIR ?= /lib/modules/$(shell uname -r)/build
# El workspace es CIFS: los objetos van al disco local.
OUT ?= $(HOME)/.cache/am02_fan

all:
	mkdir -p $(OUT)
	$(MAKE) -C $(KDIR) M=$(CURDIR) MO=$(OUT) W=1 modules

.PHONY: all
endif
