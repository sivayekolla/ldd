# Define the kernel source directory (headers and build files)
KDIR := /lib/modules/$(shell uname -r)/build
PWD := $(shell pwd)

# Kernel module object files
obj-m += main2.o  # Your main GPS module
obj-m += test_push_data.o  # Test kernel module for pushing data

# User-space programs (to be compiled using gcc)
USERSPACE_SOURCES := test_push_data.c test_read.c
USERSPACE_BINARIES := test_push_data test_read

# Default target to build everything
all: kernel_modules user_programs

# Kernel modules
kernel_modules:
	# Build the kernel modules
	make -C $(KDIR) M=$(PWD) modules

# User-space programs (compiled with gcc)
user_programs: $(USERSPACE_BINARIES)

$(USERSPACE_BINARIES): %: %.c
	gcc -o $@ $<

# Clean target to remove build artifacts
clean:
	# Clean kernel modules
	make -C $(KDIR) M=$(PWD) clean

	# Clean user-space programs
	rm -f $(USERSPACE_BINARIES)


