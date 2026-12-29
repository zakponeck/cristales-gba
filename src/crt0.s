    .section .crt0,"ax"
    .global _start
    .arm
_start:
    b rom_header_end
    .space 0xC0-4,0
rom_header_end:
    ldr sp, =0x03007F00
    ldr r0, =__data_start
    ldr r1, =__data_lma
    ldr r2, =__data_end
1:  cmp r0,r2
    ldrlo r3,[r1],#4
    strlo r3,[r0],#4
    blo 1b
    ldr r0, =__bss_start
    ldr r1, =__bss_end
    mov r2,#0
2:  cmp r0,r1
    strlo r2,[r0],#4
    blo 2b
    ldr r0, =main
    bx r0
3:  b 3b
    .ascii "SRAM_V113"
