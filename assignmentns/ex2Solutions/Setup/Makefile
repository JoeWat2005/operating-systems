
KERNELDIR=/lib/modules/`uname -r`/build
#ARCH=i386
#KERNELDIR=/usr/src/kernels/`uname -r`-i686

PROGS = firewallSetup

all: $(PROGS)

clean:
	rm -f firewallSetup

firewallSetup: firewallSetup.c firewall.h
	gcc -Wall -Werror -o $@ $<
