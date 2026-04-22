# Makefile for the Simulated Hardware Character Driver

obj-m += src/sim_driver.o

# Detect the running kernel's build directory
KDIR ?= /lib/modules/$(shell uname -r)/build
PWD := $(shell pwd)

all: kernel_module test_app

kernel_module:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

test_app: test/stress_test.c
	gcc -pthread -o test/stress_test test/stress_test.c

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean
	rm -f test/stress_test
