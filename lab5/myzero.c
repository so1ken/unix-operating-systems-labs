#include <linux/blk-mq.h>
#include <linux/blkdev.h>
#include <linux/highmem.h>
#include <linux/module.h>
#include <linux/string.h>

#define DEVICE_NAME "myzero"
#define DEVICE_SIZE_SECTORS (128 * 1024)

static struct blk_mq_tag_set myzero_tag_set;
static struct gendisk *myzero_disk;

static blk_status_t myzero_queue_rq(struct blk_mq_hw_ctx *hctx,
                                    const struct blk_mq_queue_data *bd)
{
    struct request *rq = bd->rq;
    struct req_iterator iter;
    struct bio_vec bvec;

    blk_mq_start_request(rq);

    if (req_op(rq) != REQ_OP_READ) {
        blk_mq_end_request(rq, BLK_STS_NOTSUPP);
        return BLK_STS_OK;
    }

    rq_for_each_segment(bvec, rq, iter) {
        char *buffer = kmap_local_page(bvec.bv_page);

        memset(buffer + bvec.bv_offset, 0, bvec.bv_len);
        kunmap_local(buffer);
    }

    blk_mq_end_request(rq, BLK_STS_OK);
    return BLK_STS_OK;
}

static const struct blk_mq_ops myzero_mq_ops = {
    .queue_rq = myzero_queue_rq,
};

static const struct block_device_operations myzero_fops = {
    .owner = THIS_MODULE,
};

static int __init myzero_init(void)
{
    int error;

    myzero_tag_set.ops = &myzero_mq_ops;
    myzero_tag_set.nr_hw_queues = 1;
    myzero_tag_set.queue_depth = 128;
    myzero_tag_set.numa_node = NUMA_NO_NODE;
    myzero_tag_set.flags = BLK_MQ_F_NO_SCHED_BY_DEFAULT;

    error = blk_mq_alloc_tag_set(&myzero_tag_set);
    if (error) {
        pr_err("myzero: cannot allocate request queue\n");
        return error;
    }

    myzero_disk = blk_mq_alloc_disk(&myzero_tag_set, NULL, NULL);
    if (IS_ERR(myzero_disk)) {
        error = PTR_ERR(myzero_disk);
        pr_err("myzero: cannot allocate disk\n");
        goto free_tag_set;
    }

    myzero_disk->fops = &myzero_fops;
    strscpy(myzero_disk->disk_name, DEVICE_NAME,
            sizeof(myzero_disk->disk_name));
    set_capacity(myzero_disk, DEVICE_SIZE_SECTORS);
    set_disk_ro(myzero_disk, true);

    error = add_disk(myzero_disk);
    if (error) {
        pr_err("myzero: cannot register disk\n");
        goto put_disk;
    }

    pr_info("myzero: registered read-only zero-filled block device\n");
    return 0;

put_disk:
    put_disk(myzero_disk);
free_tag_set:
    blk_mq_free_tag_set(&myzero_tag_set);
    return error;
}

static void __exit myzero_exit(void)
{
    del_gendisk(myzero_disk);
    put_disk(myzero_disk);
    blk_mq_free_tag_set(&myzero_tag_set);

    pr_info("myzero: unregistered block device\n");
}

module_init(myzero_init);
module_exit(myzero_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Student");
MODULE_DESCRIPTION("A simple read-only block device that returns zeroes");
