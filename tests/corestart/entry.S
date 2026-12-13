# Where a module that takes the place of SYSMEM or LOADCORE starts (watch.c): every register
# as it was, kept before anything else is done. $at is the one that's lost.

    .set    noreorder
    .set    noat
    .text
    .globl  _start
    .ent    _start
_start:
    la      $at, kept
    sw      $0, 0($at)
    sw      $2, 8($at)
    sw      $3, 12($at)
    sw      $4, 16($at)
    sw      $5, 20($at)
    sw      $6, 24($at)
    sw      $7, 28($at)
    sw      $8, 32($at)
    sw      $9, 36($at)
    sw      $10, 40($at)
    sw      $11, 44($at)
    sw      $12, 48($at)
    sw      $13, 52($at)
    sw      $14, 56($at)
    sw      $15, 60($at)
    sw      $16, 64($at)
    sw      $17, 68($at)
    sw      $18, 72($at)
    sw      $19, 76($at)
    sw      $20, 80($at)
    sw      $21, 84($at)
    sw      $22, 88($at)
    sw      $23, 92($at)
    sw      $24, 96($at)
    sw      $25, 100($at)
    sw      $26, 104($at)
    sw      $27, 108($at)
    sw      $28, 112($at)
    sw      $29, 116($at)
    sw      $30, 120($at)
    sw      $31, 124($at)
    mfc0    $8, $12
    nop
    sw      $8, 128($at)
    j       watch
    move    $4, $at
    .end    _start

    .bss
    .align  4
    .globl  kept
kept:
    .space  136
