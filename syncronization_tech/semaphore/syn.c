
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/semaphore.h>
#include <linux/kthread.h>
#include <linux/delay.h>
#include <linux/random.h>
#include <linux/sysfs.h>

MODULE_LICENSE("GPL");



#define TOTAL_SPACES 5
#define TOTAL_CARS 8

struct parking_lot {
    struct semaphore spaces;
    int occupied_spaces;
    int max_spaces;
    spinlock_t count_lock;
};

struct parking_lot lot;
struct task_struct *car_threads[TOTAL_CARS];
bool stop_threads = false;


static int get_available_spaces(void) {
    int count;
    


    spin_lock(&lot.count_lock);
    count = lot.max_spaces - lot.occupied_spaces;
    spin_unlock(&lot.count_lock);
    
    return count;
}


static int car_thread(void *data) {
    int car_id = *(int *)data;
    int wait_time;
    int available;
    
    get_random_bytes(&wait_time, sizeof(wait_time));
    wait_time = abs(wait_time) % 3000 + 1000; // 1-4 seconds
    
    printk(KERN_INFO "Car %d approaching parking lot...\n", car_id);
    

    available = get_available_spaces();
    printk(KERN_INFO "Car %d sees %d available spaces\n", car_id, available);
    

    if (down_timeout(&lot.spaces, msecs_to_jiffies(wait_time)) != 0) {
        printk(KERN_INFO "Car %d: Waited too long, leaving\n", car_id);
        return 0;
    }
    

    spin_lock(&lot.count_lock);
    lot.occupied_spaces++;
    available = lot.max_spaces - lot.occupied_spaces;
    spin_unlock(&lot.count_lock);
    
    printk(KERN_INFO "Car %d PARKED. Occupied: %d/%d (Available: %d)\n", 
           car_id, lot.occupied_spaces, lot.max_spaces, available);
    

    msleep(2000 + (car_id * 500));
    

    spin_lock(&lot.count_lock);
    lot.occupied_spaces--;
    available = lot.max_spaces - lot.occupied_spaces;
    spin_unlock(&lot.count_lock);
    
    up(&lot.spaces);
    printk(KERN_INFO "Car %d LEFT. Occupied: %d/%d (Available: %d)\n", 
           car_id, lot.occupied_spaces, lot.max_spaces, available);
    
    return 0;
}


static ssize_t parking_status_show(struct kobject *kobj,
                                  struct kobj_attribute *attr,
                                  char *buf) {
    int available;
    
    spin_lock(&lot.count_lock);
    available = lot.max_spaces - lot.occupied_spaces;
    spin_unlock(&lot.count_lock);
    
    return sprintf(buf, "Parking Lot Status:\n"
                   "Total Spaces: %d\n"
                   "Occupied: %d\n"
                   "Available: %d\n"
                   "Utilization: %d%%\n",
                   lot.max_spaces,
                   lot.occupied_spaces,
                   available,
                   (lot.occupied_spaces * 100) / lot.max_spaces);
}

static struct kobject *parking_kobj;
static struct kobj_attribute status_attr = __ATTR(status, 0444, 
                                                  parking_status_show, NULL);

static int __init parking_lot_init(void) {
    int i;
    int car_ids[TOTAL_CARS];
    int ret;
    
    printk(KERN_INFO "Parking Lot Management Module Loading\n");
    

    lot.max_spaces = TOTAL_SPACES;
    lot.occupied_spaces = 0;
    sema_init(&lot.spaces, TOTAL_SPACES);
    spin_lock_init(&lot.count_lock);
    

    parking_kobj = kobject_create_and_add("parking", kernel_kobj);
    if (!parking_kobj) {
        printk(KERN_ERR "Failed to create sysfs kobject\n");
        return -ENOMEM;
    }
    
    ret = sysfs_create_file(parking_kobj, &status_attr.attr);
    if (ret) {
        printk(KERN_ERR "Failed to create status file: %d\n", ret);
        kobject_put(parking_kobj);
        return ret;
    }
    

    for (i = 0; i < TOTAL_CARS; i++) {
        car_ids[i] = i;
        car_threads[i] = kthread_run(car_thread, &car_ids[i], "car%d", i);
        if (IS_ERR(car_threads[i])) {
            printk(KERN_ERR "Failed to create car thread %d: %ld\n", 
                   i, PTR_ERR(car_threads[i]));
            car_threads[i] = NULL;
        }
        msleep(800); 
    }
    
    printk(KERN_INFO "Module loaded. Check /sys/kernel/parking/status\n");
    printk(KERN_INFO "Parking lot has %d total spaces\n", TOTAL_SPACES);
    return 0;
}

static void __exit parking_lot_exit(void) {
    int i;
    
    printk(KERN_INFO "Parking Lot Management Module Unloading\n");
    
    stop_threads = true;
    

    for (i = 0; i < TOTAL_CARS; i++) {
        if (car_threads[i] && !IS_ERR(car_threads[i])) {
            kthread_stop(car_threads[i]);
        }
    }
    

    sysfs_remove_file(parking_kobj, &status_attr.attr);
    kobject_put(parking_kobj);
    
    printk(KERN_INFO "Module unloaded\n");
}

module_init(parking_lot_init);
module_exit(parking_lot_exit);
