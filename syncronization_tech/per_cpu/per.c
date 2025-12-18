
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/perf_event.h>
#include <linux/cpumask.h>
#include <linux/smp.h>
#include <linux/kthread.h>
#include <linux/delay.h>

MODULE_LICENSE("GPL");

#define MAX_CPUS NR_CPUS


struct cpu_temp_data {
    int temperature;        
    int utilization;        
    unsigned long samples;  
};

static DEFINE_PER_CPU(struct cpu_temp_data, cpu_data);
static struct task_struct *monitor_thread;
static bool stop_thread = false;


static void update_cpu_data(void *info) {
    int cpu = smp_processor_id();
    struct cpu_temp_data *data = &per_cpu(cpu_data, cpu);
    

    data->utilization = (cpu * 10 + (jiffies % 90));
    data->temperature = 40 + (data->utilization / 3) + (cpu * 2);
    data->samples++;
}


static int monitor_thread_fn(void *data) {
    int cpu;
    
    while (!kthread_should_stop() && !stop_thread) {

        preempt_disable();
        for_each_online_cpu(cpu) {
            smp_call_function_single(cpu, update_cpu_data, NULL, 1);
        }
        preempt_enable();
        

        printk(KERN_INFO "CPU Temperatures:\n");
        for_each_online_cpu(cpu) {
            struct cpu_temp_data *data = &per_cpu(cpu_data, cpu);
            printk(KERN_INFO "  CPU%d: %d°C (util: %d%%, samples: %lu)\n",
                   cpu, data->temperature, data->utilization, data->samples);
        }
        
        msleep(2000);
    }
    return 0;
}


static ssize_t cpu_temp_show(struct kobject *kobj,
                            struct kobj_attribute *attr,
                            char *buf) {
    int cpu, len = 0;
    
    for_each_online_cpu(cpu) {
        struct cpu_temp_data *data = &per_cpu(cpu_data, cpu);
        len += sprintf(buf + len, "CPU%d: %d°C\n", cpu, data->temperature);
    }
    
    return len;
}


static ssize_t hot_cpus_show(struct kobject *kobj,
                            struct kobj_attribute *attr,
                            char *buf) {
    int cpu, len = 0;
    int threshold = 70; 
    
    len += sprintf(buf + len, "CPUs above %d°C:\n", threshold);
    
    for_each_online_cpu(cpu) {
        struct cpu_temp_data *data = &per_cpu(cpu_data, cpu);
        if (data->temperature > threshold) {
            len += sprintf(buf + len, "  CPU%d: %d°C\n", cpu, data->temperature);
        }
    }
    
    if (len == strlen("CPUs above 70°C:\n")) {
        len += sprintf(buf + len, "  None\n");
    }
    
    return len;
}

static struct kobject *temp_kobj;
static struct kobj_attribute temp_attr = __ATTR(temperatures, 0444,
                                                cpu_temp_show, NULL);
static struct kobj_attribute hot_attr = __ATTR(hot_cpus, 0444,
                                               hot_cpus_show, NULL);

static int __init cpu_temp_monitor_init(void) {
    int cpu;
    
    printk(KERN_INFO "CPU Temperature Monitor Module Loading\n");
    

    for_each_possible_cpu(cpu) {
        struct cpu_temp_data *data = &per_cpu(cpu_data, cpu);
        data->temperature = 0;
        data->utilization = 0;
        data->samples = 0;
    }
    

    temp_kobj = kobject_create_and_add("cpu_temp", kernel_kobj);
    if (!temp_kobj) {
        printk(KERN_ERR "Failed to create sysfs kobject\n");
        return -ENOMEM;
    }
    
    if (sysfs_create_file(temp_kobj, &temp_attr.attr) ||
        sysfs_create_file(temp_kobj, &hot_attr.attr)) {
        printk(KERN_ERR "Failed to create sysfs files\n");
        kobject_put(temp_kobj);
        return -ENOMEM;
    }
    

    monitor_thread = kthread_run(monitor_thread_fn, NULL, "temp_monitor");
    if (IS_ERR(monitor_thread)) {
        printk(KERN_ERR "Failed to create monitor thread\n");
        kobject_put(temp_kobj);
        return PTR_ERR(monitor_thread);
    }
    
    printk(KERN_INFO "Module loaded. Check /sys/kernel/cpu_temp/\n");
    return 0;
}

static void __exit cpu_temp_monitor_exit(void) {
    printk(KERN_INFO "CPU Temperature Monitor Module Unloading\n");
    
    stop_thread = true;
    
    if (monitor_thread) {
        kthread_stop(monitor_thread);
    }
    
    kobject_put(temp_kobj);
    
    printk(KERN_INFO "Module unloaded\n");
}

module_init(cpu_temp_monitor_init);
module_exit(cpu_temp_monitor_exit);
