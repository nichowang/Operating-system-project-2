#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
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

int main()
{
	struct prinfo info;
	pid_t my_pid = getpid();
	sigset_t block_set;
	long ret;

	printf("My PID: %d\n", my_pid);

	/* Block SIGUSR2 */
	sigemptyset(&block_set);
	sigaddset(&block_set, SIGUSR2);

	if (sigprocmask(SIG_BLOCK, &block_set, NULL) == -1) {
		perror("sigprocmask");
		exit(1);
	}
	printf("Blocked SIGUSR2\n");

	/* Send SIGUSR2 twice */
	printf("Sending SIGUSR2 twice...\n");
	kill(my_pid, SIGUSR2);
	kill(my_pid, SIGUSR2);

	/* Call prinfo */
	memset(&info, 0, sizeof(struct prinfo));
	info.pid = my_pid;

	ret = syscall(__NR_prinfo, &info);

	if (ret < 0) {
		perror("prinfo failed");
		exit(1);
	}

	printf("Pending signals: 0x%lx\n", info.signal);

	return 0;
}