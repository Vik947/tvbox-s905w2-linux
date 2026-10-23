obj-m := s4-cpuclk.o

# KDIR: a prepared linux-6.18.55 tree with the devmfc config (docs/FIXES.md)
KDIR ?= $(error set KDIR to the prepared kernel tree)
KMAKE = $(MAKE) -C $(KDIR) M=$(CURDIR) ARCH=arm64 LLVM=1 LOCALVERSION=-meson64

all:
	$(KMAKE) modules

clean:
	$(KMAKE) clean
