#include <linux/module.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/ioctl.h>
#include <linux/mutex.h>

MODULE_LICENSE("GPL");

#define SIZE 1024         
#define REG 4           
#define R_SIZE (SIZE / REG)  


#define IO_LOCK   _IOW('m', 1, int)   
#define IO_UNLOCK _IOW('m', 2, int)   


static unsigned char mem[SIZE];
static int locked[REG];


static DEFINE_MUTEX(lock);


static int major;


static ssize_t r(struct file *f, char __user *b, size_t c, loff_t *p)
{
    size_t n;

    if (*p >= SIZE) return 0;
    

    n = min(c, (size_t)(SIZE - *p));
    

    if (copy_to_user(b, mem + *p, n)) return -EFAULT;
    

    *p += n;
    return n;
}


static int bad(loff_t p, size_t c)
{
    int s = p / R_SIZE;
    int e = (p + c - 1) / R_SIZE;
    int i;
    

    for (i = s; i <= e; i++) 
        if (locked[i]) return 1;
    
    return 0;
}


static ssize_t w(struct file *f, const char __user *b, size_t c, loff_t *p)
{
    size_t n;
    

    if (*p >= SIZE) return -EFAULT;
    

    n = min(c, (size_t)(SIZE - *p));
    

    mutex_lock(&lock);
    

    if (bad(*p, n)) { 
        mutex_unlock(&lock);
        return -EBUSY;  
    }
    

    if (copy_from_user(mem + *p, b, n)) {
        mutex_unlock(&lock);
        return -EFAULT;
    }
    

    mutex_unlock(&lock);
    

    *p += n;
    return n;
}


static long io(struct file *f, unsigned int cmd, unsigned long a)
{
    int r = (int)a;
    

    if (r < 0 || r >= REG) return -EINVAL;
    

    mutex_lock(&lock);
    
    if (cmd == IO_LOCK)
        locked[r] = 1;  
    else if (cmd == IO_UNLOCK)
        locked[r] = 0;  
    else {
        mutex_unlock(&lock);
        return -EINVAL; 
    }
    
    mutex_unlock(&lock);
    return 0;
}


static struct file_operations fops = {
    .read = r,
    .write = w,
    .unlocked_ioctl = io
};


static int __init init(void)
{
    major = register_chrdev(0, "memdev_tiny", &fops);
    if (major < 0) {
        pr_err("Failed to register character device\n");
        return major;
    }
    pr_info("memdev_tiny module loaded with major number %d\n", major);
    return 0;
}


static void __exit exit(void)
{
    unregister_chrdev(major, "memdev_tiny");
    pr_info("memdev_tiny module unloaded\n");
}


module_init(init);
module_exit(exit);

