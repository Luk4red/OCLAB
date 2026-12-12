#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/time64.h>
#include <linux/timekeeping.h>
#define TOMSK_OFFSET (7 * 60 * 60)

static struct proc_dir_entry *file;
static int tsulab_show(struct seq_file *m, void *v){
    time64_t first = mktime64(1878, 5, 28, 0, 0, 0) - TOMSK_OFFSET;
    time64_t now = ktime_get_real_seconds();
    seq_printf(m, "С основания ТГУ прошло %lld секунд\n", (long long)(now - first));
    return 0;
}
static int __init tsulab_init(void){
    file = proc_create_single("tsulab", 0444, NULL, tsulab_show);
    if (!file) {
        pr_err("Невозможно создать /proc/tsulab\n");
        return -ENOMEM;
    }
    pr_info("Welcome to the Tomsk State University\n");
    return 0;
}
static void __exit tsulab_exit(void){
    proc_remove(file);
    pr_info("Tomsk State University forever!\n");
}

module_init(tsulab_init);
module_exit(tsulab_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Seconds since the founding of Tomsk State University");
