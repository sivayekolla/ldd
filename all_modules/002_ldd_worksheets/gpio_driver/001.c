#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/platform_device.h>
#include <linux/gpio.h>
#include <linux/interrupt.h>
#include <linux/workqueue.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/proc_fs.h>
#include <linux/sysfs.h>
#include <linux/of.h>  
#include <linux/seq_file.h> 

#define DEVICE_NAME "gpio_device"
#define GPIO_PIN 24

static int gpio_irq;
static struct workqueue_struct *gpio_wq;
static struct work_struct gpio_work;
static char driver_state[100];
static struct proc_dir_entry *proc_file;
static int gpio_val;


static int gpio_proc_show(struct seq_file *m, void *v)
{
    seq_printf(m, "GPIO state: %d\n", gpio_val);
    return 0;
}

static int gpio_proc_open(struct inode *inode, struct file *file)
{
    return single_open(file, gpio_proc_show, NULL);
}


static const struct proc_ops gpio_proc_ops = {
    .proc_open = gpio_proc_open,
    .proc_read = seq_read,
    .proc_lseek = seq_lseek,
    .proc_release = single_release,
};


static irqreturn_t gpio_irq_handler(int irq, void *dev_id)
{

    queue_work(gpio_wq, &gpio_work);
    return IRQ_HANDLED;
}

static void gpio_irq_work(struct work_struct *work)
{
    gpio_val = gpio_get_value(GPIO_PIN);
    snprintf(driver_state, sizeof(driver_state), "GPIO state: %d\n", gpio_val);
    pr_info("GPIO IRQ handled: %d\n", gpio_val);
}

static ssize_t driver_state_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return snprintf(buf, PAGE_SIZE, "%s", driver_state);
}

static DEVICE_ATTR(state, S_IRUGO, driver_state_show, NULL);

static int gpio_driver_probe(struct platform_device *pdev)
{
    int ret;
    

    ret = gpio_request(GPIO_PIN, "GPIO_PIN");
    if (ret) {
        dev_err(&pdev->dev, "Failed %d\n", GPIO_PIN);
        return ret;
    }


    ret = gpio_direction_input(GPIO_PIN);
    if (ret) {
        dev_err(&pdev->dev, "Failed to set GPIO  %d\n", GPIO_PIN);
        gpio_free(GPIO_PIN);
        return ret;
    }


    gpio_irq = gpio_to_irq(GPIO_PIN);
    ret = request_irq(gpio_irq, gpio_irq_handler, IRQF_TRIGGER_FALLING, "gpio_irq", pdev);
    if (ret) {
        dev_err(&pdev->dev, "Failed to request %d\n", GPIO_PIN);
        gpio_free(GPIO_PIN);
        return ret;
    }


    gpio_wq = create_singlethread_workqueue("gpio_wq");
    if (!gpio_wq) {
        dev_err(&pdev->dev, "Failed \n");
        free_irq(gpio_irq, pdev);
        gpio_free(GPIO_PIN);
        return -ENOMEM;
    }
    
    INIT_WORK(&gpio_work, gpio_irq_work);


    ret = device_create_file(&pdev->dev, &dev_attr_state);
    if (ret) {
        dev_err(&pdev->dev, "Failed to create sysfs file\n");
        destroy_workqueue(gpio_wq);
        free_irq(gpio_irq, pdev);
        gpio_free(GPIO_PIN);
        return ret;
    }


    proc_file = proc_create("gpio_driver_status", 0444, NULL, &gpio_proc_ops);
    if (!proc_file) {
        dev_err(&pdev->dev, "Failed to create procfs entry\n");
        device_remove_file(&pdev->dev, &dev_attr_state);
        destroy_workqueue(gpio_wq);
        free_irq(gpio_irq, pdev);
        gpio_free(GPIO_PIN);
        return -ENOMEM;
    }

    pr_info("GPIO Driver Initialized\n");
    return 0;
}

static int gpio_driver_remove(struct platform_device *pdev)
{

    device_remove_file(&pdev->dev, &dev_attr_state);
    remove_proc_entry("gpio_driver_status", NULL);
    destroy_workqueue(gpio_wq);
    free_irq(gpio_irq, pdev);
    gpio_free(GPIO_PIN);
    pr_info("GPIO Driver Removed\n");
    return 0;
}

static const struct of_device_id gpio_driver_dt_ids[] = {
    { .compatible = "my_gpio_driver" },
    { }
};
MODULE_DEVICE_TABLE(of, gpio_driver_dt_ids);

static struct platform_driver gpio_driver = {
    .driver = {
        .name = "my_gpio_driver",
        .of_match_table = gpio_driver_dt_ids,
    },
    .probe = gpio_driver_probe,
    .remove = gpio_driver_remove,
};

module_platform_driver(gpio_driver);

MODULE_LICENSE("GPL");
