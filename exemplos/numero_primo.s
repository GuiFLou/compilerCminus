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
    addi $sp,$sp,-4
    in   $v0
    add  $t0,$v0,$zero
    sw   $t0,-1($fp)
    addi $t0,$zero,2
    sw   $t0,-2($fp)
    addi $t0,$zero,1
    sw   $t0,-4($fp)
L0:
    lw   $t0,-2($fp)
    lw   $t1,-2($fp)
    mult $t0,$t1
    move $t2,$lo
    lw   $t0,-1($fp)
    slt  $t1,$t0,$t2
    addi $t0,$zero,1
    sub  $t2,$t0,$t1
    beq  $t2,$zero,L1
    lw   $t0,-1($fp)
    lw   $t1,-1($fp)
    lw   $t2,-2($fp)
    div  $t1,$t2
    move $t3,$lo
    lw   $t1,-2($fp)
    mult $t3,$t1
    move $t2,$lo
    sub  $t1,$t0,$t2
    sw   $t1,-3($fp)
    lw   $t0,-3($fp)
    addi $t1,$zero,0
    sub  $t2,$t0,$t1
    beq  $t2,$zero,.L_eq_0
    addi $t2,$zero,0
    j    .L_eq_1
.L_eq_0:
    addi $t2,$zero,1
.L_eq_1:
    beq  $t2,$zero,L2
    addi $t0,$zero,0
    sw   $t0,-4($fp)
    j    L3
L2:
L3:
    lw   $t0,-2($fp)
    addi $t1,$zero,1
    add  $t2,$t0,$t1
    sw   $t2,-2($fp)
    j    L0
L1:
    lw   $t0,-4($fp)
    addi $sp,$sp,-1
    sw   $t0,0($sp)
    add  $v0,$t0,$zero
    out  $v0
    addi $sp,$sp,1
    # END main
    hlt
