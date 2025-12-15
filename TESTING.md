# Testing Guide for Minimal RTOS

This guide helps you verify that your RTOS is working correctly at each step.

## 🧪 Test Suite Overview

| Test Level | What We Test | Expected Result |
|------------|-------------|-----------------|
| Build Test | Compilation | ELF file created |
| Boot Test | Startup code | System initializes |
| Scheduler Test | Task switching | LEDs blink |
| Timing Test | Delays | Correct intervals |
| Priority Test | Scheduling | High priority runs first |

## 📋 Pre-Flight Checklist

Before running tests, verify:

```bash
# ✅ Toolchain installed
arm-none-eabi-gcc --version

# ✅ Renode installed
renode --version

# ✅ Project structure complete
ls include/kernel.h src/kernel.c src/port.c src/main.c
```

## Test 1: Build Test

**Purpose**: Verify code compiles without errors

```bash
cd minimal_rtos
make clean
make
```

**Expected Output**:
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

**Success Criteria**:
- ✅ No compilation errors
- ✅ ELF file created in build/
- ✅ Code size ~2KB
- ✅ No warnings (or minimal warnings)

**Common Failures**:
- ❌ Toolchain not found → Install ARM GCC
- ❌ Linker errors → Check stm32f4.ld path
- ❌ Missing files → Verify project structure

## Test 2: Boot Test

**Purpose**: Verify system boots and reaches main()

```bash
renode run_rtos.resc
```

**Manual Check in Renode Monitor**:
```bash
# Check PC (should be in main or task code)
(monitor) cpu PC

# Should show address like 0x08000xxx
```

**Expected Behavior**:
- ✅ Renode starts without errors
- ✅ LED analyzer windows open
- ✅ No immediate crash
- ✅ UART analyzer shows activity (optional)

**Success Criteria**:
- ✅ Simulation runs
- ✅ No hard fault
- ✅ PC incrementing

**Common Failures**:
- ❌ Immediate stop → Check vector table
- ❌ Red LED permanently on → HardFault (stack issue)
- ❌ Renode crashes → Check .repl file syntax

## Test 3: Scheduler Test

**Purpose**: Verify task scheduler is working

**What to Watch**:
1. Watch LED analyzers for activity
2. All 4 LEDs should blink

**Expected LED Behavior**:
```
Green LED:  Fast blinking (200ms)  ████_████_████_████_
Orange LED: Medium (500ms)         ██████____██████____
Red LED:    Slow (1000ms)          ██████████__________
Blue LED:   Monitor (250ms)        █████_____█████_____
```

**Verification Steps**:

```bash
# In Renode monitor:
(monitor) pause

# Check current task
(monitor) cpu PC

# Single step and observe
(monitor) cpu Step

# Continue
(monitor) start
```

**Success Criteria**:
- ✅ All 4 LEDs blinking
- ✅ Different blink rates visible
- ✅ LEDs stay synchronized
- ✅ No crashes over 60 seconds

**Common Failures**:
- ❌ Only 1-2 LEDs blink → Task creation failed
- ❌ All LEDs same rate → Scheduler not working
- ❌ LEDs stop after N seconds → Stack overflow

## Test 4: Timing Test

**Purpose**: Verify task delays are accurate

**Method**: Count LED blinks over time

### Green LED Test (200ms interval)
```
Expected: 5 blinks per second
         300 blinks in 60 seconds

Count blinks for 10 seconds: should be ~50
```

### Manual Timing Test

```bash
# In Renode monitor
(monitor) cpu ExecutedInstructions

# Wait 10 seconds real time

(monitor) cpu ExecutedInstructions

# Instructions should be ~160,000,000 (16MHz × 10s)
```

**Success Criteria**:
- ✅ Blink rates match expectations (±10%)
- ✅ Timing stays consistent over time
- ✅ No drift observable

**Common Failures**:
- ❌ Wrong blink rate → Check SYSTICK_FREQ_HZ
- ❌ Timing drift → System tick not working
- ❌ Too fast/slow → CPU_CLOCK_HZ wrong

## Test 5: Priority Test

**Purpose**: Verify higher priority tasks preempt lower ones

**Test Procedure**:

1. Modify task priorities in main.c:
```c
task_create(task1_function, NULL, 10, "low_prio");
task_create(task2_function, NULL, 1, "high_prio");
```

2. Add counters in each task:
```c
void task1_function(void *param) {
    while (1) {
        task1_counter++;
        led_toggle(LED_GREEN);
        task_delay(200);
    }
}
```

3. After 10 seconds, check counters:
   - Higher priority task should have run more often

**Success Criteria**:
- ✅ High priority task preempts low priority
- ✅ Low priority task still runs (when high is blocked)
- ✅ Priority inversion doesn't occur

## Test 6: Context Switch Test

**Purpose**: Verify registers are saved/restored correctly

**Test Code** (add to main.c):
```c
volatile uint32_t test_value = 0;

void test_task1(void *param) {
    uint32_t local = 0x11111111;
    while (1) {
        test_value = local;
        task_delay(10);
        if (test_value != local) {
            // Context corruption!
            led_on(LED_RED);
            while(1);
        }
        local++;
    }
}

void test_task2(void *param) {
    uint32_t local = 0xAAAAAAAA;
    while (1) {
        test_value = local;
        task_delay(10);
        if (test_value != local) {
            // Context corruption!
            led_on(LED_RED);
            while(1);
        }
        local++;
    }
}
```

