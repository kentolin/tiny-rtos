# Minimal RTOS - Visual Architecture

## System Overview Diagram

```
┌─────────────────────────────────────────────────────────────────┐
│                      APPLICATION LAYER                          │
│  ┌──────────────┐  ┌──────────────┐  ┌──────────────┐         │
│  │   Task 1     │  │   Task 2     │  │   Task 3     │  ...    │
│  │ (Priority 1) │  │ (Priority 2) │  │ (Priority 3) │         │
│  │              │  │              │  │              │         │
│  │ while(1) {   │  │ while(1) {   │  │ while(1) {   │         │
│  │   work();    │  │   work();    │  │   work();    │         │
│  │   delay();   │  │   delay();   │  │   delay();   │         │
│  │ }            │  │ }            │  │ }            │         │
│  └──────────────┘  └──────────────┘  └──────────────┘         │
└───────────────┬─────────────────────────────────────────────────┘
                │
                │ System Calls (API)
                │
┌───────────────▼─────────────────────────────────────────────────┐
│                      KERNEL LAYER                               │
│                                                                 │
│  ┌──────────────────────────────────────────────────────────┐ │
│  │              TASK CONTROL BLOCKS (TCBs)                   │ │
│  │  ┌────────┐  ┌────────┐  ┌────────┐  ┌────────┐         │ │
│  │  │ TCB[0] │  │ TCB[1] │  │ TCB[2] │  │ TCB[3] │  ...    │ │
│  │  │        │  │        │  │        │  │        │         │ │
│  │  │ Stack* │  │ Stack* │  │ Stack* │  │ Stack* │         │ │
│  │  │ State  │  │ State  │  │ State  │  │ State  │         │ │
│  │  │ Prio=1 │  │ Prio=2 │  │ Prio=3 │  │ Prio=4 │         │ │
│  │  └────────┘  └────────┘  └────────┘  └────────┘         │ │
│  └──────────────────────────────────────────────────────────┘ │
│                            │                                   │
│                            ▼                                   │
│  ┌──────────────────────────────────────────────────────────┐ │
│  │                    SCHEDULER                              │ │
│  │                                                           │ │
│  │  schedule() {                                            │ │
│  │    Find highest priority READY task                      │ │
│  │    Set as next_task                                      │ │
│  │    Trigger context switch                                │ │
│  │  }                                                        │ │
│  └──────────────────────────────────────────────────────────┘ │
│                            │                                   │
└────────────────────────────┼───────────────────────────────────┘
                             │
                             │ Context Switch Request
                             │
┌────────────────────────────▼───────────────────────────────────┐
│                      PORT LAYER (ARM Cortex-M4)                │
│                                                                 │
│  ┌──────────────────────────────────────────────────────────┐ │
│  │              CONTEXT SWITCHING                            │ │
│  │                                                           │ │
│  │  PendSV_Handler:                                         │ │
│  │    1. Save R4-R11 of current task                        │ │
│  │    2. Save stack pointer to TCB                          │ │
│  │    3. Load stack pointer from next TCB                   │ │
│  │    4. Restore R4-R11 of next task                        │ │
│  │    5. Return (hardware restores R0-R3,R12,LR,PC,PSR)    │ │
│  └──────────────────────────────────────────────────────────┘ │
│                            │                                   │
│  ┌────────────────────────▼─────────────────────────────────┐ │
│  │              SYSTEM TICK HANDLER                          │ │
│  │                                                           │ │
│  │  SysTick_Handler:                                        │ │
│  │    1. Increment system_ticks                             │ │
│  │    2. Decrement delay_ticks for blocked tasks            │ │
│  │    3. Wake up tasks (delay_ticks == 0)                   │ │
│  │    4. Call schedule()                                     │ │
│  │    5. Trigger context switch if needed                   │ │
│  └──────────────────────────────────────────────────────────┘ │
└─────────────────────────────┬───────────────────────────────────┘
                              │
                              │ Hardware Interrupts
                              │
┌─────────────────────────────▼───────────────────────────────────┐
│                      HARDWARE LAYER                             │
│                                                                 │
│  ┌──────────────┐  ┌──────────────┐  ┌──────────────┐         │
│  │   SysTick    │  │   PendSV     │  │   NVIC       │         │
│  │   Timer      │  │   Exception  │  │   Controller │         │
│  │   (1ms)      │  │   (Context)  │  │              │         │
│  └──────────────┘  └──────────────┘  └──────────────┘         │
│                                                                 │
│  ┌──────────────┐  ┌──────────────┐  ┌──────────────┐         │
│  │   Flash      │  │     SRAM     │  │    GPIO      │         │
│  │   1MB        │  │    128KB     │  │    (LEDs)    │         │
│  └──────────────┘  │              │  └──────────────┘         │
│                    │  Task Stacks │                            │
│  ARM Cortex-M4     │  Kernel Data │                            │
│  @ 16 MHz          └──────────────┘                            │
└─────────────────────────────────────────────────────────────────┘
```

