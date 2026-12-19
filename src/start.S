.section .text._start, "ax", @progbits
.set noreorder
.set noat
.globl _start
_start:
    la      $sp, 0xbfc27f00

    /* Zero .bss */
    la      $t0, __bss_start
    la      $t1, __bss_end
1:
    sltu    $t2, $t0, $t1
    beqz    $t2, 2f
    nop
    sb      $zero, 0($t0)
    addiu   $t0, $t0, 1
    b       1b
    nop

2:
    jal     main
    nop

3:
    j       3b
    nop
