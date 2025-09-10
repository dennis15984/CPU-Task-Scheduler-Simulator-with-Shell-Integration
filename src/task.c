#include "../include/task.h"
#include "../include/function.h"
#include "../include/shell.h"
#include "../include/resource.h"
#include <ucontext.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <signal.h>
#include <sys/time.h>
#define	NUM_OF_TASK_FUNC 14

typedef struct tasks task_struct;
void (*task_func[])(void)={
	&test_exit,
	&test_sleep,
	&test_resource1,
	&test_resource2,
	&idle,
	&task1,
	&task2,
	&task3,
	&task4,
	&task5,
	&task6,
	&task7,
	&task8,
	&task9
};
char* func_name_list[]={
	"test_exit",
	"test_sleep",
	"test_resource1",
	"test_resource2",
	"idle",
	"task1",
	"task2",
	"task3",
	"task4",
	"task5",
	"task6",
	"task7",
	"task8",
	"task9"
};

void task_wakeup(task_struct*);

char* rr_word="RR";
char* fcfs_word="FCFS";
char* pp_word="PP";
char* algo_type;
task_struct* ready_queue,*waiting_queue,*terminated,*waiting_resource;
task_struct* ready_end,*waiting_end,*terminated_end,*resource_end;
int ready_idx=0, waiting_idx=0,resource_idx=0;
task_struct** order;
int order_idx=0,order_size=0;
ucontext_t store_task,main_task,shell_t;
struct itimerval t;
int time_quantum=0,protect=0;

