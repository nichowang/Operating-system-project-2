#include <linux/kernel.h>
#include <linux/syscalls.h>
#include <linux/sched.h>
#include <linux/sched/signal.h>
#include <linux/sched/cputime.h>
#include <linux/pid.h>
#include <linux/errno.h>
#include <linux/uaccess.h>
#include <linux/fdtable.h>
#include <linux/cred.h>
#include <linux/string.h>

struct prinfo {
	/* current state of process */
	long state;

	/* process id (input) */
	pid_t pid;

	/* process id of parent */
	pid_t parent_pid;

	/* pid of the youngest among older siblings */
	pid_t older_sibling_pid;

	/* pid of the oldest among younger siblings */
	pid_t younger_sibling_pid;

	/* process id of youngest child */
	pid_t youngest_child_pid;

	/* process start time */
	unsigned long start_time;

	/* CPU time spent in user mode */
	unsigned long user_time;

	/* CPU time spent in system mode */
	unsigned long sys_time;

	/* total user time of children */
	unsigned long cutime;

	/* total system time of children */
	unsigned long cstime;

	/* user ids of process owner */
	unsigned long ruid;
	unsigned long euid;
	unsigned long suid;

	/* name of program executed */
	char comm[16];

	/* The set of pending signals */
	unsigned long signal;

	/* Number of open file descriptors */
	unsigned long num_open_fds;
};

/* helper to count how many file descriptors are open */
static unsigned long count_open_fds(struct task_struct *task)
{
	struct files_struct *files;
	struct fdtable *fdt;
	unsigned long count = 0;
	int i;

	files = task->files;
	if (!files)
		return 0;

	spin_lock(&files->file_lock);
	fdt = files_fdtable(files);

	/* count non-NULL fd entries */
	for (i = 0; i < fdt->max_fds; i++) {
		if (rcu_dereference_check_fdtable(files, fdt->fd[i]))
			count++;
	}
	spin_unlock(&files->file_lock);

	return count;
}

/*
 * prinfo system call implementation
 * Gets process information for the pid specified in the user struct.
 * Returns 0 on success, -EINVAL if pid not found, -EFAULT on bad pointer.
 */
SYSCALL_DEFINE1(prinfo, struct prinfo *, p) {
	struct prinfo info;
	struct task_struct *task, *sibling, *child;
	struct list_head *pos;
	struct pid *pid_struct;
	const struct cred *cred;
	unsigned long youngest_child_start_time = 0;
	unsigned long older_sibling_start_time = 0;
	unsigned long younger_sibling_start_time = ULONG_MAX;
	u64 utime, stime;

	/* Check for NULL pointer */
	if (!p)
		return -EINVAL;

	/* Check if user pointer is valid */
	if (!access_ok(p, sizeof(struct prinfo)))
		return -EFAULT;

	/* Copy the structure from user space to get the pid */
	if (copy_from_user(&info, p, sizeof(struct prinfo)))
		return -EFAULT;

	/* Find the task by pid */
	rcu_read_lock();

	pid_struct = find_pid_ns(info.pid, &init_pid_ns);
	if (!pid_struct) {
		rcu_read_unlock();
		return -EINVAL;
	}

	task = pid_task(pid_struct, PIDTYPE_PID);
	if (!task) {
		rcu_read_unlock();
		return -EINVAL;
	}

	/* Fill in process state */
	info.state = task->state;

	/* Fill in parent pid */
	if (task->real_parent)
		info.parent_pid = task->real_parent->pid;
	else
		info.parent_pid = 0;

	/* Initialize sibling and child pids */
	info.older_sibling_pid = 0;
	info.younger_sibling_pid = 0;
	info.youngest_child_pid = 0;

	/*
	 * Find siblings by walking parent's child list.
	 * Older siblings have earlier start times.
	 */
	if (task->real_parent) {
		/* check each sibling */
		list_for_each(pos, &task->real_parent->children) {
			sibling = list_entry(pos, struct task_struct, sibling);
			if (sibling == task)
				continue;

			if (sibling->start_time < task->start_time) {
				/* older sibling */
				if (older_sibling_start_time == 0 ||
				    sibling->start_time > older_sibling_start_time) {
					/* youngest of the older ones */
					older_sibling_start_time = sibling->start_time;
					info.older_sibling_pid = sibling->pid;
				}
			} else if (sibling->start_time > task->start_time) {
				/* younger sibling */
				if (sibling->start_time < younger_sibling_start_time) {
					/* oldest of the younger ones */
					younger_sibling_start_time = sibling->start_time;
					info.younger_sibling_pid = sibling->pid;
				}
			}
		}
	}

	/* Find youngest child */
	list_for_each(pos, &task->children) {
		child = list_entry(pos, struct task_struct, sibling);
		if (youngest_child_start_time == 0 ||
		    child->start_time > youngest_child_start_time) {
			youngest_child_start_time = child->start_time;
			info.youngest_child_pid = child->pid;
		}
	}

	/* Fill in start time */
	info.start_time = task->start_time;

	/* Get CPU times */
	task_cputime_adjusted(task, &utime, &stime);
	info.user_time = nsecs_to_jiffies(utime);
	info.sys_time = nsecs_to_jiffies(stime);

	/* Get children's CPU times (already in jiffies) */
	info.cutime = task->signal->cutime;
	info.cstime = task->signal->cstime;

	/* Get user IDs */
	cred = get_task_cred(task);
	info.ruid = cred->uid.val;
	info.euid = cred->euid.val;
	info.suid = cred->suid.val;
	put_cred(cred);

	/* Copy command name, truncate to 15 bytes + null terminator */
	strncpy(info.comm, task->comm, 15);
	info.comm[15] = '\0';

	/* Get pending signals */
	info.signal = task->pending.signal.sig[0] |
		      task->signal->shared_pending.signal.sig[0];

	/* Count open file descriptors */
	info.num_open_fds = count_open_fds(task);

	rcu_read_unlock();

	/* Copy the structure back to user space */
	if (copy_to_user(p, &info, sizeof(struct prinfo)))
		return -EFAULT;

	return 0;
}
