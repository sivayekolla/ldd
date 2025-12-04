#include<linux/kernel.h>
#include<linux/module.h>
#include<linux/mutex.h>
#include<linux/uaccess.h>
#include<linux/init.h>
#include<linux/timer.h>
#include<linux/fs.h>


MODULE_LICENSE("GPL");

static int __init 
