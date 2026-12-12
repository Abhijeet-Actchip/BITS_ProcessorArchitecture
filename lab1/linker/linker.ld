ENTRY(_start) 

MEMORY 
{ 
    RAM (rwx) : ORIGIN = 0x80000000, LENGTH = 128M 
} 

SECTIONS 
{ 
    .text : { *(.text*) *(.rodata*) } > RAM
    .data : { *(.data*) } > RAM 
    .bss : { *(.bss*) *(COMMON) } > RAM 
    .stack : 
    { 
        . = ALIGN(16); 
        _stack_bottom = .; 
        . += 4096; 
        _stack_top = .; 
    } > RAM 
}