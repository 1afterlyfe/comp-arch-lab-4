#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/moduleparam.h>
#include <linux/slab.h>
#include <linux/list.h>
#include <linux/ktime.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("IO-35 Hurenko Roman");
MODULE_DESCRIPTION("Hello world module with param and time list");
MODULE_VERSION("1.0");

static unsigned int hello_count = 1;
module_param(hello_count, uint, 0444);
MODULE_PARM_DESC(hello_count,
     "Number of times to print 'Hello, world!' "
     "(0, 5-10 -> warning; >10 -> error -EINVAL)");

struct hello_event {
  struct list_head list;
  ktime_t time;
};

static LIST_HEAD(hello_events);

static int __init hello_init(void)
{
  unsigned int i;

  if (hello_count > 10) {
    pr_err("hello: invalid hello_count=%u (>10), aborting\n",
           hello_count);
    return -EINVAL;
  }

  if (hello_count == 0 ||
      (hello_count >= 5 && hello_count <= 10))
    pr_warn("hello: strange hello_count=%u\n", hello_count);

  for (i = 0; i < hello_count; i++) {
    struct hello_event *ev = kmalloc(sizeof(*ev), GFP_KERNEL);
    if (!ev) {
      pr_err("hello: kmalloc failed at i=%u\n", i);
      return -ENOMEM;
    }

    ev->time = ktime_get();
    list_add_tail(&ev->list, &hello_events);

    pr_info("Hello, world! (%u)\n", i + 1);
  }

  pr_info("hello: module loaded, hello_count=%u\n", hello_count);
  return 0;
}

static void __exit hello_exit(void)
{
  struct hello_event *ev, *tmp;
  int idx = 0;

  list_for_each_entry_safe(ev, tmp, &hello_events, list) {
    s64 ns = ktime_to_ns(ev->time);
    pr_info("hello: event %d time = %lld ns\n",
      idx, (long long)ns);

    list_del(&ev->list);
    kfree(ev);
    idx++;
  }

  pr_info("hello: module unloaded, freed %d events\n", idx);
}

module_init(hello_init);
module_exit(hello_exit);