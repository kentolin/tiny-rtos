/**
 * startup.c - Startup code for ARM Cortex-M4
 * 
 * This file contains:
 * - Vector table
 * - Reset handler
 * - Default exception handlers
 */

#include <stdint.h>

/* Defined by linker script */
extern uint32_t _estack;      // End of stack
extern uint32_t _sdata;       // Start of .data section in RAM
extern uint32_t _edata;       // End of .data section in RAM
extern uint32_t _sidata;      // Start of .data section in Flash
extern uint32_t _sbss;        // Start of .bss section
extern uint32_t _ebss;        // End of .bss section

/* Main function */
extern int main(void);

/* Exception handlers */
extern void SysTick_Handler(void);
extern void PendSV_Handler(void);

/* Default handlers */
void Default_Handler(void);
void Reset_Handler(void);

/* Weak aliases for exception handlers */
void NMI_Handler(void)          __attribute__((weak, alias("Default_Handler")));
void HardFault_Handler(void)    __attribute__((weak, alias("Default_Handler")));
void MemManage_Handler(void)    __attribute__((weak, alias("Default_Handler")));
void BusFault_Handler(void)     __attribute__((weak, alias("Default_Handler")));
void UsageFault_Handler(void)   __attribute__((weak, alias("Default_Handler")));
void SVC_Handler(void)          __attribute__((weak, alias("Default_Handler")));
void DebugMon_Handler(void)     __attribute__((weak, alias("Default_Handler")));

/**
 * Vector table
 * Must be placed at address 0x00000000 (or remapped address)
 */
__attribute__((section(".isr_vector")))
void (* const vector_table[])(void) = {
    (void (*)(void))(&_estack),     // Initial Stack Pointer
    Reset_Handler,                   // Reset Handler
    NMI_Handler,                     // NMI Handler
    HardFault_Handler,               // Hard Fault Handler
    MemManage_Handler,               // MPU Fault Handler
    BusFault_Handler,                // Bus Fault Handler
    UsageFault_Handler,              // Usage Fault Handler
    0,                               // Reserved
    0,                               // Reserved
    0,                               // Reserved
    0,                               // Reserved
    SVC_Handler,                     // SVCall Handler
    DebugMon_Handler,                // Debug Monitor Handler
    0,                               // Reserved
    PendSV_Handler,                  // PendSV Handler
    SysTick_Handler,                 // SysTick Handler
    
    /* External Interrupts (STM32F4 specific - 82 interrupts) */
    Default_Handler,                 // IRQ0
    Default_Handler,                 // IRQ1
    Default_Handler,                 // IRQ2
    Default_Handler,                 // IRQ3
    Default_Handler,                 // IRQ4
    Default_Handler,                 // IRQ5
    Default_Handler,                 // IRQ6
    Default_Handler,                 // IRQ7
    Default_Handler,                 // IRQ8
    Default_Handler,                 // IRQ9
    Default_Handler,                 // IRQ10
    /* ... More IRQ handlers would go here ... */
};

/**
 * Reset Handler
 * This is the first code that runs after reset
 */
void Reset_Handler(void) {
    uint32_t *src, *dst;
    
    /* Copy .data section from Flash to RAM */
    src = &_sidata;
    dst = &_sdata;
    while (dst < &_edata) {
        *dst++ = *src++;
    }
    
    /* Zero-initialize .bss section */
    dst = &_sbss;
    while (dst < &_ebss) {
        *dst++ = 0;
    }
    
    /* Call main() */
    main();
    
    /* If main returns, loop forever */
    while (1);
}

/**
 * Default exception handler
 */
void Default_Handler(void) {
    /* Hang if unexpected exception occurs */
    while (1);
}
