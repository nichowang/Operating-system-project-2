#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/syscall.h>
#include <sys/types.h>
#include <errno.h>
#include <string.h>

#define __NR_prinfo 181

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
	unsigned long cutime;
	unsigned long cstime;
	unsigned long ruid;
	unsigned long euid;
	unsigned long suid;
	char comm[16];
	unsigned long signal;
	unsigned long num_open_fds;
};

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

int main()
{
	struct prinfo info;
	pid_t my_pid = getpid();
	long ret;

	printf("My PID: %d\n", my_pid);
	printf("Calling prinfo on myself...\n");

	memset(&info, 0, sizeof(struct prinfo));
	info.pid = my_pid;

	ret = syscall(__NR_prinfo, &info);

	if (ret < 0) {
		perror("prinfo failed");
		exit(1);
	}

	printf("State: %ld (%s)\n", info.state, get_state_string(info.state));
	printf("Command: %s\n", info.comm);
	printf("Parent PID: %d\n", info.parent_pid);

	return 0;
}