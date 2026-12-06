#include <linux/delay.h>
#include <linux/errno.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/random.h>
#include <linux/slab.h>
#include <linux/workqueue.h>

#define WORK_COUNT 4
#define MAX_ACTIVE 2
#define MIN_STAGES 2
#define MAX_STAGES 4

struct lab_work {
    struct work_struct work;
    unsigned int id;
    unsigned int stages;
    unsigned int completed;
};

static struct workqueue_struct *lab_queue;
static struct lab_work *lab_works[WORK_COUNT];

static void lab_work_handler(struct work_struct *work)
{
    struct lab_work *item = container_of(work, struct lab_work, work);
    unsigned int stage;

    pr_info("tsulab: work %u started (%u stages)\n",
            item->id, item->stages);

    for (stage = 1; stage <= item->stages; ++stage) {
        pr_info("tsulab: work %u: stage %u/%u\n",
                item->id, stage, item->stages);
        msleep(1000);
        item->completed = stage;
    }

    pr_info("tsulab: work %u completed (%u/%u stages)\n",
            item->id, item->completed, item->stages);
}

static void free_work_items(void)
{
    unsigned int i;

    for (i = 0; i < WORK_COUNT; ++i) {
        kfree(lab_works[i]);
        lab_works[i] = NULL;
    }
}

static int __init tsulab_init(void)
{
    unsigned int i;
    int ret = -ENOMEM;

    lab_queue = alloc_workqueue("tsulab_queue", WQ_UNBOUND, MAX_ACTIVE);
    if (!lab_queue) {
        pr_err("tsulab: cannot create workqueue\n");
        return -ENOMEM;
    }

    for (i = 0; i < WORK_COUNT; ++i) {
        lab_works[i] = kzalloc(sizeof(*lab_works[i]), GFP_KERNEL);
        if (!lab_works[i]) {
            pr_err("tsulab: cannot allocate work item %u\n", i + 1);
            goto error;
        }

        lab_works[i]->id = i + 1;
        lab_works[i]->stages = MIN_STAGES +
            (get_random_u32() % (MAX_STAGES - MIN_STAGES + 1));
        INIT_WORK(&lab_works[i]->work, lab_work_handler);
    }

    for (i = 0; i < WORK_COUNT; ++i) {
        if (!queue_work(lab_queue, &lab_works[i]->work)) {
            pr_err("tsulab: cannot queue work item %u\n", i + 1);
            ret = -EIO;
            goto error;
        }

        pr_info("tsulab: queued work %u with %u stages\n",
                lab_works[i]->id, lab_works[i]->stages);
    }

    pr_info("tsulab: module loaded, %u works queued, max active = %u\n",
            WORK_COUNT, MAX_ACTIVE);
    return 0;

error:
    flush_workqueue(lab_queue);
    destroy_workqueue(lab_queue);
    lab_queue = NULL;
    free_work_items();
    return ret;
}

static void __exit tsulab_exit(void)
{
    unsigned int i;

    pr_info("tsulab: module unloading, waiting for works\n");

    flush_workqueue(lab_queue);
    destroy_workqueue(lab_queue);
    lab_queue = NULL;

    for (i = 0; i < WORK_COUNT; ++i) {
        if (lab_works[i]) {
            pr_info("tsulab: work %u finished (%u/%u stages)\n",
                    lab_works[i]->id,
                    lab_works[i]->completed,
                    lab_works[i]->stages);
        }
    }

    free_work_items();
    pr_info("tsulab: all works completed; workqueue destroyed\n");
}

module_init(tsulab_init);
module_exit(tsulab_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("OS lab 4: long-running workqueue tasks");
