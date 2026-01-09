#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/workqueue.h>

static struct delayed_work my_work;

void work_handler(struct work_struct *work)
{
    printk(KERN_INFO "Delayed work executed\n");
    schedule_delayed_work(&my_work, msecs_to_jiffies(3000));
}

static int __init work_init(void)
{
    printk(KERN_INFO "Delayed Work Module Loaded\n");
    INIT_DELAYED_WORK(&my_work, work_handler);
    schedule_delayed_work(&my_work, msecs_to_jiffies(3000));
    return 0;
}

static void __exit work_exit(void)
{
    cancel_delayed_work_sync(&my_work);
    printk(KERN_INFO "Delayed Work Module Unloaded\n");
}

module_init(work_init);
module_exit(work_exit);

MODULE_LICENSE("GPL");

