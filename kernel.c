/**
 * kernel.c - Core RTOS Implementation
 * 
 * This file implements the task scheduler, task management, and timing functions.
 */

#include "kernel.h"
#include <string.h>

/* Task Control Blocks array */
static tcb_t tasks[MAX_TASKS];
static uint8_t task_count = 0;

/* Current and next task pointers */
tcb_t *current_task = NULL;
tcb_t *next_task = NULL;

/* System tick counter */
static volatile uint32_t system_ticks = 0;

/* Idle task - runs when no other task is ready */
static void idle_task(void *param);

/**
 * Initialize the kernel
 */
void kernel_init(void) {
    task_count = 0;
    current_task = NULL;
    next_task = NULL;
    system_ticks = 0;
    
    /* Clear all TCBs */
    memset(tasks, 0, sizeof(tasks));
    
    /* Initialize port-specific hardware */
    port_init();
    
    /* Create idle task (lowest priority) */
    task_create(idle_task, NULL, 255, "idle");
}

/**
 * Create a new task
 */
int task_create(void (*task_function)(void *), void *param, uint8_t priority, const char *name) {
    if (task_count >= MAX_TASKS) {
        return -1;  // No space for more tasks
    }
    
    tcb_t *task = &tasks[task_count];
    
    /* Initialize TCB */
    task->task_function = task_function;
    task->task_param = param;
    task->priority = priority;
    task->state = TASK_STATE_READY;
    task->delay_ticks = 0;
    strncpy(task->name, name, sizeof(task->name) - 1);
    task->name[sizeof(task->name) - 1] = '\0';
    
    /* Initialize stack for this task
     * ARM Cortex-M stack frame (created by hardware on exception entry):
     * 
     * Higher memory addresses
     * +------------------+
     * |      xPSR        |  <- Initial PSR (Thumb bit set)
     * +------------------+
     * |       PC         |  <- Task entry point
     * +------------------+
     * |       LR         |  <- Return address (0xFFFFFFFD for thread mode)
     * +------------------+
     * |       R12        |
     * +------------------+
     * |       R3         |
     * +------------------+
     * |       R2         |
     * +------------------+
     * |       R1         |
     * +------------------+
     * |       R0         |  <- Parameter
     * +------------------+
     * |       R11        |  <- Software saved registers
     * +------------------+
     * |       R10        |
     * +------------------+
     * |       R9         |
     * +------------------+
     * |       R8         |
     * +------------------+
     * |       R7         |
     * +------------------+
     * |       R6         |
     * +------------------+
     * |       R5         |
     * +------------------+
     * |       R4         |
     * +------------------+  <- Stack pointer points here
     * Lower memory addresses
     */
    
    uint32_t *stack_top = &task->stack[STACK_SIZE - 1];
    
    /* Hardware-saved registers (stacked by CPU on interrupt) */
    *(stack_top) = 0x01000000;                    // xPSR (Thumb bit set)
    *(--stack_top) = (uint32_t)task_function;      // PC (task entry point)
    *(--stack_top) = 0xFFFFFFFD;                   // LR (EXC_RETURN - return to thread mode)
    *(--stack_top) = 0x12121212;                   // R12
    *(--stack_top) = 0x03030303;                   // R3
    *(--stack_top) = 0x02020202;                   // R2
    *(--stack_top) = 0x01010101;                   // R1
    *(--stack_top) = (uint32_t)param;              // R0 (task parameter)
    
    /* Software-saved registers (we save these manually) */
    *(--stack_top) = 0x11111111;                   // R11
    *(--stack_top) = 0x10101010;                   // R10
    *(--stack_top) = 0x09090909;                   // R9
    *(--stack_top) = 0x08080808;                   // R8
    *(--stack_top) = 0x07070707;                   // R7
    *(--stack_top) = 0x06060606;                   // R6
    *(--stack_top) = 0x05050505;                   // R5
    *(--stack_top) = 0x04040404;                   // R4
    
    /* Set stack pointer to current position */
    task->stack_ptr = stack_top;
    
    task_count++;
    return 0;
}

/**
 * Scheduler - Select next task to run
 * Priority-based preemptive scheduling
 */
void schedule(void) {
    tcb_t *highest_priority_task = NULL;
    uint8_t highest_priority = 255;
    
    /* Find highest priority ready task */
    for (int i = 0; i < task_count; i++) {
        if (tasks[i].state == TASK_STATE_READY) {
            if (tasks[i].priority < highest_priority) {
                highest_priority = tasks[i].priority;
                highest_priority_task = &tasks[i];
            }
        }
    }
    
    /* Update task states */
    if (current_task != NULL && current_task->state == TASK_STATE_RUNNING) {
        current_task->state = TASK_STATE_READY;
    }
    
    if (highest_priority_task != NULL) {
        next_task = highest_priority_task;
        next_task->state = TASK_STATE_RUNNING;
    }
}

/**
 * Start the kernel scheduler
 */
void kernel_start(void) {
    /* Schedule first task */
    schedule();
    current_task = next_task;
    
    if (current_task == NULL) {
        /* No tasks to run - hang */
        while(1);
    }
    
    /* Start the first task (port-specific, never returns) */
    port_start_first_task();
}

/**
 * Task delay in milliseconds
 */
void task_delay(uint32_t ms) {
    if (current_task != NULL) {
        current_task->delay_ticks = ms;
        current_task->state = TASK_STATE_BLOCKED;
        task_yield();
    }
}

/**
 * Yield CPU to next task
 */
void task_yield(void) {
    /* Trigger PendSV exception for context switch */
    context_switch();
}

/**
 * Get current tick count
 */
uint32_t get_tick_count(void) {
    return system_ticks;
}

/**
 * SysTick interrupt handler - called every 1ms
 */
void SysTick_Handler(void) {
    system_ticks++;
    
    /* Update delay counters for blocked tasks */
    for (int i = 0; i < task_count; i++) {
        if (tasks[i].state == TASK_STATE_BLOCKED && tasks[i].delay_ticks > 0) {
            tasks[i].delay_ticks--;
            if (tasks[i].delay_ticks == 0) {
                tasks[i].state = TASK_STATE_READY;
            }
        }
    }
    
    /* Trigger context switch if needed */
    schedule();
    if (next_task != current_task) {
        context_switch();
    }
}

/**
 * Idle task - runs when no other task is ready
 */
static void idle_task(void *param) {
    (void)param;  // Unused
    
    while (1) {
        /* Could put CPU to sleep here for power saving */
        __asm volatile("nop");
    }
}
