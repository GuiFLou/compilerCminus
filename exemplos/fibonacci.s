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
    addi $sp,$sp,-5
    in   $v0
    add  $t0,$v0,$zero
    sw   $t0,-1($fp)
    addi $t0,$zero,0
    sw   $t0,-2($fp)
    addi $t0,$zero,1
    sw   $t0,-3($fp)
    addi $t0,$zero,0
    sw   $t0,-5($fp)
L0:
    lw   $t0,-5($fp)
    lw   $t1,-1($fp)
    slt  $t2,$t0,$t1
    beq  $t2,$zero,L1
    lw   $t0,-2($fp)
    addi $sp,$sp,-1
    sw   $t0,0($sp)
    add  $v0,$t0,$zero
    out  $v0
    addi $sp,$sp,1
    lw   $t0,-2($fp)
    lw   $t1,-3($fp)
    add  $t2,$t0,$t1
    sw   $t2,-4($fp)
    lw   $t0,-3($fp)
    sw   $t0,-2($fp)
    lw   $t0,-4($fp)
    sw   $t0,-3($fp)
    lw   $t0,-5($fp)
    addi $t1,$zero,1
    add  $t2,$t0,$t1
    sw   $t2,-5($fp)
    j    L0
L1:
    # END main
    hlt
