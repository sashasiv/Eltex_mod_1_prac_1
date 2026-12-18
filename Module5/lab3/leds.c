#include <linux/configfs.h>
#include <linux/init.h>
#include <linux/tty.h>         
#include <linux/kd.h>          
#include <linux/vt.h>
#include <linux/console_struct.h>       
#include <linux/vt_kern.h>
#include <linux/timer.h>
#include <linux/module.h> 
#include <linux/printk.h> 
#include <linux/kobject.h> 
#include <linux/sysfs.h> 
#include <linux/fs.h> 
#include <linux/string.h>

MODULE_AUTHOR("Sashasiv");
MODULE_DESCRIPTION("Модуль мигания лампочек клавиатуры с контролем через sysfs");
MODULE_LICENSE("GPL");
struct timer_list my_timer;
struct tty_driver *my_driver;
static int _kbledstatus = 0;
static int leds_control = 0b000; // Caps | Num | Scrol
#define BLINK_DELAY   HZ/5
#define RESTORE_LEDS  0xFF

static struct kobject *example_kobject;

static void my_timer_func(struct timer_list *ptr)
{
    int *pstatus = &_kbledstatus;
    if (*pstatus == leds_control)
        *pstatus = RESTORE_LEDS;
    else
        *pstatus = leds_control;
    (my_driver->ops->ioctl) (vc_cons[fg_console].d->port.tty, KDSETLED, *pstatus);
    my_timer.expires = jiffies + BLINK_DELAY;
    add_timer(&my_timer);
}

static ssize_t foo_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    return sprintf(buf, "%d\n", leds_control);
}

static ssize_t foo_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
    int ret, val=0;
    ret = sscanf(buf, "%d", &val);
    if (ret !=1)
        return -EINVAL;
    if (val < 0 || val > 7)
        return -EINVAL;
    leds_control = val; 
    return count;
}

static struct kobj_attribute foo_attribute =__ATTR(leds_control, 0660, foo_show, foo_store);

static int sys_init (void)
{
    int error = 0;

    pr_debug("Module initialized successfully \n");

    example_kobject = kobject_create_and_add("systest", kernel_kobj);
    if(!example_kobject)
        return -ENOMEM;

    error = sysfs_create_file(example_kobject, &foo_attribute.attr);
    if (error) {
        pr_debug("failed to create the foo file in /sys/kernel/systest \n");
        kobject_put(example_kobject);
    }

    return error;
}

static int kbleds_init(void)
{
    int i;
    printk(KERN_INFO "kbleds: loading\n");
    printk(KERN_INFO "kbleds: fgconsole is %x\n", fg_console);
    for (i = 0; i < MAX_NR_CONSOLES; i++) {
        if (!vc_cons[i].d)
            break;
        printk(KERN_INFO "poet_atkm: console[%i/%i] #%i, tty %lx\n", i,
            MAX_NR_CONSOLES, vc_cons[i].d->vc_num,
            (unsigned long)vc_cons[i].d->port.tty);
    }
    printk(KERN_INFO "kbleds: finished scanning consoles\n");
    my_driver = vc_cons[fg_console].d->port.tty->driver;
    printk(KERN_INFO "kbleds: tty driver name %s\n", my_driver->name);
    
    timer_setup(&my_timer, my_timer_func, 0);

    my_timer.expires = jiffies + BLINK_DELAY;
    add_timer(&my_timer);
    return 0;
}

static void sys_exit (void)
{
    kobject_put(example_kobject);
}

static int __init leds_init(void)
{
    int error;
    error = sys_init();
    if (error)
        return error;

    error = kbleds_init();
    if (error){
        sys_exit();
        return error;
    }
    return 0;
}

static void kbleds_cleanup(void)
{
    timer_delete_sync(&my_timer);
    (my_driver->ops->ioctl) (vc_cons[fg_console].d->port.tty, KDSETLED, RESTORE_LEDS);
}

static void __exit leds_exit(void)
{
    printk(KERN_INFO "leds: unloading...\n");
    kbleds_cleanup();
    sys_exit();
}

module_init(leds_init);
module_exit(leds_exit);