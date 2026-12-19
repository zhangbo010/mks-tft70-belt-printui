ENTRY(Reset_Handler)
_estack = 0x20020000;

MEMORY
{
  FLASH (rx) : ORIGIN = 0x08000000, LENGTH = 48K
  RAM (xrw)  : ORIGIN = 0x20000000, LENGTH = 128K
}

SECTIONS
{
  .isr_vector :
  {
    KEEP(*(.isr_vector))
  } >FLASH

  .text :
  {
    *(.text)
    *(.text*)
  } >FLASH
}
