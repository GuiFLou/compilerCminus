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
    addi $sp,$sp,-2
    in   $v0
    add  $t0,$v0,$zero
    sw   $t0,-1($fp)
    addi $t0,$zero,1
    sw   $t0,-2($fp)
L0:
    lw   $t0,-1($fp)
    addi $t1,$zero,0
    slt  $t2,$t1,$t0
    beq  $t2,$zero,L1
    lw   $t0,-2($fp)
    lw   $t1,-1($fp)
    mult $t0,$t1
    move $t2,$lo
    sw   $t2,-2($fp)
    lw   $t0,-1($fp)
    addi $t1,$zero,1
    sub  $t2,$t0,$t1
    sw   $t2,-1($fp)
    j    L0
L1:
    lw   $t0,-2($fp)
    addi $sp,$sp,-1
    sw   $t0,0($sp)
    add  $v0,$t0,$zero
    out  $v0
    addi $sp,$sp,1
    # END main
    hlt
