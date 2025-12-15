/**
 * port.c - ARM Cortex-M4 Port Implementation
 * 
 * This file contains all hardware-specific code for ARM Cortex-M4:
 * - SysTick timer configuration
 * - Context switching via PendSV
 * - First task startup
 */

#include "kernel.h"

/* ARM Cortex-M4 System Control Block (SCB) registers */
#define SCB_BASE            0xE000ED00
#define ICSR                (*(volatile uint32_t *)(SCB_BASE + 0x04))  // Interrupt Control and State Register
#define SHPR3               (*(volatile uint32_t *)(SCB_BASE + 0x20))  // System Handler Priority Register 3

/* SysTick registers */
#define SYSTICK_BASE        0xE000E010
#define SYST_CSR            (*(volatile uint32_t *)(SYSTICK_BASE + 0x00))  // Control and Status
#define SYST_RVR            (*(volatile uint32_t *)(SYSTICK_BASE + 0x04))  // Reload Value
#define SYST_CVR            (*(volatile uint32_t *)(SYSTICK_BASE + 0x08))  // Current Value

/* SysTick CSR bits */
#define SYSTICK_ENABLE      (1 << 0)
#define SYSTICK_TICKINT     (1 << 1)
#define SYSTICK_CLKSOURCE   (1 << 2)

/* PendSV trigger bit in ICSR */
#define PENDSV_SET          (1 << 28)

/* System clock frequency (configured for STM32F4 at 16 MHz by default) */
#define CPU_CLOCK_HZ        16000000

/**
 * Initialize port-specific hardware
 */
void port_init(void) {
    /* Set PendSV to lowest priority (0xFF) */
    SHPR3 |= 0xFF000000;
    
    /* Configure SysTick for 1ms interrupts */
    uint32_t reload_value = (CPU_CLOCK_HZ / SYSTICK_FREQ_HZ) - 1;
    SYST_RVR = reload_value;
    SYST_CVR = 0;  // Clear current value
    
    /* Enable SysTick with interrupts, use processor clock */
    SYST_CSR = SYSTICK_ENABLE | SYSTICK_TICKINT | SYSTICK_CLKSOURCE;
}

/**
 * Trigger a context switch by setting PendSV
 */
void context_switch(void) {
    /* Set PendSV pending bit */
    ICSR = PENDSV_SET;
}

/**
 * Start the first task
 * This function sets up the processor to run the first task
 */
void port_start_first_task(void) {
    /* Load stack pointer from current task */
    __asm volatile(
        "   ldr r0, =current_task   \n"  // Load address of current_task
        "   ldr r1, [r0]             \n"  // Load current_task pointer
        "   ldr r0, [r1]             \n"  // Load stack pointer from TCB
        
        /* Restore registers R4-R11 from stack */
        "   ldmia r0!, {r4-r11}      \n"  // Pop R4-R11
        
        /* Update stack pointer */
        "   msr psp, r0              \n"  // Set Process Stack Pointer
        
        /* Use PSP, unprivileged mode */
        "   movs r0, #2              \n"
        "   msr CONTROL, r0          \n"
        "   isb                      \n"  // Instruction Synchronization Barrier
        
        /* Pop remaining registers (R0-R3, R12, LR, PC, xPSR) - done by hardware */
        "   mov lr, #0xFFFFFFFD      \n"  // Exception return code (thread mode, PSP)
        "   bx lr                    \n"  // Branch - hardware restores remaining registers
    );
}

/**
 * PendSV_Handler - Context switch handler
 * 
 * This is the heart of the RTOS - saves current task context and loads next task
 * Called when PendSV exception is triggered
 */
__attribute__((naked)) void PendSV_Handler(void) {
    /* 
     * Naked function - no compiler prologue/epilogue
     * We handle everything manually
     */
    
    __asm volatile(
        /* Disable interrupts */
        "   cpsid i                  \n"
        
        /* Save current task context */
        "   mrs r0, psp              \n"  // Get Process Stack Pointer
        "   isb                      \n"
        
        /* Save R4-R11 (R0-R3, R12, LR, PC, xPSR already saved by hardware) */
        "   stmdb r0!, {r4-r11}      \n"  // Push R4-R11 onto stack
        
        /* Save stack pointer to current task TCB */
        "   ldr r1, =current_task    \n"  // Load address of current_task
        "   ldr r1, [r1]             \n"  // Load current_task pointer
        "   str r0, [r1]             \n"  // Save stack pointer to TCB
        
        /* Load next task context */
        "   ldr r0, =next_task       \n"  // Load address of next_task
        "   ldr r2, [r0]             \n"  // Load next_task pointer
        
        /* Update current_task = next_task */
        "   ldr r1, =current_task    \n"
        "   str r2, [r1]             \n"
        
        /* Load stack pointer from next task */
        "   ldr r0, [r2]             \n"  // Load stack pointer from next TCB
        
        /* Restore R4-R11 */
        "   ldmia r0!, {r4-r11}      \n"  // Pop R4-R11
        
        /* Update PSP */
        "   msr psp, r0              \n"
        "   isb                      \n"
        
        /* Enable interrupts */
        "   cpsie i                  \n"
        
        /* Return (hardware restores R0-R3, R12, LR, PC, xPSR) */
        "   bx lr                    \n"
    );
}
