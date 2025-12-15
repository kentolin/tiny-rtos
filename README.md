# Minimal RTOS - Educational Real-Time Operating System

A minimal, educational RTOS for ARM Cortex-M4 processors, designed for learning and testing in Renode simulator.

## 📋 Features

- ✅ Preemptive priority-based scheduler
- ✅ Up to 8 concurrent tasks
- ✅ Task delay and yield functions
- ✅ System tick (1ms resolution)
- ✅ ARM Cortex-M4 port with full context switching
- ✅ 4 demo tasks blinking LEDs at different rates
- ✅ ~2KB code size (tiny RTOS!)

## 🏗️ Architecture

```
Application Layer (main.c)
    ↓
Kernel API (kernel.h)
    ↓
Scheduler & Task Management (kernel.c)
    ↓
Hardware Abstraction Layer (port.c)
    ↓
ARM Cortex-M4 Hardware
```

## 📁 Project Structure

```
minimal_rtos/
├── include/
│   └── kernel.h          # API definitions
├── src/
│   ├── kernel.c          # Scheduler implementation
│   ├── port.c            # ARM Cortex-M4 port
│   └── main.c            # Demo application
├── startup/
│   ├── startup.c         # Vector table and reset handler
│   └── stm32f4.ld        # Linker script
├── Makefile              # Build configuration
├── stm32f4.repl          # Renode platform definition
├── run_rtos.resc         # Renode run script
└── README.md             # This file
```

## 🛠️ Prerequisites

### 1. ARM GCC Toolchain

**Linux (Ubuntu/Debian):**
```bash
sudo apt-get update
sudo apt-get install gcc-arm-none-eabi
```

**macOS (Homebrew):**
```bash
brew install --cask gcc-arm-embedded
```

**Windows:**
Download from: https://developer.arm.com/downloads/-/gnu-rm

### 2. Renode Simulator

**Linux (Ubuntu/Debian):**
```bash
# Add Renode repository
wget https://github.com/renode/renode/releases/download/v1.14.0/renode_1.14.0_amd64.deb
sudo dpkg -i renode_1.14.0_amd64.deb
```

**macOS (Homebrew):**
```bash
brew install --cask renode
```

**Windows:**
Download installer from: https://renode.io/

**Or use portable version (all platforms):**
```bash
# Download and extract portable version
wget https://github.com/renode/renode/releases/download/v1.14.0/renode-1.14.0.linux-portable.tar.gz
tar -xzf renode-1.14.0.linux-portable.tar.gz
```

### 3. Build Tools

**Linux:**
```bash
sudo apt-get install make
```

**macOS:**
```bash
xcode-select --install  # Includes make
```

**Windows:**
Install MinGW or use WSL (Windows Subsystem for Linux)

## 🚀 Quick Start

### Step 1: Verify Toolchain Installation

```bash
# Check ARM GCC
arm-none-eabi-gcc --version

# Check Renode
renode --version
```

### Step 2: Build the Project

```bash
cd minimal_rtos
make clean
make
```

Expected output:
```
Compiling src/main.c...
Compiling src/kernel.c...
Compiling src/port.c...
Compiling startup/startup.c...
Linking...
Creating binary...
Creating hex...
Build complete!
   text    data     bss     dec     hex filename
   2048     120    1024    3192     c78 build/minimal_rtos.elf
```

### Step 3: Run in Renode

```bash
renode run_rtos.resc
```

Or manually:
```bash
renode
(monitor) include @run_rtos.resc
```

### Step 4: Watch the Magic! 🎉

You should see 4 LED analyzer windows pop up:
- **Green LED**: Blinking fast (200ms) - High priority task
- **Orange LED**: Blinking medium (500ms) - Medium priority task  
- **Red LED**: Blinking slow (1000ms) - Low priority task
- **Blue LED**: Blinking (250ms) - Monitor task

The UART window will show debug output from the monitor task.

## 🎮 Renode Commands

### Basic Control

```bash
# Start simulation
(monitor) start

# Pause simulation
(monitor) pause

# Step one instruction
(monitor) cpu Step

# Continue after pause
(monitor) start

# Quit Renode
(monitor) quit
```

### Debugging

```bash
# Set breakpoint at address
(monitor) cpu SetBreakpoint 0x08000100

# Remove breakpoint
(monitor) cpu RemoveBreakpoint 0x08000100

# Show CPU registers
(monitor) cpu PC
(monitor) cpu SP

# Dump memory
(monitor) sysbus ReadDoubleWord 0x20000000

# Show execution statistics
(monitor) cpu ExecutedInstructions
```

### Advanced Features

```bash
# Record execution trace
(monitor) cpu CreateExecutionTracing @trace.log

# Enable GDB debugging
(monitor) machine StartGdbServer 3333

# Then connect with:
# arm-none-eabi-gdb build/minimal_rtos.elf
# (gdb) target remote :3333
```

## 📊 Understanding the Output

### Task Behavior

The demo creates 4 tasks:

| Task | Priority | LED | Period | What it does |
|------|----------|-----|--------|--------------|
| task1_fast | 1 (highest) | Green | 200ms | Toggle every 200ms |
| task2_medium | 2 | Orange | 500ms | Toggle every 500ms |
| task3_slow | 3 | Red | 1000ms | Toggle every 1000ms |
| task4_monitor | 4 | Blue | 250ms | Toggle and print status |
| idle | 255 (lowest) | - | Always | Runs when nothing else can |

### Expected LED Pattern

