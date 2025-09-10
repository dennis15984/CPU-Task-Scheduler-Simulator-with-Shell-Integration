#include <stdlib.h>
#include <pthread.h>
#include <signal.h>
#include "include/shell.h"
#include "include/command.h"
#include "include/task.h"

int main(int argc, char *argv[])
{
	history_count = 0;
	for (int i = 0; i < MAX_RECORD_NUM; ++i)
    	history[i] = (char *)malloc(BUF_SIZE * sizeof(char));
	initial(argv[1]);	
	shell();

	for (int i = 0; i < MAX_RECORD_NUM; ++i)
    	free(history[i]);

	return 0;
}
