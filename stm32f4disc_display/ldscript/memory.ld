ENTRY(Reset_Handler)

_estack = ORIGIN(RAM) + LENGTH(RAM);

_Min_Heap_Size = 0x200;
_Min_Stack_Size = 0x400;


MEMORY
{
FLASH (rx): ORIGIN = 0x08000000, LENGTH = 512K

RAM (xrw)        : ORIGIN = 0x20000000, LENGTH = 128K
CCMRAM (xrw)     : ORIGIN = 0x10000000, LENGTH = 64K
}

INCLUDE ldscript/sections.ld