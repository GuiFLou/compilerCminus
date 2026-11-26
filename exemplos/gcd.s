# Assembly gerado automaticamente
.text
.globl main
    addi $sp,$zero,1015
    j    main
gcd:
    addi $sp,$sp,-1
    sw   $ra,0($sp)
    addi $sp,$sp,-1
    sw   $fp,0($sp)
    add  $fp,$sp,$zero
    lw   $t0,2($fp)
    addi $t1,$zero,0
    sub  $t2,$t0,$t1
    beq  $t2,$zero,.L_eq_0
    addi $t2,$zero,0
    j    .L_eq_1
.L_eq_0:
    addi $t2,$zero,1
.L_eq_1:
    beq  $t2,$zero,L0
    lw   $t0,3($fp)
    add  $v0,$t0,$zero
    add  $sp,$fp,$zero
    lw   $fp,0($sp)
    addi $sp,$sp,1
    lw   $ra,0($sp)
    addi $sp,$sp,1
    jr   $ra
    j    L1
L0:
    lw   $t0,2($fp)
    addi $sp,$sp,-1
    sw   $t0,0($sp)
    lw   $t0,3($fp)
    lw   $t1,3($fp)
    lw   $t2,2($fp)
    div  $t1,$t2
    move $t3,$lo
    lw   $t1,2($fp)
    mult $t3,$t1
    move $t2,$lo
    sub  $t1,$t0,$t2
    addi $sp,$sp,-1
    sw   $t1,0($sp)
    jal  gcd
    addi $sp,$sp,2
    add  $t0,$v0,$zero
    add  $v0,$t0,$zero
    add  $sp,$fp,$zero
    lw   $fp,0($sp)
    addi $sp,$sp,1
    lw   $ra,0($sp)
    addi $sp,$sp,1
    jr   $ra
L1:
    # END gcd
main:
    addi $sp,$sp,-1
    sw   $ra,0($sp)
    addi $sp,$sp,-1
    sw   $fp,0($sp)
    add  $fp,$sp,$zero
    addi $sp,$sp,-2
    in   $v0
    add  $t0,$v0,$zero
    sw   $t0,-1($fp)
    in   $v0
    add  $t0,$v0,$zero
    sw   $t0,-2($fp)
    lw   $t0,-1($fp)
    addi $sp,$sp,-1
    sw   $t0,0($sp)
    lw   $t0,-2($fp)
    addi $sp,$sp,-1
    sw   $t0,0($sp)
    jal  gcd
    addi $sp,$sp,2
    add  $t0,$v0,$zero
    addi $sp,$sp,-1
    sw   $t0,0($sp)
    add  $v0,$t0,$zero
    out  $v0
    addi $sp,$sp,1
    # END main
    hlt
