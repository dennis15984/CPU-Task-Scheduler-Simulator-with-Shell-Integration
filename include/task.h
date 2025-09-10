#ifndef TASK_H
#define TASK_H
#include<ucontext.h>
typedef enum{
	READY,
	RUNNING,
	WAITING,
	TERMINATED,
}task_state;
struct tasks{
        ucontext_t task;
        task_state status;
        char* task_name;
        int priority;
        int TID;
        int running_time;
        int waiting_time;
        int turnaround_time;
        int sleep_time;
	int *resources;
	int *resource_check;
	int resource_count;
	int resource_flag;
        struct tasks* next;
        struct tasks* previous;
};
struct tasks* working_struct;

void initial(char*);
void task_create(char*,char*,int);
void check_order_size();
void expansion();
void print_order();
void task_scheduler();
void fcfs_algo();
void rr_algo();
void pp_algo();
void* prior_select();
void sig_handler(int);
void time_add();
void delete_task(char*);
void wait_resource();
void task_check_resource();
void task_sleep(int);
void task_exit();

#endif
