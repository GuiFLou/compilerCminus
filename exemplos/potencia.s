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
    in   $v0
    add  $t0,$v0,$zero
    sw   $t0,-2($fp)
    addi $t0,$zero,1
    sw   $t0,-3($fp)
    addi $t0,$zero,0
    sw   $t0,-4($fp)
L0:
    lw   $t0,-4($fp)
    lw   $t1,-2($fp)
    slt  $t2,$t0,$t1
    beq  $t2,$zero,L1
    lw   $t0,-3($fp)
    lw   $t1,-1($fp)
    mult $t0,$t1
    move $t2,$lo
    sw   $t2,-3($fp)
    lw   $t0,-4($fp)
    addi $t1,$zero,1
    add  $t2,$t0,$t1
    sw   $t2,-4($fp)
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
