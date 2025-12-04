#include <linux/module.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/semaphore.h>
#include <linux/ioctl.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Shiva");

#define MEM_SIZE 1024
#define MEMDEV_IOC_MAGIC 'm'
#define MEMDEV_IOC_LOCK_REGION _IOW(MEMDEV_IOC_MAGIC, 1, int)

static char mem[MEM_SIZE];
static bool region_locked[MEM_SIZE];
static struct semaphore sem;
static int major;

static int mem_open(struct inode *inode, struct file *file) { return 0; }
static int mem_release(struct inode *inode, struct file *file) { return 0; }

static ssize_t mem_read(struct file *file, char __user *buf, size_t count, loff_t *ppos)
{
    if (*ppos >= MEM_SIZE) return 0;
    if (*ppos + count > MEM_SIZE) count = MEM_SIZE - *ppos;

    down(&sem);
    if (copy_to_user(buf, mem + *ppos, count)) return -EFAULT;
    *ppos += count;
    up(&sem);

    return count;
}

static ssize_t mem_write(struct file *file, const char __user *buf, size_t count, loff_t *ppos)
{
    if (*ppos + count > MEM_SIZE) return -ENOSPC;
    down(&sem);
    for (int i = 0; i < count; i++) {
        if (region_locked[*ppos + i]) {
            up(&sem);
            return -EPERM;
        }
    }
    if (copy_from_user(mem + *ppos, buf, count)) {
        up(&sem);
        return -EFAULT;
    }
    *ppos += count;
    up(&sem);

    return count;
}

static long mem_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
    if (cmd == MEMDEV_IOC_LOCK_REGION) {
        int start = (int)arg;
        if (start < 0 || start >= MEM_SIZE) return -EINVAL;
        down(&sem);
        region_locked[start] = true;
        up(&sem);
        return 0;
    }
    return -ENOTTY;
}

static struct file_operations fops = {
    .owner = THIS_MODULE,
    .open = mem_open,
    .release = mem_release,
    .read = mem_read,
    .write = mem_write,
    .unlocked_ioctl = mem_ioctl,
};

static int __init mem_init(void)
{
    sema_init(&sem, 1);
    major = register_chrdev(0, "memdev_tiny", &fops);
    if (major < 0) return major;
    pr_info("memdev_tiny loaded, major=%d\n", major);
    return 0;
}

static void __exit mem_exit(void)
{
    unregister_chrdev(major, "memdev_tiny");
    pr_info("memdev_tiny unloaded\n");
}

module_init(mem_init);
module_exit(mem_exit);

