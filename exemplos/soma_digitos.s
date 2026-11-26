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
    addi $sp,$sp,-3
    in   $v0
    add  $t0,$v0,$zero
    sw   $t0,-1($fp)
    addi $t0,$zero,0
    sw   $t0,-3($fp)
L0:
    lw   $t0,-1($fp)
    addi $t1,$zero,0
    slt  $t2,$t1,$t0
    beq  $t2,$zero,L1
    lw   $t0,-1($fp)
    lw   $t1,-1($fp)
    addi $t2,$zero,10
    div  $t1,$t2
    move $t3,$lo
    addi $t1,$zero,10
    mult $t3,$t1
    move $t2,$lo
    sub  $t1,$t0,$t2
    sw   $t1,-2($fp)
    lw   $t0,-3($fp)
    lw   $t1,-2($fp)
    add  $t2,$t0,$t1
    sw   $t2,-3($fp)
    lw   $t0,-1($fp)
    addi $t1,$zero,10
    div  $t0,$t1
    move $t2,$lo
    sw   $t2,-1($fp)
    j    L0
L1:
    lw   $t0,-3($fp)
    addi $sp,$sp,-1
    sw   $t0,0($sp)
    add  $v0,$t0,$zero
    out  $v0
    addi $sp,$sp,1
    # END main
    hlt
