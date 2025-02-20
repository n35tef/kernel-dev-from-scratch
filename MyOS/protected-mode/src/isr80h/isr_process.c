#include "isr_process.h"
#include "task.h"
#include "status.h"
#include "config.h"
#include "process.h"
#include "myos_string.h"

void *isr80h_command6_process_load_start(struct interrupt_frame *frame)
{
    void *filename_user_ptr = task_get_stack_item(task_get_current(), 0);
    char filename[MYOS_MAX_PATH];
    int res = copy_string_from_task(task_get_current(), filename_user_ptr, \
            filename, sizeof(filename));
    if (res < 0)
        goto err;

    char path[MYOS_MAX_PATH];
    strcpy(path, "0:/");
    strcpy(path+3, filename);

    struct process *process = 0;
    res = process_load_switch(path, &process);
    if (res < 0)
        goto err;
    task_switch(process->task);
    task_return(&process->task->registers);
err:
    return 0;
}