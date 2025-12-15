/**
 * kernel.h - Minimal RTOS API Definitions
 * 
 * This header defines the core data structures and API for our minimal RTOS.
 * Target: ARM Cortex-M4
 */

#ifndef KERNEL_H
#define KERNEL_H

#include <stdint.h>
#include <stddef.h>

/* Configuration */
#define MAX_TASKS           8       // Maximum number of tasks
#define STACK_SIZE          512     // Stack size per task (in words, 2KB)
#define SYSTICK_FREQ_HZ     1000    // System tick frequency (1ms)

/* Task States */
typedef enum {
    TASK_STATE_READY = 0,
    TASK_STATE_RUNNING,
    TASK_STATE_BLOCKED,
    TASK_STATE_SUSPENDED
} task_state_t;

/* Task Control Block (TCB) */
typedef struct {
    uint32_t *stack_ptr;            // Current stack pointer
    uint32_t stack[STACK_SIZE];     // Task stack
    void (*task_function)(void *);   // Task entry point
    void *task_param;                // Task parameter
    uint8_t priority;                // Task priority (0 = highest)
    task_state_t state;              // Current task state
    uint32_t delay_ticks;            // Delay counter for sleep
    char name[16];                   // Task name for debugging
} tcb_t;

/* Kernel API Functions */

/**
 * Initialize the kernel
 * Must be called before any other kernel functions
 */
void kernel_init(void);

/**
 * Create a new task
 * @param task_function: Function to execute
 * @param param: Parameter passed to task function
 * @param priority: Task priority (0 = highest)
 * @param name: Task name for debugging
 * @return: 0 on success, -1 on error
 */
int task_create(void (*task_function)(void *), void *param, uint8_t priority, const char *name);

/**
 * Start the kernel scheduler
 * This function never returns
 */
void kernel_start(void) __attribute__((noreturn));

/**
 * Task delay in milliseconds
 * @param ms: Delay time in milliseconds
 */
void task_delay(uint32_t ms);

/**
 * Yield CPU to next ready task
 */
void task_yield(void);

/**
 * Get current system tick count
 * @return: Current tick count
 */
uint32_t get_tick_count(void);

/* Port-specific functions (implemented in port.c) */
void port_init(void);
void port_start_first_task(void) __attribute__((noreturn));
void context_switch(void);
void SysTick_Handler(void);
void PendSV_Handler(void);

/* Internal kernel functions (exposed for port layer) */
extern tcb_t *current_task;
extern tcb_t *next_task;
void schedule(void);

#endif /* KERNEL_H */
