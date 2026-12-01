#include <linux/errno.h>
#include <linux/fs.h>
#include <linux/kernel.h>
#include <linux/ktime.h>
#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/uaccess.h>
#include <linux/version.h>

#define PROC_FILE_NAME "tsulab"

static struct proc_dir_entry *tsulab_entry;

static ssize_t tsulab_read(struct file *file, char __user *buffer,
                           size_t count, loff_t *offset)
{
    char message[64];
    unsigned long long uptime;
    int length;
    size_t remaining;
    size_t bytes_to_copy;

    (void)file;

    uptime = (unsigned long long)ktime_get_boottime_seconds();
    length = scnprintf(message, sizeof(message),
                       "System uptime: %llu seconds\n", uptime);

    if (*offset < 0 || *offset >= (loff_t)length) {
        return 0;
    }

    remaining = (size_t)((loff_t)length - *offset);
    bytes_to_copy = min(count, remaining);

    if (copy_to_user(buffer, message + (size_t)*offset, bytes_to_copy)) {
        return -EFAULT;
    }

    *offset += (loff_t)bytes_to_copy;
    return (ssize_t)bytes_to_copy;
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
static const struct proc_ops tsulab_proc_ops = {
    .proc_read = tsulab_read,
};
#else
static const struct file_operations tsulab_proc_ops = {
    .owner = THIS_MODULE,
    .read = tsulab_read,
};
#endif

static int __init tsulab_init(void)
{
    tsulab_entry = proc_create(PROC_FILE_NAME, 0444, NULL,
                               &tsulab_proc_ops);
    if (!tsulab_entry) {
        pr_err("tsulab: failed to create /proc/%s\n", PROC_FILE_NAME);
        return -ENOMEM;
    }

    pr_info("Welcome to the Tomsk State University\n");
    return 0;
}

static void __exit tsulab_exit(void)
{
    proc_remove(tsulab_entry);
    pr_info("Tomsk State University forever!\n");
}

module_init(tsulab_init);
module_exit(tsulab_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Simple TSU Linux kernel module with a proc file");
