#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/timer.h>
#include <linux/jiffies.h>

static struct timer_list my_timer;

static void timer_callback(struct timer_list *t)
{
    printk(KERN_EMERG " [BASIC_TIMER] CALLBACK FIRED \n");
    mod_timer(&my_timer, jiffies + msecs_to_jiffies(2000));
}

static int __init basic_init(void)
{
    printk(KERN_EMERG "[BASIC_TIMER] MODULE LOADED \n");

    timer_setup(&my_timer, timer_callback, 0);
    mod_timer(&my_timer, jiffies + msecs_to_jiffies(2000));

    return 0;
}

static void __exit basic_exit(void)
{
    del_timer_sync(&my_timer);
    printk(KERN_EMERG "[BASIC_TIMER] MODULE REMOVED \n");
}

module_init(basic_init);
module_exit(basic_exit);
MODULE_LICENSE("GPL");

