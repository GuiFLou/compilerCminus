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
    addi $sp,$sp,-8
    addi $t0,$zero,0
    sw   $t0,-6($fp)
    addi $t0,$zero,0
    sw   $t0,-7($fp)
L0:
    lw   $t0,-7($fp)
    addi $t1,$zero,5
    slt  $t2,$t0,$t1
    beq  $t2,$zero,L1
    in   $v0
    add  $t0,$v0,$zero
    lw   $t1,-7($fp)
    addi $t2,$fp,-5
    add  $t3,$t2,$t1
    sw   $t0,0($t3)
    lw   $t0,-6($fp)
    lw   $t1,-7($fp)
    addi $t3,$fp,-5
    add  $t4,$t3,$t1
    lw   $t2,0($t4)
    add  $t1,$t0,$t2
    sw   $t1,-6($fp)
    lw   $t0,-7($fp)
    addi $t1,$zero,1
    add  $t2,$t0,$t1
    sw   $t2,-7($fp)
    j    L0
L1:
    lw   $t0,-6($fp)
    addi $t1,$zero,5
    div  $t0,$t1
    move $t2,$lo
    sw   $t2,-8($fp)
    lw   $t0,-8($fp)
    addi $sp,$sp,-1
    sw   $t0,0($sp)
    add  $v0,$t0,$zero
    out  $v0
    addi $sp,$sp,1
    # END main
    hlt
