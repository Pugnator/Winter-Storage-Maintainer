/**
 * startup_stm32f103.s — ARM Cortex-M3 startup for STM32F103
 *
 * Vector table, Reset_Handler (.bss zero + .data copy),
 * default fault handlers.
 */

    .syntax unified
    .cpu cortex-m3
    .thumb

/* ── Symbols from linker script ─────────────────────────────────── */
    .word _estack          /* Initial stack pointer              */
    .word _sidata          /* .data load address (Flash)         */
    .word _sdata           /* .data start (SRAM)                 */
    .word _edata           /* .data end   (SRAM)                 */
    .word _sbss            /* .bss  start (SRAM)                 */
    .word _ebss            /* .bss  end   (SRAM)                 */

/* ── Vector Table ────────────────────────────────────────────────── */
    .section .isr_vector, "a", %progbits
    .type  g_pfnVectors, %object
    .size  g_pfnVectors, .-g_pfnVectors

g_pfnVectors:
    .word _estack               /* 0x0000  Initial SP              */
    .word Reset_Handler         /* 0x0004  Reset                   */
    .word NMI_Handler           /* 0x0008  NMI                     */
    .word HardFault_Handler     /* 0x000C  Hard Fault              */
    .word MemManage_Handler     /* 0x0010  MPU Fault               */
    .word BusFault_Handler      /* 0x0014  Bus Fault               */
    .word UsageFault_Handler    /* 0x0018  Usage Fault             */
    .word 0                     /* 0x001C  Reserved                */
    .word 0                     /* 0x0020  Reserved                */
    .word 0                     /* 0x0024  Reserved                */
    .word 0                     /* 0x0028  Reserved                */
    .word SVC_Handler           /* 0x002C  SVCall                  */
    .word DebugMon_Handler      /* 0x0030  Debug Monitor           */
    .word 0                     /* 0x0034  Reserved                */
    .word PendSV_Handler        /* 0x0038  PendSV                  */
    .word SysTick_Handler       /* 0x003C  SysTick                 */

    /* IRQ 0..67 — all default to infinite loop */
    .rept 68
    .word Default_Handler
    .endr

/* ── Reset Handler ──────────────────────────────────────────────── */
    .section .text.Reset_Handler
    .weak  Reset_Handler
    .type  Reset_Handler, %function

Reset_Handler:
    /* Copy .data from Flash to SRAM */
    ldr r0, =_sdata
    ldr r1, =_edata
    ldr r2, =_sidata
    b   .Ldata_check
.Ldata_copy:
    ldr r3, [r2], #4
    str r3, [r0], #4
.Ldata_check:
    cmp r0, r1
    bcc .Ldata_copy

    /* Zero .bss */
    ldr r0, =_sbss
    ldr r1, =_ebss
    movs r2, #0
    b   .Lbss_check
.Lbss_zero:
    str r2, [r0], #4
.Lbss_check:
    cmp r0, r1
    bcc .Lbss_zero

    /* Call main */
    bl  main
    b   .         /* Should never return; halt if it does */

    .size Reset_Handler, .-Reset_Handler

/* ── Default Fault Handlers ─────────────────────────────────────── */
    .section .text.Default_Handler, "ax", %progbits
Default_Handler:
Infinite_Loop:
    b Infinite_Loop
    .size Default_Handler, .-Default_Handler

    .weak NMI_Handler
    .thumb_set NMI_Handler, Default_Handler

    .weak HardFault_Handler
    .thumb_set HardFault_Handler, Default_Handler

    .weak MemManage_Handler
    .thumb_set MemManage_Handler, Default_Handler

    .weak BusFault_Handler
    .thumb_set BusFault_Handler, Default_Handler

    .weak UsageFault_Handler
    .thumb_set UsageFault_Handler, Default_Handler

    .weak SVC_Handler
    .thumb_set SVC_Handler, Default_Handler

    .weak DebugMon_Handler
    .thumb_set DebugMon_Handler, Default_Handler

    .weak PendSV_Handler
    .thumb_set PendSV_Handler, Default_Handler

    .weak SysTick_Handler
    .thumb_set SysTick_Handler, Default_Handler

    .end
