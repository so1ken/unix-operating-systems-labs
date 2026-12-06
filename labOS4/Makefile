obj-m += tsulab.o

KDIR ?= $(HOME)/WSL2-Linux-Kernel
PWD := $(CURDIR)

all:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean
