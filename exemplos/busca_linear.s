# Assembly gerado automaticamente
.text
.globl main
    addi $sp,$zero,1015
    j    main
main:
    addi $sp,$sp,-1
    sw   $ra,0($sp)
    addi $sp,$sp,-1
    sw   $fp,0($sp)
    add  $fp,$sp,$zero
    addi $sp,$sp,-9
    addi $t0,$zero,0
    sw   $t0,-9($fp)
L0:
    lw   $t0,-9($fp)
    addi $t1,$zero,6
    slt  $t2,$t0,$t1
    beq  $t2,$zero,L1
    in   $v0
    add  $t0,$v0,$zero
    lw   $t1,-9($fp)
    addi $t2,$fp,-6
    add  $t3,$t2,$t1
    sw   $t0,0($t3)
    lw   $t0,-9($fp)
    addi $t1,$zero,1
    add  $t2,$t0,$t1
    sw   $t2,-9($fp)
    j    L0
L1:
    in   $v0
    add  $t0,$v0,$zero
    sw   $t0,-7($fp)
    addi $t0,$zero,0
    addi $t1,$zero,1
    sub  $t2,$t0,$t1
    sw   $t2,-8($fp)
    addi $t0,$zero,0
    sw   $t0,-9($fp)
L2:
    lw   $t0,-9($fp)
    addi $t1,$zero,6
    slt  $t2,$t0,$t1
    beq  $t2,$zero,L3
    lw   $t0,-9($fp)
    addi $t2,$fp,-6
    add  $t3,$t2,$t0
    lw   $t1,0($t3)
    lw   $t0,-7($fp)
    sub  $t2,$t1,$t0
    beq  $t2,$zero,.L_eq_0
    addi $t2,$zero,0
    j    .L_eq_1
.L_eq_0:
    addi $t2,$zero,1
.L_eq_1:
    beq  $t2,$zero,L4
    lw   $t0,-9($fp)
    sw   $t0,-8($fp)
    j    L5
L4:
L5:
    lw   $t0,-9($fp)
    addi $t1,$zero,1
    add  $t2,$t0,$t1
    sw   $t2,-9($fp)
    j    L2
L3:
    lw   $t0,-8($fp)
    addi $sp,$sp,-1
    sw   $t0,0($sp)
    add  $v0,$t0,$zero
    out  $v0
    addi $sp,$sp,1
    # END main
    hlt