void initial(char* algo){
	algo_type=strdup(algo);
	ready_queue=(task_struct*)malloc(sizeof(task_struct));
	waiting_queue=(task_struct*)malloc(sizeof(task_struct));
	terminated=(task_struct*)malloc(sizeof(task_struct));
	waiting_resource=(task_struct*)malloc(sizeof(task_struct));
	ready_queue->TID=-1;
	waiting_queue->TID=-1;
	terminated->TID=-1;
	waiting_resource->TID=-1;
	ready_end=ready_queue;
	waiting_end=waiting_queue;
	terminated_end=terminated;
	resource_end=waiting_resource;
	order=(task_struct**)malloc(10*sizeof(task_struct*));
	order_size=10;
	signal(SIGTSTP,sig_handler);
	signal(SIGVTALRM,sig_handler);
	shell_t.uc_stack.ss_sp=malloc(10000);
	shell_t.uc_stack.ss_size=10000;
	store_task.uc_stack.ss_sp=malloc(10000);
	store_task.uc_stack.ss_size=10000;
	getcontext(&shell_t);
	makecontext(&shell_t,shell,0);
	t.it_interval.tv_usec=10;
	t.it_interval.tv_sec=0;
	t.it_value.tv_usec=10;
	t.it_value.tv_sec=0;
	if(strcmp(algo_type,rr_word)==0){
		working_struct=ready_queue;
	}
	setitimer(ITIMER_VIRTUAL,&t,NULL);
}
void task_create(char* task_name, char* func_name, int priority){
	void (*func)(void)=NULL;
	for(int i=0;i<NUM_OF_TASK_FUNC;i++){
		if(strcmp(func_name,func_name_list[i])==0){
			func=task_func[i];
		}
	}
	
	task_struct* new_task=(task_struct*)malloc(sizeof(task_struct));
	getcontext(&new_task->task);
	new_task->task.uc_stack.ss_sp=malloc(10000);
	new_task->task.uc_stack.ss_size=10000;
	makecontext(&new_task->task, func, 0);
	
	new_task->next=NULL;
	new_task->task_name=(char*)malloc(sizeof(char)*50);
	strcpy(new_task->task_name,task_name);
	new_task->priority=priority;
	new_task->status=READY;
	new_task->TID=order_idx;
	new_task->running_time=0;
	new_task->waiting_time=0;
	new_task->turnaround_time=0;
	new_task->sleep_time=0;
	new_task->resource_count=0;
	new_task->resources=(int*)calloc(8,sizeof(int));
	new_task->resource_check=(int*)calloc(8,sizeof(int));
	new_task->resource_flag=0;
	if(strcmp(algo_type,rr_word)==0&&ready_idx>0){
		ready_end->task.uc_link=&new_task->task;
	}
	
	printf("Task %s is ready.\n",new_task->task_name);
	order[order_idx]=new_task;
	order_idx++;
	check_order_size();
	ready_end->next=new_task;
	new_task->previous=ready_end;
	ready_idx++;
	ready_end=ready_end->next;
}
void check_order_size(){
	if(order_idx>=order_size-1)
		expansion();
}
void expansion(){
	task_struct** old=order;
	order_size+=10;
	task_struct** new=(task_struct**)malloc(order_size*sizeof(task_struct*));
	for(int i=0;i<order_idx;i++){
		new[i]=old[i];
	}
	order=new;
	free(old);
}
void print_order(){
	char* state_msg;
	printf("TID|        name|       state|     running|     waiting|  turnaround|   resources|    priority\n");
	printf("----------------------------------------------------------------------------------------------\n");
	for(int i=0;i<order_idx;i++){
		if(order[i]->status==READY) state_msg="READY";
		else if(order[i]->status==RUNNING) state_msg="RUNNING";
		else if(order[i]->status==WAITING) state_msg="WAITING";
		else if(order[i]->status==TERMINATED) state_msg="TERMINATED";
		printf("%3d%13s%13s%13d%13d",order[i]->TID+1,order[i]->task_name,state_msg,order[i]->running_time,order[i]->waiting_time);
		if(order[i]->status==TERMINATED){
			printf("%13d",order[i]->turnaround_time);
		}
		else printf("%13s","none");
		if(order[i]->resource_flag==1){
			char temp[20]={};
			for(int j=0;j<9;j++){
				char temp1[3];
				if(order[i]->resources[j]==1){
					sprintf(temp1,"%d",j);
					strcat(temp,temp1);
					strcat(temp," ");
				}
			}
			printf("%13s",temp);
		}
		else printf("%13s","none");
		printf("%13d\n",order[i]->priority);
	}
}
int flag=0;
void task_scheduler(){
	working_struct=ready_queue->next;
	getcontext(&main_task);
	while(ready_idx>0){
		flag=0;
		if(strcmp(algo_type,rr_word)==0){
			if(working_struct->status!=TERMINATED)
				working_struct->status=READY;
			if(working_struct->next!=NULL)
				working_struct=working_struct->next;
			else if(ready_queue->next!=NULL)
				working_struct=ready_queue->next;
			working_struct->status=RUNNING;
			printf("Task %s is running.\n",working_struct->task_name);
			setcontext(&working_struct->task);
		}
		if(strcmp(algo_type,fcfs_word)==0){
			fcfs_algo();
		}
		else if(strcmp(algo_type,pp_word)==0){
			pp_algo();
		}
	}
	while(ready_idx==0 && (waiting_idx>0 || resource_idx>0)){
		if(flag==0){
			flag=1;
			printf("CPU idle!\n");
		}
		if(ready_idx>0)
			task_scheduler();
	}
	if(ready_idx==0 && waiting_idx==0 && resource_idx==0){
		printf("Simulation over.\n");
		setcontext(&shell_t);
	}
	task_scheduler();
}
void fcfs_algo(){
	while(ready_idx!=0 && ready_queue->next!=NULL){
		working_struct=ready_queue->next;
		working_struct->status=RUNNING;
		printf("Task %s is running.\n",working_struct->task_name);
		swapcontext(&main_task,&working_struct->task);
	}
	task_scheduler();
}
void pp_algo(){
	while(ready_idx!=0 && ready_queue->next!=NULL){
		working_struct=(task_struct*)prior_select();
		working_struct->status=RUNNING;
		printf("Task %s is running.\n",working_struct->task_name);
		swapcontext(&main_task,&working_struct->task);	
	}
	task_scheduler();
}
void* prior_select(){
	task_struct* higher=ready_queue->next;
	task_struct* temp=ready_queue->next;
	for(int i=0;i<ready_idx;i++){
		if(temp->priority < higher->priority){
			higher=temp;
		}
		temp=temp->next;
	}
	return higher;
}
void sig_handler(int sig){	
	if(sig==SIGTSTP){
		int flag=0;
		getcontext(&store_task);
		if(flag==0){
			flag=1;
			working_struct->task=store_task;
			printf("Simulation over.\n");
			setcontext(&shell_t);
		}
	}
	else if(sig==SIGVTALRM){
		time_add();
		time_quantum+=10;
		if(time_quantum==30 && ready_idx>1 && strcmp(algo_type,rr_word)==0 && protect==0){
			int flag=0;
			getcontext(&store_task);
			if(flag==0){
				flag=1;
				working_struct->task=store_task;
				time_quantum=0;
				setcontext(&main_task);
			}
		}
	}
}
void time_add(){
	for(int i=0;i<order_idx;i++){
		if(order[i]->status==RUNNING){
			order[i]->running_time++;
		}
		else if(order[i]->status==READY){
			order[i]->waiting_time++;
		}
		else if(order[i]->status==WAITING){
			order[i]->sleep_time--;
			if(order[i]->sleep_time==0){
				task_wakeup(order[i]);
			}
		}
		if(order[i]->status!=TERMINATED)
			order[i]->turnaround_time++;
	}
}
void delete_task(char* task_name){
	task_struct* temp=ready_queue->next;
	for(int i=1;i<=ready_idx;i++){
		if(strcmp(task_name, temp->task_name)==0){
			temp->status=TERMINATED;
			printf("Task %s is killed.\n",task_name);
			if(temp->next!=NULL){
				temp->previous->next=temp->next;
				temp->next->previous=temp->previous;
			}
			else{
				ready_end=ready_end->previous;
				temp->previous->next=NULL;
			}
			terminated_end->next=temp;
			temp->previous=terminated_end;
			terminated_end=terminated_end->next;
			ready_idx--;
			return;
		}
		temp=temp->next;
	}
	temp=waiting_queue->next;
	for(int i=1;i<=waiting_idx;i++){
		if(strcmp(task_name,temp->task_name)==0){
			temp->status=TERMINATED;
			printf("Task %s is killed.\n",task_name);
			if(temp->next!=NULL){
				temp->previous->next=temp->next;
				temp->next->previous=temp->previous;
			}
			else{
				waiting_end=waiting_end->previous;
				temp->previous->next=NULL;
			}
			terminated_end->next=temp;
			terminated_end=terminated_end->next;
			waiting_idx--;
			return;
		}
		temp=temp->next;
	}
}
void task_wakeup(task_struct* temp){
	protect=1;
	temp->status=READY;
	if(temp->next!=NULL){
		temp->previous->next=temp->next;
		temp->next->previous=temp->previous;
	}
	else{
		waiting_end=waiting_end->previous;
		temp->previous->next=NULL;
	}
	temp->previous=ready_end;
	ready_end->next=temp;
	ready_end=ready_end->next;
	temp->next=NULL;
	waiting_idx--;
	ready_idx++;
	protect=0;
}
void wait_resource(){
	working_struct->sleep_time=-1;
	working_struct->status=WAITING;
	if(working_struct->next!=NULL){
		working_struct->previous->next=working_struct->next;
		working_struct->next->previous=working_struct->previous;
	}
	else{
		ready_end=ready_end->previous;
		ready_end->next=NULL;
	}
	resource_end->next=working_struct;
	working_struct->next=NULL;
	working_struct->previous=resource_end;
	resource_end=resource_end->next;
	resource_idx++;
	ready_idx--;
	int flag=0;
	if(flag==0){
		flag=1;
		task_scheduler();
	}
}
void task_check_resource(){
	task_struct* temp=waiting_resource;
	for(int i=1;i<=resource_idx;i++){
		temp=temp->next;
		if(check_resource(temp->resource_count, temp->resources, temp->resource_check)){
			resource_idx--;
			if(temp->next!=NULL){
				temp->previous->next=temp->next;
				temp->next->previous=temp->previous;
			}
			else{
				resource_end=resource_end->previous;
				temp->previous->next=NULL;
			}
			ready_end->next=temp;
			temp->next=NULL;
			temp->previous=ready_end;
			ready_end=ready_end->next;
			temp->status=READY;
			ready_idx++;
		}
		else{
			continue;
		}
		if(temp->TID==ready_end->TID)
			break;
	}
}
void task_sleep(int ms)
{
	protect=1;
	printf("Task %s goes to sleep.\n",working_struct->task_name);
	working_struct->status=WAITING;
	working_struct->sleep_time=ms;
	if(working_struct->next!=NULL){
		working_struct->previous->next=working_struct->next;
		working_struct->next->previous=working_struct->previous;
	}
	else{
		ready_end=working_struct->previous;
		working_struct->previous->next=NULL;
	}
	waiting_end->next=working_struct;
	working_struct->previous=waiting_end;
	waiting_end=waiting_end->next;
	working_struct->next=NULL;
	waiting_idx++;
	ready_idx--;
	protect=0;
	int flag=0;
	getcontext(&working_struct->task);
	if(flag==0){
		flag=1;
		task_scheduler();
	}
}

void task_exit(){
	char temp[1000]={};
	protect=1;
	if(working_struct->next!=NULL){
		working_struct->previous->next=working_struct->next;
		working_struct->next->previous=working_struct->previous;
	}
	else{
		ready_end=working_struct->previous;
		working_struct->previous->next=NULL;
	}
	terminated_end->next=working_struct;
	working_struct->previous=terminated_end;
	terminated_end=terminated_end->next;
	terminated_end->status=TERMINATED;
	ready_idx--;
	sprintf(temp,"Task %s has terminated.\n",working_struct->task_name);
	fputs(temp,stdout);
	protect=0;
	setcontext(&main_task);
}
