#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/proc_fs.h>
#include <linux/uaccess.h>
#include <linux/ktime.h>

MODULE_LICENSE("GPL");

#define PROC_NAME "tsulab"
static struct proc_dir_entry *proc_file;

static ssize_t procfile_read(struct file *file, char __user *buffer,
                            size_t buffer_length, loff_t *offset)
{
    char message[100];
    int length;
    unsigned int uptime_sec;

    if (*offset != 0)
        return 0;

    uptime_sec = (unsigned int)ktime_get_seconds();
    length = snprintf(message, sizeof(message), "Uptime: %u seconds\n", uptime_sec);
    
    if (length < 0)
        return -EINVAL;
    if (length > buffer_length)
        length = buffer_length;

    if (copy_to_user(buffer, message, length))
        return -EFAULT;

    *offset += length;
    return length;
}

static const struct proc_ops proc_file_ops = {
    .proc_read = procfile_read,
};

static int __init tsulab_init(void)
{
    pr_info("Welcome to the Tomsk State University\n");

    proc_file = proc_create(PROC_NAME, 0444, NULL, &proc_file_ops);
    if (!proc_file)
        return -ENOMEM;

    return 0;
}

static void __exit tsulab_exit(void)
{
    proc_remove(proc_file);
    pr_info("Tomsk State University forever!\n");
}

module_init(tsulab_init);
module_exit(tsulab_exit);
