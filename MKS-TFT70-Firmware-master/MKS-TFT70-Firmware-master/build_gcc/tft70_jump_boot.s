/*
 * Minimal TFT70 jump stub @ 0x08000000
 * Official app region is 0x0800C000 (IAR icf / MKS docs).
 * This is NOT the factory MKS SD-updater bootloader — it only
 * remaps VTOR and jumps to the app so 0x0800C000 images can boot.
 */
  .syntax unified
  .cpu cortex-m4
  .fpu softvfp
  .thumb

  .equ APP_BASE, 0x0800C000
  .equ SCB_VTOR, 0xE000ED08

  .section .isr_vector,"a",%progbits
  .type  g_pfnVectors, %object
  .size  g_pfnVectors, .-g_pfnVectors
g_pfnVectors:
  .word  _estack
  .word  Reset_Handler
  .word  Default_Handler
  .word  Default_Handler
  .word  Default_Handler
  .word  Default_Handler
  .word  Default_Handler
  .word  0
  .word  0
  .word  0
  .word  0
  .word  Default_Handler
  .word  Default_Handler
  .word  0
  .word  Default_Handler
  .word  Default_Handler

  .text
  .thumb
  .thumb_func
  .global Reset_Handler
  .type Reset_Handler, %function
Reset_Handler:
  ldr  r0, =APP_BASE
  ldr  r1, =SCB_VTOR
  str  r0, [r1]
  ldr  r2, [r0]          /* app SP */
  msr  msp, r2
  ldr  r3, [r0, #4]      /* app Reset */
  bx   r3

  .thumb_func
Default_Handler:
  b Default_Handler

  .end
