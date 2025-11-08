#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/syscall.h>
#include <sys/types.h>
#include <errno.h>
#include <string.h>

#define __NR_prinfo 181

/* this struct needs to match exactly with the one in the kernel */
struct prinfo {
	long state;
	pid_t pid;
	pid_t parent_pid;
	pid_t older_sibling_pid;
	pid_t younger_sibling_pid;
	pid_t youngest_child_pid;
	unsigned long start_time;
	unsigned long user_time;
	unsigned long sys_time;
	unsigned long cutime;		/* cumulative child user time */
	unsigned long cstime;		/* cumulative child system time */
	unsigned long ruid;
	unsigned long euid;
	unsigned long suid;
	char comm[16];			/* command name */
	unsigned long signal;		/* pending signal bitmask */
	unsigned long num_open_fds;
};

/* convert state number to a readable string
   state values come from include/linux/sched.h */
const char *get_state_string(long state)
{
	switch(state) {
		case 0: return "RUNNING";
		case 1: return "INTERRUPTIBLE";
		case 2: return "UNINTERRUPTIBLE";
		case 4: return "STOPPED";
		case 8: return "TRACED";
		case 16: return "DEAD";
		case 32: return "ZOMBIE";
		case 64: return "DEAD";
		case 128: return "WAKEKILL";
		case 256: return "WAKING";
		case 512: return "PARKED";
		case 1024: return "NOLOAD";
		case 2048: return "NEW";
		default: return "UNKNOWN";
	}
}

/* print out the process info */
void print_prinfo(struct prinfo *info)
{
	printf("===============================================\n");
	printf("Process Information for PID: %d\n", info->pid);
	printf("===============================================\n");
	printf("State:                 %ld (%s)\n", info->state, get_state_string(info->state));
	printf("Process ID:            %d\n", info->pid);
	printf("Parent PID:            %d\n", info->parent_pid);
	printf("Older Sibling PID:     %d\n", info->older_sibling_pid);
	printf("Younger Sibling PID:   %d\n", info->younger_sibling_pid);
	printf("Youngest Child PID:    %d\n", info->youngest_child_pid);
	printf("Start Time:            %lu\n", info->start_time);
	printf("User Time:             %lu jiffies\n", info->user_time);
	printf("System Time:           %lu jiffies\n", info->sys_time);
	printf("Children User Time:    %lu jiffies\n", info->cutime);
	printf("Children System Time:  %lu jiffies\n", info->cstime);
	printf("Real UID:              %lu\n", info->ruid);
	printf("Effective UID:         %lu\n", info->euid);
	printf("Saved UID:             %lu\n", info->suid);
	printf("Command:               %s\n", info->comm);
	printf("Pending Signals:       0x%lx\n", info->signal);
	printf("Open File Descriptors: %lu\n", info->num_open_fds);
	printf("===============================================\n");
}

/* debug function to check struct offsets
   useful for making sure userspace and kernel structs match up */
void print_offset_debug()
{
	printf("\n=== Structure Offset Debug Information ===\n");
	printf("state offset:              0x%lx\n", __builtin_offsetof(struct prinfo, state));
	printf("pid offset:                0x%lx\n", __builtin_offsetof(struct prinfo, pid));
	printf("parent_pid offset:         0x%lx\n", __builtin_offsetof(struct prinfo, parent_pid));
	printf("older_sibling_pid offset:  0x%lx\n", __builtin_offsetof(struct prinfo, older_sibling_pid));
	printf("younger_sibling_pid offset:0x%lx\n", __builtin_offsetof(struct prinfo, younger_sibling_pid));
	printf("youngest_child_pid offset: 0x%lx\n", __builtin_offsetof(struct prinfo, youngest_child_pid));
	printf("start_time offset:         0x%lx\n", __builtin_offsetof(struct prinfo, start_time));
	printf("user_time offset:          0x%lx\n", __builtin_offsetof(struct prinfo, user_time));
	printf("sys_time offset:           0x%lx\n", __builtin_offsetof(struct prinfo, sys_time));
	printf("cutime offset:             0x%lx\n", __builtin_offsetof(struct prinfo, cutime));
	printf("cstime offset:             0x%lx\n", __builtin_offsetof(struct prinfo, cstime));
	printf("ruid offset:               0x%lx\n", __builtin_offsetof(struct prinfo, ruid));
	printf("euid offset:               0x%lx\n", __builtin_offsetof(struct prinfo, euid));
	printf("suid offset:               0x%lx\n", __builtin_offsetof(struct prinfo, suid));
	printf("comm offset:               0x%lx\n", __builtin_offsetof(struct prinfo, comm));
	printf("signal offset:             0x%lx\n", __builtin_offsetof(struct prinfo, signal));
	printf("num_open_fds offset:       0x%lx\n", __builtin_offsetof(struct prinfo, num_open_fds));
	printf("Total structure size:      0x%lx\n", sizeof(struct prinfo));
	printf("=========================================\n\n");
}

int main(int argc, char *argv[])
{
	struct prinfo info;
	pid_t target_pid;
	long ret;

	if (argc < 2) {
		fprintf(stderr, "Usage: %s <pid> [debug]\n", argv[0]);
		fprintf(stderr, "  pid:   Process ID to query\n");
		fprintf(stderr, "  debug: Optional - print structure offsets\n");
		exit(1);
	}

	target_pid = atoi(argv[1]);

	/* optional debug mode to check struct layout */
	if (argc > 2 && strcmp(argv[2], "debug") == 0) {
		print_offset_debug();
	}

	/* need to pass the pid in the struct */
	memset(&info, 0, sizeof(struct prinfo));
	info.pid = target_pid;

	/* syscall 181 is our prinfo system call */
	ret = syscall(__NR_prinfo, &info);

	if (ret < 0) {
		perror("prinfo syscall failed");
		fprintf(stderr, "Error code: %d\n", errno);
		/* EINVAL usually means the pid doesn't exist */
		if (errno == EINVAL) {
			fprintf(stderr, "Process with PID %d does not exist or invalid argument\n", target_pid);
		} else if (errno == EFAULT) {
			fprintf(stderr, "Bad address provided to system call\n");
		}
		exit(1);
	}

	print_prinfo(&info);

	return 0;
}
