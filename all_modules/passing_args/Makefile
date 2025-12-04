obj-m+=pass_args.o

siva:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) modules
vinod:
	 make -C /lib/modules/$(shell uname -r)/build M=$(PWD) clean

