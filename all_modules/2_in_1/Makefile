# Makefile for building a kernel module with multiple object files

# List the object files for the module
obj-m := hello_11.o          # The main object file for the module
obj-m += hello_1.o 
obj-m += hello_2.o  # Object files for the module

# The 'all' target builds the kernel module
all:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) modules
# The 'clean' target cleans up the build
clean:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) clean
