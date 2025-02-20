#include "isr_process.h"
#include "task.h"
#include "status.h"
#include "config.h"
#include "process.h"
#include "myos_string.h"

void *isr80h_command0_exit(struct interrupt_frame *frame)
{
    struct process *process = task_get_current()->process;
    process_terminate(process);
    task_next();
    return 0;
}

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

void *isr80h_command7_invoke_system_cmd(struct interrupt_frame *frame)
{
    command_arg_t *args = task_virt_to_phys_addr(task_get_current(), \
            task_get_stack_item(task_get_current(), 0));
    if (!args || (strlen(args[0].arg) == 0))
        return 0;
    command_arg_t *root_cmd_arg = &args[0];
    const char *pgm_name = root_cmd_arg->arg;
    char path[MYOS_MAX_PATH] = {0};
    strcpy(path, "0:/");
    strcpy(path+3, pgm_name);
    
    struct process *process = 0;
    int res = process_load_switch(path, &process);
    if (res < 0)
        return 0;

    process_inject_args(process, root_cmd_arg);
    if (res < 0)
        return 0;
    task_switch(process->task);
    task_return(&process->task->registers);

    return 0;

}

void *isr80h_command8_get_program_args(struct interrupt_frame *frame)
{
    struct process *process = task_get_current()->process;
    process_args_t *args = task_virt_to_phys_addr(task_get_current(), \
        task_get_stack_item(task_get_current(), 0));

    process_get_args(process, &args->argc, &args->argv);
    return 0;
}