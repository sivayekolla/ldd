#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/hrtimer.h>
#include <linux/ktime.h>

static struct hrtimer hr_timer;
static ktime_t kt;

/* Callback must be static */
static enum hrtimer_restart hrtimer_callback(struct hrtimer *timer)
{
    printk(KERN_ALERT "[HRTIMER] expired\n");

    hrtimer_forward_now(timer, kt);
    return HRTIMER_RESTART;
}

/* Module init (RENAMED) */
static int __init hrtimer_mod_init(void)
{
    printk(KERN_ALERT "[HRTIMER] module loaded\n");

    kt = ktime_set(0, 500000000); // 500 ms

    hrtimer_init(&hr_timer, CLOCK_MONOTONIC, HRTIMER_MODE_REL);
    hr_timer.function = hrtimer_callback;

    hrtimer_start(&hr_timer, kt, HRTIMER_MODE_REL);

    return 0;
}

/* Module exit (RENAMED) */
static void __exit hrtimer_mod_exit(void)
{
    hrtimer_cancel(&hr_timer);
    printk(KERN_ALERT "[HRTIMER] module unloaded\n");
}

module_init(hrtimer_mod_init);
module_exit(hrtimer_mod_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Shiva");