**Success Criteria**:
- ✅ Both tasks run without errors
- ✅ Red LED never comes on
- ✅ No crashes over 60 seconds

**Common Failures**:
- ❌ Red LED comes on → Context switch bug
- ❌ Crash → Stack overflow or register corruption

## Test 7: Stress Test

**Purpose**: Verify stability under load

**Test Configuration**:
```c
// Create maximum tasks
for (int i = 0; i < MAX_TASKS - 1; i++) {
    task_create(busy_task, NULL, i, "stress");
}

void busy_task(void *param) {
    while (1) {
        // Do some work
        for (volatile int i = 0; i < 1000; i++);
        task_yield();
    }
}
```

**Success Criteria**:
- ✅ All tasks run without crashes
- ✅ System remains responsive
- ✅ No memory corruption
- ✅ Runs for 5+ minutes

## Test 8: Memory Test

**Purpose**: Verify no stack overflow or corruption

### Add Stack Canary

```c
// In kernel.c task_create()
// Fill unused stack with pattern
for (int i = 0; i < STACK_SIZE - 20; i++) {
    task->stack[i] = 0xDEADBEEF;
}

// Later, check for corruption
void check_stack_integrity(tcb_t *task) {
    if (task->stack[0] != 0xDEADBEEF) {
        // Stack overflow!
    }
}
```

**Success Criteria**:
- ✅ No stack pattern overwritten
- ✅ Sufficient stack headroom
- ✅ No heap corruption

## Test 9: Delay Precision Test

**Purpose**: Verify task_delay() accuracy

```c
void precision_test(void *param) {
    uint32_t start = get_tick_count();
    
    task_delay(1000);  // 1 second
    
    uint32_t end = get_tick_count();
    uint32_t elapsed = end - start;
    
    // Should be 1000 ± 1
    if (elapsed < 999 || elapsed > 1001) {
        // Timing error!
    }
}
```

**Success Criteria**:
- ✅ Delay within ±1ms
- ✅ Consistent across multiple delays
- ✅ Works for all delay values (1ms to 10000ms)

## Test 10: API Test

**Purpose**: Verify all kernel APIs work

```c
void api_test(void *param) {
    // Test get_tick_count()
    uint32_t tick1 = get_tick_count();
    task_delay(10);
    uint32_t tick2 = get_tick_count();
    if (tick2 - tick1 < 10) {
        // FAIL: tick count not incrementing
    }
    
    // Test task_yield()
    task_yield();  // Should not crash
    
    // Test task_delay(0)
    task_delay(0);  // Should return immediately
    
    // All passed!
    led_on(LED_GREEN);
    while (1) task_delay(1000);
}
```

## 🐛 Debugging Failed Tests

### Use GDB with Renode

```bash
# In Renode
(monitor) machine StartGdbServer 3333

# In another terminal
arm-none-eabi-gdb build/minimal_rtos.elf
(gdb) target remote :3333
(gdb) break main
(gdb) continue
(gdb) info registers
(gdb) backtrace
```

### Check Assembly

```bash
make disasm
less build/minimal_rtos.asm

# Search for specific functions
/PendSV_Handler
```

### Memory Dump

```bash
# In Renode
(monitor) sysbus ReadBytes 0x20000000 256
```

### Enable Verbose Logging

```bash
renode -e "logLevel 3; include @run_rtos.resc"
```

## 📊 Test Results Template

```
=== Minimal RTOS Test Results ===
Date: _______________
Tester: _____________

[ ] Test 1: Build Test
    Result: PASS / FAIL
    Notes: ________________

[ ] Test 2: Boot Test
    Result: PASS / FAIL
    Notes: ________________

[ ] Test 3: Scheduler Test
    Result: PASS / FAIL
    Notes: ________________

[ ] Test 4: Timing Test
    Result: PASS / FAIL
    Notes: ________________

[ ] Test 5: Priority Test
    Result: PASS / FAIL
    Notes: ________________

[ ] Test 6: Context Switch Test
    Result: PASS / FAIL
    Notes: ________________

[ ] Test 7: Stress Test
    Result: PASS / FAIL
    Notes: ________________

[ ] Test 8: Memory Test
    Result: PASS / FAIL
    Notes: ________________

[ ] Test 9: Delay Precision Test
    Result: PASS / FAIL
    Notes: ________________

[ ] Test 10: API Test
    Result: PASS / FAIL
    Notes: ________________

Overall Result: PASS / FAIL
```

## 🎯 Success Criteria Summary

**Minimal passing grade**: Tests 1-5 must PASS

**Full passing grade**: All tests PASS

**Production ready**: All tests PASS + 24hr stress test

## 📚 Next Steps After Testing

Once all tests pass:

1. ✅ **Document findings** - Note any quirks or limitations
2. ✅ **Add features** - Semaphores, mutexes, queues
3. ✅ **Optimize** - Reduce code size, improve performance
4. ✅ **Port to hardware** - Test on real STM32F4 board
5. ✅ **Compare** - Study FreeRTOS/Zephyr implementations

## 🔄 Regression Testing

When making changes:
1. Run full test suite
2. Check for new warnings
3. Verify code size hasn't increased significantly
4. Test on both simulator and hardware (if available)

---

**Remember**: Testing is continuous! Run tests after every change.

Good luck with your RTOS development! 🚀
