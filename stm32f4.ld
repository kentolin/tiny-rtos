/**
 * stm32f4.ld - Linker script for STM32F4 series
 * 
 * Defines memory layout and sections
 * Target: STM32F407VG (1MB Flash, 192KB RAM)
 */

/* Memory regions */
MEMORY
{
    FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 1024K
    RAM (rwx)   : ORIGIN = 0x20000000, LENGTH = 128K
}

/* Stack size */
_estack = ORIGIN(RAM) + LENGTH(RAM);  /* Top of RAM */
_Min_Heap_Size = 0x200;   /* 512 bytes */
_Min_Stack_Size = 0x400;  /* 1K bytes */

/* Entry point */
ENTRY(Reset_Handler)

/* Sections */
SECTIONS
{
    /* Vector table must be at beginning of Flash */
    .isr_vector :
    {
        . = ALIGN(4);
        KEEP(*(.isr_vector))  /* Vector table */
        . = ALIGN(4);
    } >FLASH
    
    /* Code section */
    .text :
    {
        . = ALIGN(4);
        *(.text)           /* Program code */
        *(.text*)          /* Program code */
        *(.glue_7)         /* ARM/Thumb interworking glue */
        *(.glue_7t)        /* ARM/Thumb interworking glue */
        *(.eh_frame)
        
        KEEP(*(.init))     /* Initialization code */
        KEEP(*(.fini))     /* Finalization code */
        
        . = ALIGN(4);
        _etext = .;        /* End of code section */
    } >FLASH
    
    /* Read-only data section */
    .rodata :
    {
        . = ALIGN(4);
        *(.rodata)         /* Read-only data */
        *(.rodata*)        /* Read-only data */
        . = ALIGN(4);
    } >FLASH
    
    /* ARM exception handling sections */
    .ARM.extab :
    {
        *(.ARM.extab* .gnu.linkonce.armextab.*)
    } >FLASH
    
    .ARM :
    {
        __exidx_start = .;
        *(.ARM.exidx*)
        __exidx_end = .;
    } >FLASH
    
    /* Initialized data section (copied from Flash to RAM at startup) */
    .data :
    {
        . = ALIGN(4);
        _sdata = .;        /* Start of .data in RAM */
        *(.data)           /* Initialized data */
        *(.data*)
        . = ALIGN(4);
        _edata = .;        /* End of .data in RAM */
    } >RAM AT> FLASH
    
    _sidata = LOADADDR(.data);  /* Start of .data in Flash */
    
    /* Uninitialized data section (zeroed at startup) */
    .bss :
    {
        . = ALIGN(4);
        _sbss = .;         /* Start of .bss */
        __bss_start__ = _sbss;
        *(.bss)
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;         /* End of .bss */
        __bss_end__ = _ebss;
    } >RAM
    
    /* Heap section */
    ._user_heap_stack :
    {
        . = ALIGN(8);
        PROVIDE(end = .);
        PROVIDE(_end = .);
        . = . + _Min_Heap_Size;
        . = . + _Min_Stack_Size;
        . = ALIGN(8);
    } >RAM
    
    /* Remove debug information */
    /DISCARD/ :
    {
        libc.a (*)
        libm.a (*)
        libgcc.a (*)
    }
    
    /* Debug sections */
    .ARM.attributes 0 : { *(.ARM.attributes) }
}
