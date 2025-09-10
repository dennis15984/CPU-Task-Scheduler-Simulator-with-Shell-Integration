#include "../include/resource.h"
#include "../include/task.h"
#include <stdio.h>

int resource_flag[8]={1,1,1,1,1,1,1,1};
void get_resources(int count, int *resources)
{
	working_struct->resource_count=count;
	for(int i=0;i<count;i++){
		working_struct->resources[resources[i]]=1;
	}
	if(check_resource(count,working_struct->resources,working_struct->resource_check)){
		working_struct->resource_flag=1;
		for(int i=0;i<count;i++){
			resource_flag[resources[i]]--;
			working_struct->resource_check[resources[i]]=1;
			printf("Task %s gets resource %d.\n",working_struct->task_name,resources[i]);
		}
	}
	else{
		wait_resource();
	}
}
void release_resources(int count, int *resources)
{
	working_struct->resource_flag=0;
	for(int i=0;i<count;i++){
		resource_flag[resources[i]]++;
	}
	task_check_resource();
}
int check_resource(int count, int *resources, int* resource_check){
	int check=0;
	for(int i=0;i<8;i++){
		if(resources[i]==1 && resource_flag[i]==1){
			check++;
		}
	}
	if(check==count) return 1;
	else return 0;
}
