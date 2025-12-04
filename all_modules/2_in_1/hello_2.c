#include <linux/kernel.h>
#include <linux/module.h>

// Prototype for the function
void func(void);

void func(void) {
    printk(KERN_INFO "Hello from hello_2.c!\n");
}

MODULE_LICENSE("GPL");  // This should be outside of any function

