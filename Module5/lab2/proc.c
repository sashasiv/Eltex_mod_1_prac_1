/**
##Makefile
obj-m += proc.o

all:
	make -C /lib/modules/$(shell uname -r)/build M=$(shell pwd) modules
clean:
	make -C /lib/modules/$(shell uname -r)/build M=$(shell pwd) clean
*/

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/proc_fs.h>
#include <linux/sched.h>
#include <linux/uaccess.h>
#include <linux/slab.h>

#define MAX_MSG 10
#define ACC_RIGHTS 0664

static int len;

static char *msg;

static ssize_t read_proc(struct file *filp,char __user *buf,size_t count,loff_t *offp )
{

    if (*offp >= len){
        return 0;
    }

    if(count > len - *offp)
    {
        count = len - *offp;
    }

    if (copy_to_user(buf, msg + *offp, count)) {
        pr_err("read_proc: copy_to_user failed\n");
        return -EFAULT;
    }

    *offp += count;

    return count;
}

static ssize_t write_proc(struct file *filp,const char __user *buf,size_t count,loff_t *offp)
{
    size_t orig_count = count;
    if (*offp != 0){
        return -EINVAL;
    }

    if (count > MAX_MSG){
        count = MAX_MSG;
    }

    if (copy_from_user(msg, buf, count)) {
        pr_err("write_proc: copy_from_user failed\n");
        return -EFAULT;
    }

    len=count;
    // Возвращаем изначальный размер чтобы echo (и подобные) не пытались протолкнуть хвост в буфер
    return orig_count; 
}

static const struct proc_ops proc_fops = {
    .proc_read  = read_proc,
    .proc_write = write_proc,
};

static int create_new_proc_entry(void) 
{
    msg = kmalloc(MAX_MSG * sizeof(char), GFP_KERNEL);
    if (!msg) {
        pr_err("create_new_proc_entry: kmalloc failed\n");
        return -ENOMEM;
    }

    if (!proc_create("lab2", ACC_RIGHTS, NULL, &proc_fops)) {
        pr_err("create_new_proc_entry: proc_create failed\n");
        kfree(msg);
        msg = NULL;
        return -ENOMEM;
    }
    return 0;
}


static int __init proc_init (void) {
    return create_new_proc_entry();
}

static void __exit proc_cleanup(void) {
    remove_proc_entry("lab2",NULL);
    kfree(msg);
    msg = NULL;
}

MODULE_LICENSE("Trust_me");
MODULE_AUTHOR("Sashasiv");
MODULE_DESCRIPTION("Модуль ядра для обмена информацией с userspace через proc.");

module_init(proc_init);
module_exit(proc_cleanup);