#include <stdio.h>
#include <unistd.h>

int main()
{
	printf("PID: %d\n", getpid());
	printf("Sleeping for 100 seconds...\n");
	fflush(stdout);

	sleep(100);

	printf("Done\n");
	return 0;
}