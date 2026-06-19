/*
  FLASH Memory:
  -----------------------------------------------------
  |       		.isr_vector (Interrupt Vector)          |
  -----------------------------------------------------
  |                   .text (Code)                    |
  -----------------------------------------------------
  |                   .rodata (Constant)              |
  -----------------------------------------------------
  |                   .preinit_array                  |
  -----------------------------------------------------
  |                   .init_array                     |
  -----------------------------------------------------
  |                   .fini_array                     |
  -----------------------------------------------------
  |                  .data (Initialized Data)         |
  -----------------------------------------------------
  |                  .bss (Uninitialized Data)        |
  -----------------------------------------------------
  |					Unused code memory				                |
  -----------------------------------------------------
  
  RAM memory:
  -----------------------------------------------------
  |                   .data 		                      |
  -----------------------------------------------------
  |                   .bss 			                      |
  -----------------------------------------------------
  |                   Heap			                      |
  -----------------------------------------------------
  |                   Stack		                  	    |
  -----------------------------------------------------
*/

/* Entry Point of whole program */
ENTRY(Reset_Handler)

/* End of Stack (112KB SRAM1) */
_estack = ORIGIN(RAM) + LENGTH(RAM);

/* Minimum size reserved for Heap and Stack
 * The linker will report an error if RAM cannot accommodate both */
_Min_Heap_Size  = 0x1000;  /* 4 KB */
_Min_Stack_Size = 0x1000;  /* 4 KB */

/*	The internal memory in MCU STM32F407xxx	*/
MEMORY
{
  FLASH (rx)      : ORIGIN = 0x08000000, LENGTH = 1024K
  RAM (xrw)       : ORIGIN = 0x20000000, LENGTH = 112K
}

SECTIONS
{
	/* Lưu trữ bảng vector vào đầu bộ nhớ FLASH */
  /* Store the interrupt vector table at FLASH memory start */
  .isr_vector :
  {
    . = ALIGN(4);
    KEEP(*(.isr_vector))	/* KEEP(): To prevent this memory region from being erased when you set the flag -Wl,--gc-sections(Garbage Collection) */
    . = ALIGN(4);
  } >FLASH		/* VMA = LMA = FLASH */
	
	/* Store the firmware in FLASH memory */
  .text :
  {
    . = ALIGN(4);
    *(.text)
    *(.text.*)		    /* Group all .text sections into a unified .text section */
    KEEP (*(.init))   /* Keep the function in file init.s */
    KEEP (*(.fini))   /* Keep the function in file finit.s */
    . = ALIGN(4);
  } >FLASH		/* VMA = LMA = FLASH */
  
	/* Store the constant symbols in FLASH memory */
  .rodata :
  {
    . = ALIGN(4);
    *(.rodata)
    *(.rodata.*)
    . = ALIGN(4);
  } >FLASH		/* VMA = LMA = FLASH */
  
	/* Define memory partitions for initialization */
  .preinit_array :
  {
    PROVIDE_HIDDEN (__preinit_array_start = .);
    KEEP (*(.preinit_array*))
    PROVIDE_HIDDEN (__preinit_array_end = .);
  } >FLASH

  .init_array :
  {
    PROVIDE_HIDDEN (__init_array_start = .);
    KEEP (*(SORT(.init_array.*)))
    KEEP (*(.init_array*))
    PROVIDE_HIDDEN (__init_array_end = .);
  } >FLASH

  .fini_array :
  {
    PROVIDE_HIDDEN (__fini_array_start = .);
    KEEP (*(SORT(.fini_array.*)))
    KEEP (*(.fini_array*))
    PROVIDE_HIDDEN (__fini_array_end = .);
  } >FLASH

  /* The starting address of memory area .data in the FLASH memory */
  _sidata = LOADADDR(.data);
	
	/* Store global variables and static variables initialized to non‑zero values */ 
  .data :
  {
    . = ALIGN(4);
    _sdata = .;
    *(.data)
    *(.data.*)
    . = ALIGN(4);
    _edata = .;
  } >RAM AT> FLASH	/* VMA = RAM, LMA = FLASH */
  
	/* Store global variables initialized to zero values or not initialized */ 
  .bss :
  {
    . = ALIGN(4);
    _sbss = .;
    *(.bss)
    *(.bss.*)
    *(COMMON)
    . = ALIGN(4);
    _ebss = .;
  } >RAM			/* VMA = LMA = RAM */
  
	/* Memory area for dynamic allocation (e.g., malloc()) */
  ._user_heap_stack :
  {
    . = ALIGN(8);
    PROVIDE ( end  = . );     /* Standard alias — this name is used in syscalls.c	*/
    PROVIDE ( _end = . );     /* Extra alias for some newlib versions  */
    PROVIDE ( __end__ = . );  /* Extra alias for rdimon semihosting */
    . = . + _Min_Heap_Size;	  /* Minimum 4kB for Heap and 4kB for Stack */
    . = . + _Min_Stack_Size;
    . = ALIGN(8);
  } >RAM
}