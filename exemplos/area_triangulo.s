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
    in   $v0
    add  $t0,$v0,$zero
    sw   $t0,-2($fp)
    lw   $t0,-1($fp)
    lw   $t1,-2($fp)
    mult $t0,$t1
    move $t2,$lo
    addi $t0,$zero,2
    div  $t2,$t0
    move $t1,$lo
    sw   $t1,-3($fp)
    lw   $t0,-3($fp)
    addi $sp,$sp,-1
    sw   $t0,0($sp)
    add  $v0,$t0,$zero
    out  $v0
    addi $sp,$sp,1
    # END main
    hlt
