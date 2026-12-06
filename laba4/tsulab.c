#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/uaccess.h>
#include <linux/ktime.h>
#include <linux/workqueue.h>
#include <linux/slab.h>
#include <linux/delay.h>
#include <linux/random.h>

MODULE_LICENSE("GPL");

#define NUM_JOBS 3


struct lab_work {
    struct work_struct work;
    unsigned int id;
    unsigned int stages;
    unsigned int completed;
};

static struct proc_dir_entry *proc_file;
static struct workqueue_struct *queue;
static struct lab_work *jobs[NUM_JOBS];


static ssize_t proc_read(struct file *f, char __user *buf, size_t len, loff_t *off) {
    char msg[64];
    int l;
    if (*off) return 0;
    l = snprintf(msg, sizeof(msg), "Uptime: %u\n", (unsigned int)ktime_get_seconds());
    if (l > len) l = len;
    if (copy_to_user(buf, msg, l)) return -EFAULT;
    *off += l;
    return l;
}

static const struct proc_ops p_ops = { .proc_read = proc_read };


static void lab_work_handler(struct work_struct *work) {
    struct lab_work *item;
    unsigned int stage;


    item = container_of(work, struct lab_work, work);


    for (stage = 0; stage < item->stages; ++stage) {
        pr_info("work %u: stage %u/%u\n", item->id, stage + 1, item->stages);
        msleep(1000);
        item->completed = stage + 1;
    }
    pr_info("work %u finished\n", item->id);
}


static int __init init_fn(void) {
    int i;


    proc_file = proc_create("tsulab", 0444, NULL, &p_ops);
    pr_info("Welcome to the Tomsk State University\n");


    queue = alloc_workqueue("tsulab_queue", WQ_UNBOUND, 2);
    if (!queue) return -ENOMEM;

    for (i = 0; i < NUM_JOBS; i++) {

        jobs[i] = kmalloc(sizeof(struct lab_work), GFP_KERNEL);
        if (!jobs[i]) {
            pr_err("Failed to allocate memory for work %d\n", i);
            return -ENOMEM;
        }

        jobs[i]->id = i + 1;
        jobs[i]->stages = (get_random_u32() % 3) + 3; 
        jobs[i]->completed = 0;


        INIT_WORK(&jobs[i]->work, lab_work_handler);
        queue_work(queue, &jobs[i]->work);
    }

    pr_info("Module loaded, init finished immediately!\n");
    return 0;
}


static void __exit exit_fn(void) {
    int i;

    pr_info("Waiting for works to finish...\n");


    flush_workqueue(queue);


    for (i = 0; i < NUM_JOBS; i++) {
        kfree(jobs[i]);
    }


    destroy_workqueue(queue);


    proc_remove(proc_file);

    pr_info("Tomsk State University forever!\n");
}

module_init(init_fn);
module_exit(exit_fn);
