# Minimal RTOS - Quick Reference Card

## 🚀 Quick Start (3 Commands)

```bash
make                        # Build the project
renode run_rtos.resc       # Run in simulator
# Watch the LEDs blink! ✨
```

## 🛠️ Build Commands

```bash
make                # Build project
make clean          # Clean build files
make disasm         # Generate disassembly
make info           # Show build info
```

## 🎮 Renode Commands

### Basic Control
```bash
start               # Start/resume simulation
pause               # Pause simulation
quit                # Exit Renode
```

### Debugging
```bash
cpu PC                      # Show program counter
cpu SP                      # Show stack pointer
cpu SetBreakpoint 0x8000100 # Set breakpoint
cpu Step                    # Execute one instruction
sysbus ReadDoubleWord 0x20000000  # Read memory
```

### LED Control
```bash
# LEDs automatically shown in analyzers
# Green = task1 (200ms)
# Orange = task2 (500ms)
# Red = task3 (1000ms)
# Blue = task4 (250ms)
```

## 📝 Common Modifications

### Add New Task
```c
// In main.c
void my_task(void *param) {
    while (1) {
        // Your code
        task_delay(500);
    }
}

// In main()
task_create(my_task, NULL, 5, "mytask");
```

### Change LED Blink Rate
```c
// Faster: decrease delay
task_delay(100);   // 100ms

// Slower: increase delay
task_delay(2000);  // 2 seconds
```

### Adjust Priorities
```c
// 0 = highest priority
// 255 = lowest priority
task_create(func, NULL, 1, "high");    // Runs first
task_create(func, NULL, 10, "medium"); // Runs second
task_create(func, NULL, 100, "low");   // Runs last
```

## 🐛 Troubleshooting

### Build Fails
```bash
# Check toolchain
arm-none-eabi-gcc --version

# Clean and rebuild
make clean && make
```

### Nothing Happens in Renode
```bash
# Check ELF file exists
ls -lh build/minimal_rtos.elf

# Run with verbose logging
renode -e "logLevel 3; include @run_rtos.resc"
```

### LEDs Not Blinking
```bash
# Verify simulation is running
(monitor) cpu ExecutedInstructions

# Check LED analyzers are open
showAnalyzer sysbus.led_green
```

### Hard Fault (Red LED stays on)
- Increase STACK_SIZE in kernel.h
- Check for array overflows
- Verify pointer validity

## 📊 Memory Usage

```
Flash: ~2KB (code + data)
RAM:   ~6KB (4 tasks × 2KB stack + kernel data)
```

## 🎯 Task States

```
READY     → Can run, waiting for CPU
RUNNING   → Currently executing
BLOCKED   → Waiting for delay
SUSPENDED → Not schedulable
```

## ⚡ Key API Functions

```c
kernel_init()                    // Initialize RTOS
task_create(func, param, prio, name)  // Create task
kernel_start()                   // Start scheduler (never returns)
task_delay(ms)                   // Sleep for milliseconds
task_yield()                     // Give up CPU
get_tick_count()                 // Get system time
```

## 📐 Configuration (kernel.h)

```c
MAX_TASKS           8       // Max concurrent tasks
STACK_SIZE          512     // Words per task (2KB)
SYSTICK_FREQ_HZ     1000    // 1ms tick
```

## 🔧 File Structure

```
include/kernel.h    → API definitions
src/kernel.c        → Scheduler
src/port.c          → ARM Cortex-M4 code
src/main.c          → Demo application
startup/startup.c   → Reset handler
startup/stm32f4.ld  → Memory layout
```

## 📚 Learning Resources

- README.md - Full documentation
- ARM Cortex-M4 Reference Manual
- Renode docs: https://renode.readthedocs.io
- ARM GCC docs: https://gcc.gnu.org/

## 💡 Pro Tips

1. **Start simple**: Modify existing tasks before creating new ones
2. **Use delays**: Every task should have task_delay() or task_yield()
3. **Watch priorities**: Lower number = higher priority
4. **Monitor RAM**: Each task needs 2KB+ for stack
5. **Debug in Renode**: Use breakpoints and single-stepping
6. **Read comments**: Code is heavily documented

## 🎓 Learning Path

1. ✅ Run demo and watch LEDs
2. ✅ Add a 5th task
3. ✅ Change blink rates
4. ⬜ Add semaphore (next: Small RTOS)
5. ⬜ Add mutex (next: Small RTOS)
6. ⬜ Port to real hardware

## 🆘 Getting Help

1. Read README.md thoroughly
2. Check code comments
3. Use `make disasm` to see assembly
4. Test in Renode with breakpoints
5. Compare with FreeRTOS

---

**Remember**: This is a learning RTOS. Real projects use FreeRTOS, Zephyr, or commercial RTOS!

Keep this card handy while developing! 📌
