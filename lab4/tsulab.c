#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/time.h>
#include <linux/timekeeping.h>
#include <linux/workqueue.h>
#include <linux/random.h>
#include <linux/delay.h>
#include <linux/mutex.h>
#include <linux/uaccess.h>

#define TOMSK_OFFSET (7*60*60)
#define JOB_COUNT 10
#define JOB_MAX 64
#define MAX_ACTIVE 5
struct job{
    struct work_struct work;
    int id;
    int steps;
    int delay_ms;
    int step;
};
static struct job jobs[JOB_MAX];
static int count;
static struct workqueue_struct *queue;
static struct proc_dir_entry *file;
static DEFINE_MUTEX(lock);
static void run_job(struct work_struct *work){
    struct job *j = container_of(work, struct job, work);
    for(int i = 1; i<=j->steps; i++){
        WRITE_ONCE(j->step, i);
        pr_info("tsulab: работа %d, этап %d/%d, %d мс\n", j->id, i, j->steps, j->delay_ms);
        msleep(j->delay_ms);
    }
    WRITE_ONCE(j->step, j->steps+1);
    pr_info("tsulab: работа %d завершена\n", j->id);
}
static int job_add(int steps, int delay_ms){
    struct job *j;
    if(count>=JOB_MAX) return -ENOSPC;
    j = &jobs[count];
    j->id = count + 1;
    j->steps = steps;
    j->delay_ms = delay_ms;
    j->step = 0;
    INIT_WORK(&j->work, run_job);
    queue_work(queue, &j->work);
    count++;
    return 0;
}
static int random_job(void){
    return job_add(get_random_u32_inclusive(3,5), get_random_u32_inclusive(1000,1500));
}
static int tsulab_show(struct seq_file *m, void *v){
    time64_t first = mktime64(1878, 5, 28, 0, 0, 0) - TOMSK_OFFSET;
    time64_t now = ktime_get_real_seconds();
    int step;
    seq_printf(m, "С основания ТГУ прошло %lld секунд\n", (long long)(now-first));
    mutex_lock(&lock);
    for(int i = 0; i<count; i++){
        step = READ_ONCE(jobs[i].step);
        seq_printf(m, "работа %d: ", jobs[i].id);
        if(step==0) seq_puts(m, "в очереди\n");
        else if(step>jobs[i].steps) seq_puts(m, "завершился\n");
        else seq_printf(m, "этап %d/%d\n", step, jobs[i].steps); 
    }
    mutex_unlock(&lock);
    return 0;
}
static int tsulab_open(struct inode *inode, struct file *f){
    return single_open(f, tsulab_show, NULL);
}
static ssize_t tsulab_write(struct file *f, const char __user *buf, size_t len, loff_t *offset){
    char command[64];
    char *args, *number;
    unsigned int steps, delay_ms;
    int error;
    if(len==0) return 0;
    else if(len>=sizeof(command)) return -E2BIG;
    else if(copy_from_user(command, buf, len)) return -EFAULT;
    else if(memchr(command, '\0', len)) return -EINVAL;
    command[len] = '\0';
    args = strim(command);
    if(strcmp(strsep(&args, " "), "add")!=0) return -EINVAL;
    else if(args){
        number = strsep(&args, " ");
        if(!args || kstrtouint(number, 10, &steps) || kstrtouint(args, 10, &delay_ms)) return -EINVAL;
        else if(steps<2 || steps>10 || delay_ms<1000 || delay_ms>3000) return -EINVAL;
    }
    mutex_lock(&lock);
    if(args) error = job_add(steps, delay_ms);
    else error = random_job();
    mutex_unlock(&lock);
    if(error) return error;
    return len;
}
static const struct proc_ops ops = {
    .proc_open = tsulab_open,
    .proc_read = seq_read,
    .proc_write = tsulab_write,
    .proc_lseek = seq_lseek,
    .proc_release = single_release,
};
static int __init tsulab_init(void){
    queue = alloc_workqueue("tsulab_queue", WQ_UNBOUND, MAX_ACTIVE);
    if(!queue) return -ENOMEM;
    mutex_lock(&lock);
    file = proc_create("tsulab", 0644, NULL, &ops);
    if(!file){
        mutex_unlock(&lock);
        destroy_workqueue(queue);
        return -ENOMEM;
    }
    for(int i = 0; i<JOB_COUNT; i++) random_job();
    mutex_unlock(&lock);
    pr_info("tsulab: в очереди %d\n", JOB_COUNT);
    return 0;
}
static void __exit tsulab_exit(void){
    int cancelled = 0;
    proc_remove(file);
    for(int i = 0; i<count; i++){
        if(cancel_work(&jobs[i].work)){
            cancelled++;
            pr_info("tsulab: отменен %d\n", jobs[i].id);
        }
    }
    flush_workqueue(queue);
    destroy_workqueue(queue);
    pr_info("tsulab: завершились %d, отменено %d\n", count-cancelled, cancelled);
}

module_init(tsulab_init);
module_exit(tsulab_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("4 lab on tsulab");