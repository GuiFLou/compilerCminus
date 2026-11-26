# Assembly gerado automaticamente
.text
.globl main
    addi $sp,$zero,1015
    j    main
minloc:
    addi $sp,$sp,-1
    sw   $ra,0($sp)
    addi $sp,$sp,-1
    sw   $fp,0($sp)
    add  $fp,$sp,$zero
    addi $sp,$sp,-3
    lw   $t0,3($fp)
    sw   $t0,-3($fp)
    lw   $t0,3($fp)
    lw   $t2,4($fp)
    add  $t3,$t2,$t0
    lw   $t1,0($t3)
    sw   $t1,-2($fp)
    lw   $t0,3($fp)
    addi $t1,$zero,1
    add  $t2,$t0,$t1
    sw   $t2,-1($fp)
L0:
    lw   $t0,-1($fp)
    lw   $t1,2($fp)
    slt  $t2,$t0,$t1
    beq  $t2,$zero,L1
    lw   $t0,-1($fp)
    lw   $t2,4($fp)
    add  $t3,$t2,$t0
    lw   $t1,0($t3)
    lw   $t0,-2($fp)
    slt  $t2,$t1,$t0
    beq  $t2,$zero,L2
    lw   $t0,-1($fp)
    lw   $t2,4($fp)
    add  $t3,$t2,$t0
    lw   $t1,0($t3)
    sw   $t1,-2($fp)
    lw   $t0,-1($fp)
    sw   $t0,-3($fp)
    j    L3
L2:
L3:
    lw   $t0,-1($fp)
    addi $t1,$zero,1
    add  $t2,$t0,$t1
    sw   $t2,-1($fp)
    j    L0
L1:
    lw   $t0,-3($fp)
    add  $v0,$t0,$zero
    add  $sp,$fp,$zero
    lw   $fp,0($sp)
    addi $sp,$sp,1
    lw   $ra,0($sp)
    addi $sp,$sp,1
    jr   $ra
    # END minloc
sort:
    addi $sp,$sp,-1
    sw   $ra,0($sp)
    addi $sp,$sp,-1
    sw   $fp,0($sp)
    add  $fp,$sp,$zero
    addi $sp,$sp,-3
    lw   $t0,3($fp)
    sw   $t0,-1($fp)
L4:
    lw   $t0,-1($fp)
    lw   $t1,2($fp)
    addi $t2,$zero,1
    sub  $t3,$t1,$t2
    slt  $t1,$t0,$t3
    beq  $t1,$zero,L5
    lw   $t0,4($fp)
    addi $sp,$sp,-1
    sw   $t0,0($sp)
    lw   $t0,-1($fp)
    addi $sp,$sp,-1
    sw   $t0,0($sp)
    lw   $t0,2($fp)
    addi $sp,$sp,-1
    sw   $t0,0($sp)
    jal  minloc
    addi $sp,$sp,3
    add  $t0,$v0,$zero
    sw   $t0,-2($fp)
    lw   $t0,-2($fp)
    lw   $t2,4($fp)
    add  $t3,$t2,$t0
    lw   $t1,0($t3)
    sw   $t1,-3($fp)
    lw   $t0,-1($fp)
    lw   $t2,4($fp)
    add  $t3,$t2,$t0
    lw   $t1,0($t3)
    lw   $t0,-2($fp)
    lw   $t2,4($fp)
    add  $t3,$t2,$t0
    sw   $t1,0($t3)
    lw   $t0,-3($fp)
    lw   $t1,-1($fp)
    lw   $t2,4($fp)
    add  $t3,$t2,$t1
    sw   $t0,0($t3)
    lw   $t0,-1($fp)
    addi $t1,$zero,1
    add  $t2,$t0,$t1
    sw   $t2,-1($fp)
    j    L4
L5:
    # END sort
    add  $sp,$fp,$zero
    lw   $fp,0($sp)
    addi $sp,$sp,1
    lw   $ra,0($sp)
    addi $sp,$sp,1
    jr   $ra
main:
    addi $sp,$sp,-1
    sw   $ra,0($sp)
    addi $sp,$sp,-1
    sw   $fp,0($sp)
    add  $fp,$sp,$zero
    addi $sp,$sp,-1
    addi $t0,$zero,0
    sw   $t0,-1($fp)
L6:
    lw   $t0,-1($fp)
    addi $t1,$zero,10
    slt  $t2,$t0,$t1
    beq  $t2,$zero,L7
    in   $v0
    add  $t0,$v0,$zero
    lw   $t1,-1($fp)
    addi $t2,$gp,0
    add  $t3,$t2,$t1
    sw   $t0,0($t3)
    lw   $t0,-1($fp)
    addi $t1,$zero,1
    add  $t2,$t0,$t1
    sw   $t2,-1($fp)
    j    L6
L7:
    addi $t0,$gp,0
    addi $sp,$sp,-1
    sw   $t0,0($sp)
    addi $t0,$zero,0
    addi $sp,$sp,-1
    sw   $t0,0($sp)
    addi $t0,$zero,10
    addi $sp,$sp,-1
    sw   $t0,0($sp)
    jal  sort
    addi $sp,$sp,3
    addi $t0,$zero,0
    sw   $t0,-1($fp)
L8:
    lw   $t0,-1($fp)
    addi $t1,$zero,10
    slt  $t2,$t0,$t1
    beq  $t2,$zero,L9
    lw   $t0,-1($fp)
    addi $t2,$gp,0
    add  $t3,$t2,$t0
    lw   $t1,0($t3)
    addi $sp,$sp,-1
    sw   $t1,0($sp)
    add  $v0,$t1,$zero
    out  $v0
    addi $sp,$sp,1
    lw   $t0,-1($fp)
    addi $t1,$zero,1
    add  $t2,$t0,$t1
    sw   $t2,-1($fp)
    j    L8
L9:
    # END main
    hlt
