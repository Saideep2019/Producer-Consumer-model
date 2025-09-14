#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/kthread.h>
#include <linux/semaphore.h>
#include <linux/slab.h>

static int prod = 0;
static int cons = 0;
static int size = 0;

module_param(prod, int, 0644);
module_param(cons, int, 0644);
module_param(size, int, 0644);

MODULE_PARM_DESC(prod, "Number of producer threads");
MODULE_PARM_DESC(cons, "Number of consumer threads");
MODULE_PARM_DESC(size, "Size of the counting semaphore");

static struct semaphore empty;
static struct semaphore full;
static struct task_struct **producer_threads;
static struct task_struct **consumer_threads;

static int producer_function(void *data)
{
    int id = *(int*)data;
    while (!kthread_should_stop()) {
       if(down_interruptible(&empty)){
	printk(KERN_WARNING "Producer-%d interrupted while waiting on empty semaphore\n", id);
		break;
	}
        printk(KERN_INFO "An item has been produced by Producer-%d\n", id);
        up(&full);
    }
    return 0;
}

static int consumer_function(void *data)
{
    int id = *(int*)data;
    while (!kthread_should_stop()) {
      if (down_interruptible(&full)){
	printk(KERN_WARNING "Consumer-%d interrupted while waiting on full semaphore\n", id);
	break;
}
        printk(KERN_INFO "An item has been consumed by Consumer-%d\n", id);
        up(&empty);
    }
    return 0;
}

static int __init producer_consumer_init(void)
{
    int i;
    int *id;

    sema_init(&empty, size);
    sema_init(&full, 0);

    producer_threads = kmalloc(sizeof(struct task_struct*) * prod, GFP_KERNEL);
    consumer_threads = kmalloc(sizeof(struct task_struct*) * cons, GFP_KERNEL);

    for (i = 0; i < prod; i++) {
        id = kmalloc(sizeof(int), GFP_KERNEL);
        *id = i + 1;
        producer_threads[i] = kthread_run(producer_function, id, "Producer-%d", *id);
    }

    for (i = 0; i < cons; i++) {
        id = kmalloc(sizeof(int), GFP_KERNEL);
        *id = i + 1;
        consumer_threads[i] = kthread_run(consumer_function, id, "Consumer-%d", *id);
    }

    return 0;
}

static void __exit producer_consumer_exit(void)
{
    int i;

    for (i = 0; i < prod; i++) {
        if (producer_threads[i]) {
            kthread_stop(producer_threads[i]);
        }
    }

    for (i = 0; i < cons; i++) {
        if (consumer_threads[i]) {
            kthread_stop(consumer_threads[i]);
        }
    }

    kfree(producer_threads);
    kfree(consumer_threads);
}

module_init(producer_consumer_init);
module_exit(producer_consumer_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Saideep Ambari");
MODULE_DESCRIPTION("Producer Consumer Kernel Module");