## Task Execution Flow

```
  Time →
  
Task 1 ████████         ████████         ████████
(Pri 1)        └───────┘        └───────┘        └───────
                  delay             delay             delay

Task 2 ════════════════════════         ════════════════════════
(Pri 2)                        └───────┘                        
                                  delay

Task 3 ▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓         ▓▓▓▓▓▓▓▓
(Pri 3)                                              └───────────
                                                         delay

Idle   ░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░
(Pri 255)  (runs whenever all other tasks are blocked)

Legend:
  ████ = Running
  ───  = Blocked (delay)
  ░░░░ = Idle
```

## Task State Machine

```
                    ┌─────────────┐
                    │   READY     │◄────┐
                    │             │     │
                    └──────┬──────┘     │
                           │            │
              Scheduler    │            │  Delay expires
              selects      │            │  or task_yield()
                           │            │
                    ┌──────▼──────┐     │
                    │  RUNNING    │     │
                    │             │     │
                    └──────┬──────┘     │
                           │            │
              task_delay() │            │
              or preempted │            │
                           │            │
                    ┌──────▼──────┐     │
                    │  BLOCKED    │─────┘
                    │             │
                    └─────────────┘
```

## Stack Layout During Context Switch

```
High Memory (0x20020000)
┌─────────────────────┐  ← Initial Stack Top
│                     │
│   Unused Stack      │
│                     │
├─────────────────────┤  ← Current SP (after context save)
│  xPSR               │  ← Hardware-saved
│  PC (Return Addr)   │     registers
│  LR                 │     (on exception entry)
│  R12                │
│  R3                 │
│  R2                 │
│  R1                 │
│  R0                 │
├─────────────────────┤
│  R11                │  ← Software-saved
│  R10                │     registers
│  R9                 │     (by PendSV handler)
│  R8                 │
│  R7                 │
│  R6                 │
│  R5                 │
│  R4                 │
├─────────────────────┤  ← stack_ptr in TCB points here
│                     │
│   Used Stack        │
│                     │
└─────────────────────┘
Low Memory (0x20000000)

Note: Stack grows downward (from high to low addresses)
```

## Memory Map

