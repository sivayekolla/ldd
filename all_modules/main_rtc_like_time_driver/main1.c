#include <linux/module.h>
#include <linux/fs.h>
#include <linux/uaccess.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Shiva");

static int major = 0;                 
static unsigned long long rtc_time = 0; 
static char kbuf[64];                 

static int rtc_open(struct inode *inode, struct file *file)
{
    pr_info("rtc_simple: device opened\n");
    return 0;
}

static int rtc_release(struct inode *inode, struct file *file)
{
    pr_info("rtc_simple: device closed\n");
    return 0;
}

static ssize_t rtc_read(struct file *file, char __user *buf, size_t count, loff_t *ppos)
{
    int len;

   len = snprintf(kbuf, sizeof(kbuf), "%llu\n", rtc_time);

    if (copy_to_user(buf, kbuf, len))
        return -EFAULT;
    return len;
}


static ssize_t rtc_write(struct file *file, const char __user *buf, size_t count, loff_t *ppos)
{
    if (count >= sizeof(kbuf))
        return -EINVAL;

    if (copy_from_user(kbuf, buf, count))
        return -EFAULT;

    kbuf[count] = '\0'; 

    if (kstrtoull(kbuf, 10, &rtc_time))
        return -EINVAL;

    pr_info("rtc_simple: Time updated to %llu\n", rtc_time);

    return count;
}

static struct file_operations fops = {
    .owner   = THIS_MODULE,
    .open    = rtc_open,
    .read    = rtc_read,
    .write   = rtc_write,
    .release = rtc_release,
};

static int __init rtc_init(void)
{
    major = register_chrdev(0, "rtc_simple", &fops);
    if (major < 0) {
        pr_err("rtc_simple: Failed to register device\n");
        return major;
    }

    pr_info("rtc_simple: Loaded. Device: /dev/rtc_simple Major=%d\n", major);
    return 0;
}

static void __exit rtc_exit(void)
{
    unregister_chrdev(major, "rtc_simple");
    pr_info("rtc_simple: Unloaded\n");
}
module_init(rtc_init);
module_exit(rtc_exit);