```
Time (ms) | Green | Orange | Red | Blue | Running Task
----------|-------|--------|-----|------|-------------
0         | OFF   | OFF    | OFF | OFF  | init
200       | ON    | OFF    | OFF | OFF  | task1
250       | ON    | OFF    | OFF | ON   | task4
400       | OFF   | OFF    | OFF | ON   | task1
500       | OFF   | ON     | OFF | ON   | task2
...       | ...   | ...    | ... | ...  | ...
```

## 🔧 Customization

### Add More Tasks

Edit `src/main.c`:

```c
void my_new_task(void *param) {
    while (1) {
        // Your code here
        task_delay(100);  // Delay 100ms
    }
}

// In main():
task_create(my_new_task, NULL, 5, "my_task");
```

### Change Task Priorities

Lower number = higher priority:

```c
task_create(my_task, NULL, 1, "highest");   // Runs first
task_create(my_task, NULL, 10, "medium");   // Runs after priority 1
task_create(my_task, NULL, 100, "lowest");  // Runs last
```

### Adjust System Tick Rate

Edit `include/kernel.h`:

```c
#define SYSTICK_FREQ_HZ     1000    // 1ms tick (default)
#define SYSTICK_FREQ_HZ     10000   // 0.1ms tick (faster)
#define SYSTICK_FREQ_HZ     100     // 10ms tick (slower)
```

### Change Stack Size

Edit `include/kernel.h`:

```c
#define STACK_SIZE          512     // 2KB per task (default)
#define STACK_SIZE          1024    // 4KB per task (more)
#define STACK_SIZE          256     // 1KB per task (less)
```

## 🐛 Debugging Tips

### Task Not Running?

1. Check priority conflicts
2. Verify task is created successfully
3. Ensure stack size is adequate
4. Check for infinite loops without yield/delay

### Hard Fault?

1. Stack overflow - increase `STACK_SIZE`
2. Invalid pointer dereference
3. Unaligned memory access
4. Check red LED - it turns on during HardFault

### No LEDs Blinking?

1. Check GPIO initialization in `gpio_init()`
2. Verify Renode loaded the ELF correctly
3. Check system tick is running: `(monitor) sysbus.cpu PC`

### View Disassembly

```bash
make disasm
cat build/minimal_rtos.asm
```

## 📚 Learning Path

### Beginner Tasks

1. ✅ Build and run the demo
2. ✅ Add a 5th task with different priority
3. ✅ Change LED blink rates
4. ✅ Print task counters via UART

### Intermediate Tasks

1. ⬜ Implement binary semaphore
2. ⬜ Add mutex with priority inheritance
3. ⬜ Create message queue between tasks
4. ⬜ Add task suspension/resumption

### Advanced Tasks

1. ⬜ Implement round-robin scheduling for same priority
2. ⬜ Add stack overflow detection
3. ⬜ Implement software timers
4. ⬜ Add dynamic memory allocation
5. ⬜ Port to different ARM Cortex-M (M0, M3, M7)

## 🎓 Key Concepts Demonstrated

### 1. Context Switching
- Saving/restoring CPU registers
- ARM Cortex-M exception model
- PendSV interrupt for scheduling

### 2. Preemptive Scheduling
- Priority-based task selection
- System tick interrupt
- Task ready queue management

### 3. Stack Management
- Separate stack per task
- Stack frame layout
- PSP vs MSP (Process vs Main Stack Pointer)

### 4. Interrupt Handling
- Vector table setup
- SysTick configuration
- Nested interrupts

## 📖 Code Reading Guide

**Start here:**
1. `include/kernel.h` - Understand the API
2. `src/main.c` - See how tasks are created
3. `src/kernel.c` - Learn the scheduler
4. `src/port.c` - Study context switching

**Key functions to understand:**
- `kernel_init()` - System initialization
- `task_create()` - Task setup and stack initialization
- `schedule()` - Task selection algorithm
- `PendSV_Handler()` - Context switch implementation
- `SysTick_Handler()` - Time management

## 🔍 Memory Map

```
0x08000000 - 0x080FFFFF  Flash (1MB)
    ├── 0x08000000       Vector table
    ├── 0x08000100+      Code (.text)
    └── 0x08020000+      Read-only data (.rodata)

0x20000000 - 0x2001FFFF  RAM (128KB)
    ├── 0x20000000       Data (.data)
    ├── 0x20001000+      BSS (.bss)
    ├── 0x20002000+      Task stacks
    └── 0x2001FFFF       Stack top (MSP initial value)
```

## 🎯 Next Steps

After mastering this minimal RTOS:

1. **Study FreeRTOS**: Compare implementation approaches
2. **Add Features**: Semaphores, mutexes, queues
3. **Port to Hardware**: Get a real STM32F4 Discovery board
4. **Optimize**: Reduce code size, improve performance
5. **Certify**: Learn about safety-critical RTOS requirements

## 🤝 Contributing

This is an educational project. Feel free to:
- Report bugs
- Suggest improvements
- Add new features
- Port to other architectures

## 📄 License

MIT License - Free to use for learning and commercial projects.

## 🙏 Acknowledgments

- ARM for Cortex-M architecture
- Renode team for excellent simulator
- FreeRTOS for inspiration
- The embedded community for knowledge sharing

## 📞 Support

For questions or issues:
1. Read this README thoroughly
2. Check Renode documentation: https://renode.readthedocs.io
3. Review ARM Cortex-M documentation
4. Ask in embedded systems forums

---

**Happy RTOS Learning! 🚀**

Made with ❤️ for embedded systems enthusiasts