```
0x0000 0000  ┌─────────────────┐
             │                 │
             │   (Reserved)    │
             │                 │
0x0800 0000  ├─────────────────┤  ← Flash Start
             │  Vector Table   │  (Interrupt vectors)
             ├─────────────────┤
             │                 │
             │   .text         │  (Code)
             │   (Kernel +     │
             │    User tasks)  │
             │                 │
             ├─────────────────┤
             │   .rodata       │  (Constants)
             ├─────────────────┤
             │                 │
             │   (Unused)      │
             │                 │
0x080F FFFF  └─────────────────┘  ← Flash End (1MB)

0x2000 0000  ┌─────────────────┐  ← RAM Start
             │   .data          │  (Initialized variables)
             ├─────────────────┤
             │   .bss           │  (Uninitialized variables)
             ├─────────────────┤
             │  Kernel Data     │  (TCBs, scheduler state)
             ├─────────────────┤
             │  Task 0 Stack    │  (2KB)
             ├─────────────────┤
             │  Task 1 Stack    │  (2KB)
             ├─────────────────┤
             │  Task 2 Stack    │  (2KB)
             ├─────────────────┤
             │  Task 3 Stack    │  (2KB)
             ├─────────────────┤
             │  ...             │
             ├─────────────────┤
             │  Main Stack      │  (MSP - used before scheduler starts)
0x2001 FFFF  └─────────────────┘  ← RAM End (128KB) / Stack Top
```

## Interrupt Priority Levels

```
Priority Level      Interrupt         Purpose
──────────────────────────────────────────────────────────
    Highest
       ↑            Reset             System reset
       │            NMI               Non-maskable interrupt
       │            HardFault         Critical errors
       │            MemManage          Memory faults
       │            BusFault           Bus errors
       │            UsageFault         Usage errors
       │
       │            SysTick            Time management (every 1ms)
       │              ↓
       │            [Other IRQs]       External peripherals
       │              ↓
       │            PendSV             Context switching
    Lowest          (0xFF)             (Lowest priority)

Note: PendSV is lowest so it doesn't interrupt critical code
```

## File Dependencies

```
main.c
  │
  ├── includes → kernel.h
  │               │
  │               └── defines: tcb_t, API functions
  │
  └── calls → kernel_init()
              task_create()
              kernel_start()
              task_delay()

kernel.c
  │
  ├── includes → kernel.h
  │
  └── calls → port_init()
              port_start_first_task()
              context_switch()

port.c
  │
  ├── includes → kernel.h
  │
  ├── implements → PendSV_Handler()
  │                SysTick_Handler()
  │                port_init()
  │                port_start_first_task()
  │                context_switch()
  │
  └── accesses → current_task (extern)
                 next_task (extern)
                 schedule() (extern)

startup.c
  │
  ├── defines → Reset_Handler()
  │             vector_table[]
  │
  └── calls → main()
```

## Build Process Flow

```
Source Files                  Compiler                   Output
────────────────────────────────────────────────────────────────

main.c          ─┐
kernel.c         ├──► arm-none-eabi-gcc ──► .o files
port.c           │          │
startup.c       ─┘          │
                            │
kernel.h (included)         │
                            ▼
stm32f4.ld ──────────► Linker ──────────► minimal_rtos.elf
                    (arm-none-eabi-gcc)
                            │
                    ┌───────┴───────┐
                    │               │
                    ▼               ▼
             .bin file         .hex file
          (raw binary)    (Intel HEX format)
                    │               │
                    └───────┬───────┘
                            │
                            ▼
                    Load into Renode
                            │
                            ▼
                    Simulation Running!
```

## Renode Simulation Flow

```
User runs:
  renode run_rtos.resc
         │
         ▼
┌────────────────────┐
│  Load Platform     │  Read stm32f4.repl
│  Description       │  Configure memory, peripherals
└─────────┬──────────┘
          │
          ▼
┌────────────────────┐
│  Load ELF Binary   │  Load minimal_rtos.elf
│                    │  Place in Flash @ 0x08000000
└─────────┬──────────┘
          │
          ▼
┌────────────────────┐
│  Open Analyzers    │  LED windows, UART terminal
└─────────┬──────────┘
          │
          ▼
┌────────────────────┐
│  Start Simulation  │  CPU begins executing
│                    │  from Reset_Handler
└─────────┬──────────┘
          │
          ▼
   LEDs start blinking!
```

---

**This diagram shows the complete architecture from hardware to application!**

Use this as a reference when reading the code or debugging issues.
