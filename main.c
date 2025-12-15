/**
 * main.c - Demo Application
 * 
 * This demo creates 3 tasks with different priorities that "blink" LEDs
 * at different rates. Perfect for testing our RTOS!
 */

#include "kernel.h"

/* GPIO Registers for LED control (GPIOD for STM32F4 Discovery board) */
#define GPIOD_BASE          0x40020C00
#define RCC_AHB1ENR         (*(volatile uint32_t *)0x40023830)  // Clock enable

/* Simple GPIO macros for LEDs (bits 12-15 on GPIOD) */
#define LED_GREEN           (1 << 12)
#define LED_ORANGE          (1 << 13)
#define LED_RED             (1 << 14)
#define LED_BLUE            (1 << 15)

/* GPIO registers */
typedef struct {
    volatile uint32_t MODER;      // Mode register
    volatile uint32_t OTYPER;     // Output type register
    volatile uint32_t OSPEEDR;    // Speed register
    volatile uint32_t PUPDR;      // Pull-up/pull-down register
    volatile uint32_t IDR;        // Input data register
    volatile uint32_t ODR;        // Output data register
    volatile uint32_t BSRR;       // Bit set/reset register
    volatile uint32_t LCKR;       // Lock register
    volatile uint32_t AFR[2];     // Alternate function registers
} GPIO_TypeDef;

#define GPIOD ((GPIO_TypeDef *)GPIOD_BASE)

/* Simple UART for debugging (optional) */
#define USART2_BASE         0x40004400
#define USART2_DR           (*(volatile uint32_t *)(USART2_BASE + 0x04))
#define USART2_SR           (*(volatile uint32_t *)(USART2_BASE + 0x00))
#define USART_SR_TXE        (1 << 7)

/* Task counters for demonstration */
static volatile uint32_t task1_counter = 0;
static volatile uint32_t task2_counter = 0;
static volatile uint32_t task3_counter = 0;

/**
 * Simple delay function (busy wait - only for initialization)
 */
static void simple_delay(uint32_t count) {
    for (volatile uint32_t i = 0; i < count; i++);
}

/**
 * Initialize GPIO for LEDs
 */
static void gpio_init(void) {
    /* Enable GPIOD clock */
    RCC_AHB1ENR |= (1 << 3);  // GPIODEN
    
    /* Configure PD12-PD15 as output */
    GPIOD->MODER &= ~0xFF000000;  // Clear mode bits
    GPIOD->MODER |= 0x55000000;   // Set as output (01)
    
    /* Set output type to push-pull */
    GPIOD->OTYPER &= ~(LED_GREEN | LED_ORANGE | LED_RED | LED_BLUE);
    
    /* Set speed to medium */
    GPIOD->OSPEEDR &= ~0xFF000000;
    GPIOD->OSPEEDR |= 0x55000000;
    
    /* No pull-up/pull-down */
    GPIOD->PUPDR &= ~0xFF000000;
    
    /* Turn off all LEDs initially */
    GPIOD->ODR &= ~(LED_GREEN | LED_ORANGE | LED_RED | LED_BLUE);
}

/**
 * Turn LED on
 */
static void led_on(uint32_t led) {
    GPIOD->BSRR = led;  // Set bit
}

/**
 * Turn LED off
 */
static void led_off(uint32_t led) {
    GPIOD->BSRR = (led << 16);  // Reset bit
}

/**
 * Toggle LED
 */
static void led_toggle(uint32_t led) {
    GPIOD->ODR ^= led;
}

/**
 * Simple printf for debugging (outputs to UART)
 */
void print_string(const char *str) {
    while (*str) {
        /* Wait for transmit buffer empty */
        while (!(USART2_SR & USART_SR_TXE));
        USART2_DR = *str++;
    }
}

/**
 * Task 1: High priority - Blink green LED fast (200ms)
 */
void task1_function(void *param) {
    (void)param;  // Unused
    
    while (1) {
        led_toggle(LED_GREEN);
        task1_counter++;
        task_delay(200);  // 200ms delay
    }
}

/**
 * Task 2: Medium priority - Blink orange LED medium (500ms)
 */
void task2_function(void *param) {
    (void)param;  // Unused
    
    while (1) {
        led_toggle(LED_ORANGE);
        task2_counter++;
        task_delay(500);  // 500ms delay
    }
}

/**
 * Task 3: Low priority - Blink red LED slow (1000ms)
 */
void task3_function(void *param) {
    (void)param;  // Unused
    
    while (1) {
        led_toggle(LED_RED);
        task3_counter++;
        task_delay(1000);  // 1000ms delay
    }
}

/**
 * Task 4: Monitor task - Blink blue LED and print status
 */
void task4_function(void *param) {
    (void)param;  // Unused
    
    uint32_t last_tick = 0;
    
    while (1) {
        led_toggle(LED_BLUE);
        
        uint32_t current_tick = get_tick_count();
        
        /* Print status every second */
        if (current_tick - last_tick >= 1000) {
            /* Simple status output */
            print_string("RTOS Running - Tick: ");
            // Note: Would need sprintf for proper formatting
            print_string("\r\n");
            
            last_tick = current_tick;
        }
        
        task_delay(250);  // 250ms delay
    }
}

/**
 * Main function
 */
int main(void) {
    /* Initialize GPIO for LEDs */
    gpio_init();
    
    /* Flash all LEDs as startup indicator */
    GPIOD->ODR |= (LED_GREEN | LED_ORANGE | LED_RED | LED_BLUE);
    simple_delay(1000000);
    GPIOD->ODR &= ~(LED_GREEN | LED_ORANGE | LED_RED | LED_BLUE);
    simple_delay(500000);
    
    /* Initialize kernel */
    kernel_init();
    
    /* Create tasks with different priorities */
    task_create(task1_function, NULL, 1, "task1_fast");    // Priority 1 (high)
    task_create(task2_function, NULL, 2, "task2_medium");  // Priority 2 (medium)
    task_create(task3_function, NULL, 3, "task3_slow");    // Priority 3 (low)
    task_create(task4_function, NULL, 4, "task4_monitor"); // Priority 4 (lowest app task)
    
    /* Start the kernel - this never returns */
    kernel_start();
    
    /* Should never reach here */
    while (1);
    
    return 0;
}

/**
 * Default exception handlers
 */
void HardFault_Handler(void) {
    /* Turn on red LED to indicate fault */
    GPIOD->ODR |= LED_RED;
    while (1);
}

void NMI_Handler(void) {
    while (1);
}

void MemManage_Handler(void) {
    while (1);
}

void BusFault_Handler(void) {
    while (1);
}

void UsageFault_Handler(void) {
    while (1);
}
