obj-m += oops_test.o

all:
	make -C/lib/modules/$(shell uname -r)/build M=$(PWD) modules 
clear:
	make -c/lib/modules/$(shell uname -r)/build M=$(PWD) clear
