/* asmgen.c — gera assembly para a ISA F1/F2/F3 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "globals.h"
#include "cgen.h"
#include "asmgen.h"
#include "symtab.h"

/* ---------------- Registradores temporários ---------------- */
static const char *T[] = {
    "$t0","$t1","$t2","$t3","$t4",
    "$t5","$t6","$t7","$t8","$t9"
};
#define NT 10
#define MAX_PARAMS 16
#define MAX_LOCALS 64
/* A pilha do kernel fica em 1015. O reset do processador põe $sp em 1023;
 * o prólogo abaixo corrige. O HD está em 4092–4095. */
#define STACK_TOP 1015
#define HD_CMD    4092
#define HD_SECTOR 4093
#define HD_ADDR   4094
#define HD_STATUS 4095
#define HD_CMD_LOAD  1
#define HD_CMD_ROM   2
#define HD_CMD_STORE 3
#define HD_STATUS_BUSY 1
#define DISP_CTX 4091
#define PC_LOAD   4088
/* Contexto do usuário: PC em 1024, registradores em 1025–1041. O _trap
 * volta para o endereço em 1042; o dispatch guarda o kernel em 1043–1059. */
#define UCTX_PC   1024
#define UCTX_V0   1025
#define KRET      1042
#define KCTX_V0   1043
#define USER_GP   1536
#define USER_SP   2303
static const char *lcdModeReg = NULL;
static const char *lcdIdReg = NULL;
static int asmLabNum = 0;
static int currentArgIndex = 0;  /* índice do parâmetro atual dentro da função */
static int currentFunctionArgCount = 0;
static const char *currentFunction = "global";
static int currentFunctionEndReachable = 1;
static int mainExitEmitted = 0;
static const char *paramNames[MAX_PARAMS];
static int paramCount = 0;
/* Locais do frame atual: offsets negativos relativos a $fp */
static const char *localNames[MAX_LOCALS];
static int localOffsets[MAX_LOCALS];
static int localCount = 0;
static int frameLocalsSize = 0;

/* ---------------- Alocação dos temporários ----------------
 * Cada tN do cgen é definido uma vez e não atravessa laço: a condição do
 * while é recalculada a cada volta. Então o intervalo entre a definição e
 * o último uso, na ordem das quádruplas, é exato. */
static int *tempLast = NULL;
static int *tempDef = NULL;
static int *tempReg = NULL;
static int tempMax = -1;
static int regOwner[NT];
static int quadIndex = 0;
static int scratchMask = 0;
static int spillBase = 0;

static int tempId(const char *name)
{
    const char *p;
    if (!name || name[0] != 't' || !isdigit((unsigned char)name[1]))
        return -1;
    for (p = name + 1; *p; p++)
        if (!isdigit((unsigned char)*p))
            return -1;
    return atoi(name + 1);
}

static void noteUse(const char *name, int idx)
{
    int id = tempId(name);
    if (id < 0) return;
    if (tempDef[id] < 0) tempDef[id] = idx;
    if (idx > tempLast[id]) tempLast[id] = idx;
}

/* LCD_MODE e LCD_ID só guardam o registrador; o uso real é no LCD_PID. */
static void scanTemps(const Quadruple *q)
{
    const Quadruple *qq;
    int i;

    for (qq = q; qq; qq = qq->next) {
        int a = tempId(qq->arg1), b = tempId(qq->arg2), r = tempId(qq->result);
        if (a > tempMax) tempMax = a;
        if (b > tempMax) tempMax = b;
        if (r > tempMax) tempMax = r;
    }
    tempLast = (int *)malloc((size_t)(tempMax + 1) * sizeof(int));
    tempDef = (int *)malloc((size_t)(tempMax + 1) * sizeof(int));
    tempReg = (int *)malloc((size_t)(tempMax + 1) * sizeof(int));
    if (!tempLast || !tempDef || !tempReg) {
        perror("asmgen");
        exit(EXIT_FAILURE);
    }
    for (i = 0; i <= tempMax; i++) {
        tempLast[i] = -1;
        tempDef[i] = -1;
        tempReg[i] = -1;
    }
    for (i = 0; i < NT; i++)
        regOwner[i] = -1;

    for (qq = q, i = 0; qq; qq = qq->next, i++) {
        int extra = !strcmp(qq->op, "LCD_MODE") ? 2 :
                    !strcmp(qq->op, "LCD_ID") ? 1 : 0;
        noteUse(qq->arg1, i + extra);
        noteUse(qq->arg2, i);
        noteUse(qq->result, i);
    }
}

static void allocFail(const char *what)
{
    fprintf(stderr, "[asmgen] %s: mais de %d temporarios vivos em %s\n",
            what, NT, currentFunction);
    exit(EXIT_FAILURE);
}

/* tN → $tK. A primeira aparição é a definição e toma um registrador livre. */
static const char *mapT(const char *name)
{
    int id = tempId(name);
    int k;

    if (id < 0) return name;
    if (tempReg[id] >= 0) return T[tempReg[id]];
    for (k = 0; k < NT; k++) {
        if (regOwner[k] < 0 && !(scratchMask & (1 << k))) {
            regOwner[k] = id;
            tempReg[id] = k;
            return T[k];
        }
    }
    allocFail("temporario");
    return name;
}

static void releaseDead(void)
{
    int k;
    for (k = 0; k < NT; k++) {
        int id = regOwner[k];
        if (id >= 0 && tempLast[id] <= quadIndex) {
            regOwner[k] = -1;
            tempReg[id] = -1;
        }
    }
}

/* Rascunho de uma quádrupla: livre de temporário vivo e de outro rascunho. */
static const char *scratch(void)
{
    int k;
    for (k = 0; k < NT; k++) {
        if (regOwner[k] < 0 && !(scratchMask & (1 << k))) {
            scratchMask |= 1 << k;
            return T[k];
        }
    }
    allocFail("rascunho");
    return T[0];
}

/* Temporários vivos através de cada CALL da função; o máximo vira slots
 * fixos no frame, abaixo dos locais. */
static int countSpillSlots(const Quadruple *funQuad, int funIndex)
{
    const Quadruple *qq;
    int idx = funIndex;
    int most = 0;

    for (qq = funQuad; qq && strcmp(qq->op, "END"); qq = qq->next, idx++) {
        int id, live = 0;
        if (strcmp(qq->op, "CALL"))
            continue;
        for (id = 0; id <= tempMax; id++) {
            if (tempDef[id] >= 0 && tempDef[id] < idx && tempLast[id] > idx)
                live++;
        }
        if (live > most)
            most = live;
    }
    return most;
}

static int isNumericLiteral(const char *s)
{
    if (!s || !*s) return 0;
    if (*s == '-' || *s == '+') ++s;
    if (!*s) return 0;
    while (*s) {
        if (!isdigit((unsigned char)*s)) return 0;
        ++s;
    }
    return 1;
}

static int lookupMemloc(const char *name)
{
    int loc;

    if (!name || !*name) return -1;
    if (isNumericLiteral(name)) return atoi(name);

    loc = st_lookup((char *)name, (char *)currentFunction);
    if (loc >= 0) return loc;

    return st_lookup((char *)name, "global");
}

static void resolveMemOperand(const char *name, char *buf, size_t bufSize)
{
    int loc = lookupMemloc(name);
    if (loc >= 0) snprintf(buf, bufSize, "%d", loc);
    else snprintf(buf, bufSize, "%s", name);
}

/* Retorna índice do parâmetro (0..paramCount-1) ou -1 se não for parâmetro da função atual */
static int getParamIndex(const char *name)
{
    int i;
    if (!name || paramCount <= 0) return -1;
    for (i = 0; i < paramCount; i++)
        if (paramNames[i] && strcmp(paramNames[i], name) == 0)
            return i;
    return -1;
}

/* 0($fp)=old $fp, 1($fp)=$ra, 2($fp)=último parâmetro, (1+N)($fp)=primeiro */
static int paramOffset(int pidx)
{
    return 1 + paramCount - pidx;
}

static int lookupLocalOffset(const char *name, int *off)
{
    int i;
    if (!name || !off) return 0;
    for (i = 0; i < localCount; i++) {
        if (localNames[i] && strcmp(localNames[i], name) == 0) {
            *off = localOffsets[i];
            return 1;
        }
    }
    return 0;
}

/* Percorre ALLOC até END e reserva palavras com offsets negativos em $fp. */
static void collectFrame(const Quadruple *funQuad)
{
    const Quadruple *qq;
    localCount = 0;
    frameLocalsSize = 0;
    if (!funQuad) return;

    for (qq = funQuad->next; qq && strcmp(qq->op, "END"); qq = qq->next) {
        int size = 1;
        if (strcmp(qq->op, "ALLOC"))
            continue;
        if (!strcmp(qq->arg2, "global"))
            continue;
        if (qq->result[0] && strcmp(qq->result, "-") && isNumericLiteral(qq->result)) {
            size = atoi(qq->result);
            if (size < 1) size = 1;
        }
        if (localCount >= MAX_LOCALS)
            continue;
        frameLocalsSize += size;
        localNames[localCount] = qq->arg1;
        localOffsets[localCount] = -frameLocalsSize;
        localCount++;
    }
}

static void resetFrame(void)
{
    localCount = 0;
    frameLocalsSize = 0;
    memset((void *)localNames, 0, sizeof(localNames));
    memset(localOffsets, 0, sizeof(localOffsets));
}

static void emitPrologue(FILE *o)
{
    /* Frame: 0($fp)=old $fp, 1($fp)=$ra, 2($fp)..=params; locais em offsets negativos */
    fprintf(o, "    addi $sp,$sp,-1\n");
    fprintf(o, "    sw   $ra,0($sp)\n");
    fprintf(o, "    addi $sp,$sp,-1\n");
    fprintf(o, "    sw   $fp,0($sp)\n");
    fprintf(o, "    add  $fp,$sp,$zero\n");
    if (frameLocalsSize > 0)
        fprintf(o, "    addi $sp,$sp,-%d\n", frameLocalsSize);
}

static void emitEpilogue(FILE *o)
{
    fprintf(o, "    add  $sp,$fp,$zero\n");
    fprintf(o, "    lw   $fp,0($sp)\n");
    fprintf(o, "    addi $sp,$sp,1\n");
    fprintf(o, "    lw   $ra,0($sp)\n");
    fprintf(o, "    addi $sp,$sp,1\n");
    fprintf(o, "    jr   $ra\n");
}

static void emitLoad(FILE *o, const char *rd, const char *name)
{
    int pidx = getParamIndex(name);
    int off;
    if (pidx >= 0) {
        fprintf(o, "    lw   %s,%d($fp)\n", rd, paramOffset(pidx));
        return;
    }
    if (lookupLocalOffset(name, &off)) {
        fprintf(o, "    lw   %s,%d($fp)\n", rd, off);
        return;
    }
    {
        char memOp[32];
        resolveMemOperand(name, memOp, sizeof(memOp));
        fprintf(o, "    lw   %s,%s($gp)\n", rd, memOp);
    }
}

static void emitStore(FILE *o, const char *rs, const char *name)
{
    int pidx = getParamIndex(name);
    int off;
    if (pidx >= 0) {
        fprintf(o, "    sw   %s,%d($fp)\n", rs, paramOffset(pidx));
        return;
    }
    if (lookupLocalOffset(name, &off)) {
        fprintf(o, "    sw   %s,%d($fp)\n", rs, off);
        return;
    }
    {
        char memOp[32];
        resolveMemOperand(name, memOp, sizeof(memOp));
        fprintf(o, "    sw   %s,%s($gp)\n", rs, memOp);
    }
}

/* Monta {pid[3:0], id[9:0], mode[7:0]} e grava em 4091. A escrita zera o ack, salvo
 * um Enter ainda não lido quando o modo não muda. */
static void emitLcdShow(FILE *o, const char *mode, const char *id, const char *pid)
{
    const char *m = scratch();
    const char *i = scratch();
    const char *p = scratch();
    const char *w = scratch();

    fprintf(o, "    andi %s,%s,255\n", m, mode);
    fprintf(o, "    andi %s,%s,1023\n", i, id);
    fprintf(o, "    sl   %s,%s,8\n", i, i);
    fprintf(o, "    or   %s,%s,%s\n", w, m, i);
    fprintf(o, "    andi %s,%s,15\n", p, pid);
    fprintf(o, "    sl   %s,%s,18\n", p, p);
    fprintf(o, "    or   %s,%s,%s\n", w, w, p);
    fprintf(o, "    sw   %s,%d($zero)\n", w, DISP_CTX);
}

/* Bits 31:28 do display_ctx são 0, então o SR aritmético equivale ao lógico. */
static void emitLcdField(FILE *o, const char *dst, int shamt, int mask)
{
    const char *tmp = scratch();
    fprintf(o, "    lw   %s,%d($zero)\n", tmp, DISP_CTX);
    fprintf(o, "    sr   %s,%s,%d\n", dst, tmp, shamt);
    fprintf(o, "    andi %s,%s,%d\n", dst, dst, mask);
}

/* Transfere um setor via MMIO (cmd 1=RAM, 2=IMEM, 3=RAM→HD). 0=done, 1=error. */
static void emitHdTransfer(FILE *o, const char *sectorReg, const char *addrReg,
                           const char *dst, int cmd)
{
    const char *cmdReg = scratch();
    const char *statusReg = scratch();
    const char *cmpReg = scratch();
    int lab = asmLabNum++;

    fprintf(o, "    sw   %s,%d($zero)\n", sectorReg, HD_SECTOR);
    fprintf(o, "    sw   %s,%d($zero)\n", addrReg, HD_ADDR);
    fprintf(o, "    addi %s,$zero,%d\n", cmdReg, cmd);
    fprintf(o, "    sw   %s,%d($zero)\n", cmdReg, HD_CMD);
    fprintf(o, ".L_hd_poll_%d:\n", lab);
    fprintf(o, "    lw   %s,%d($zero)\n", statusReg, HD_STATUS);
    fprintf(o, "    addi %s,$zero,%d\n", cmpReg, HD_STATUS_BUSY);
    fprintf(o, "    beq  %s,%s,.L_hd_poll_%d\n", statusReg, cmpReg, lab);
    /* Sobram idle 0, done 2 e erro 3. Somado 3, o bit 1 só é 0 no done. */
    fprintf(o, "    addi %s,%s,3\n", dst, statusReg);
    fprintf(o, "    sr   %s,%s,1\n", dst, dst);
    fprintf(o, "    andi %s,%s,1\n", dst, dst);
}

static const char *ctxRegs[] = {
    "$v0",
    "$t0", "$t1", "$t2", "$t3", "$t4",
    "$t5", "$t6", "$t7", "$t8", "$t9",
    "$gp", "$sp", "$fp", "$ra",
    "$hi", "$lo"
};
#define NCTX 17

/* O hardware desvia toda trap para a palavra 3, logo após o j main. $1 é o
 * único registrador livre: o programa de usuário nunca o usa. */
static void emitTrapRoutine(FILE *o)
{
    int i;

    fprintf(o, "_trap:\n");
    for (i = 0; i < NCTX; i++)
        fprintf(o, "    sw   %s,%d($zero)\n", ctxRegs[i], UCTX_V0 + i);
    fprintf(o, "    lw   $1,%d($zero)\n", PC_LOAD);
    fprintf(o, "    sw   $1,%d($zero)\n", UCTX_PC);
    fprintf(o, "    lw   $1,%d($zero)\n", KRET);
    fprintf(o, "    jr   $1\n");
    fprintf(o, "_resume:\n");
    fprintf(o, "    sw   $ra,%d($zero)\n", KRET);
    for (i = 0; i < NCTX; i++)
        fprintf(o, "    lw   %s,%d($zero)\n", ctxRegs[i], UCTX_V0 + i);
    fprintf(o, "    lw   $1,%d($zero)\n", UCTX_PC);
    fprintf(o, "    sw   $1,%d($zero)\n", PC_LOAD);
    /* Só chega aqui se o PC salvo não estiver na folha. */
    fprintf(o, "    hlt\n");
}

/* _resume troca todos os registradores, então o kernel inteiro é guardado. */
static void emitDispatch(FILE *o)
{
    int i;

    for (i = 0; i < NCTX; i++)
        fprintf(o, "    sw   %s,%d($zero)\n", ctxRegs[i], KCTX_V0 + i);
    fprintf(o, "    jal  _resume\n");
    for (i = 0; i < NCTX; i++)
        fprintf(o, "    lw   %s,%d($zero)\n", ctxRegs[i], KCTX_V0 + i);
}

static int usesDispatch(const Quadruple *q)
{
    for (; q; q = q->next)
        if (!strcmp(q->op, "DISPATCH"))
            return 1;
    return 0;
}

/* Parâmetro-vetor: carrega o ponteiro. Local: $fp+off. Global: $gp+memloc. */
static void emitBaseAddr(FILE *o, const char *rd, const char *name)
{
    int pidx = getParamIndex(name);
    int off;
    if (pidx >= 0) {
        fprintf(o, "    lw   %s,%d($fp)\n", rd, paramOffset(pidx));
        return;
    }
    if (lookupLocalOffset(name, &off)) {
        fprintf(o, "    addi %s,$fp,%d\n", rd, off);
        return;
    }
    {
        int loc = lookupMemloc(name);
        if (loc >= 0)
            fprintf(o, "    addi %s,$gp,%d\n", rd, loc);
        else
            fprintf(o, "    # base %s not found\n", name);
    }
}

static int countFunctionArgs(const Quadruple *q)
{
    int count = 0;
    const Quadruple *qq = q;

    while (qq && strcmp(qq->op, "END")) {
        if (!strcmp(qq->op, "ARG"))
            count++;
        qq = qq->next;
    }

    return count;
}

/* ---------------- Pilha de argumentos ---------------- */
static int argBytes = 0;
static void pushArg(FILE *o, const char *r)
{
    if (!r || r[0] == '\0') return;

    fprintf(o,"    addi $sp,$sp,-1\n");
    fprintf(o,"    sw   %s,0($sp)\n", r);
    argBytes += 1;
}

static void popArgCount(FILE *o, int count)
{
    if (count <= 0) return;
    if (count > argBytes) count = argBytes;
    if (count <= 0) return;

    fprintf(o, "    addi $sp,$sp,%d\n", count);
    argBytes -= count;
}

static void emitFunctionExit(FILE *o, const char *retReg)
{
    if (retReg && retReg[0] != '\0' && strcmp(retReg, "-"))
        fprintf(o, "    add  $v0,%s,$zero\n", retReg);

    if (!strcmp(currentFunction, "main")) {
        fprintf(o, "    hlt\n");
        return;
    }

    emitEpilogue(o);
}

static int findLabelInFunction(Quadruple **body, int bodyCount, const char *label)
{
    int i;

    if (!label || !*label) return -1;

    for (i = 0; i < bodyCount; i++) {
        if (!strcmp(body[i]->op, "LAB") && !strcmp(body[i]->arg1, label))
            return i;
    }

    return -1;
}

static int getFlowSuccessors(Quadruple **body, int bodyCount, int idx, int succ[2])
{
    Quadruple *qq = body[idx];
    int n = 0;

    succ[0] = -1;
    succ[1] = -1;

    if (!strcmp(qq->op, "RET") || !strcmp(qq->op, "END") || !strcmp(qq->op, "HALT"))
        return 0;

    if (!strcmp(qq->op, "GOTO")) {
        int target = findLabelInFunction(body, bodyCount, qq->arg1);
        if (target >= 0) succ[n++] = target;
        return n;
    }

    if (!strcmp(qq->op, "IFF") || !strcmp(qq->op, "BNE")) {
        int target;

        if (idx + 1 < bodyCount)
            succ[n++] = idx + 1;

        target = findLabelInFunction(body, bodyCount, qq->arg2);
        if (target >= 0 && (n == 0 || succ[0] != target))
            succ[n++] = target;

        return n;
    }

    if (idx + 1 < bodyCount)
        succ[n++] = idx + 1;

    return n;
}

static int functionEndIsReachable(Quadruple *funQuad)
{
    Quadruple *qq;
    Quadruple **body;
    int *visited;
    int *stack;
    int bodyCount = 0;
    int endIdx = -1;
    int top = 0;
    int i;

    if (!funQuad || !funQuad->next) return 0;

    for (qq = funQuad->next; qq; qq = qq->next) {
        bodyCount++;
        if (!strcmp(qq->op, "END"))
            break;
    }

    if (bodyCount == 0 || !qq || strcmp(qq->op, "END"))
        return 0;

    body = (Quadruple **)malloc((size_t)bodyCount * sizeof(*body));
    visited = (int *)calloc((size_t)bodyCount, sizeof(*visited));
    stack = (int *)malloc((size_t)bodyCount * sizeof(*stack));
    if (!body || !visited || !stack) {
        perror("functionEndIsReachable");
        free(body);
        free(visited);
        free(stack);
        exit(EXIT_FAILURE);
    }

    qq = funQuad->next;
    for (i = 0; i < bodyCount; i++, qq = qq->next) {
        body[i] = qq;
        if (!strcmp(qq->op, "END"))
            endIdx = i;
    }

    stack[top++] = 0;
    while (top > 0) {
        int idx = stack[--top];
        int succ[2];
        int nSucc;
        int j;

        if (idx < 0 || idx >= bodyCount || visited[idx])
            continue;

        visited[idx] = 1;
        if (idx == endIdx)
            break;

        nSucc = getFlowSuccessors(body, bodyCount, idx, succ);
        for (j = 0; j < nSucc; j++) {
            if (succ[j] >= 0 && succ[j] < bodyCount && !visited[succ[j]])
                stack[top++] = succ[j];
        }
    }

    i = (endIdx >= 0) ? visited[endIdx] : 0;
    free(body);
    free(visited);
    free(stack);
    return i;
}

/* Os vivos vão para slots fixos do frame ($fp não muda na chamada) e
 * voltam depois do jal. Só os argumentos desta chamada saem da pilha:
 * em f(g(x), y) o primeiro argumento de f já está empilhado. */
static void emitCall(FILE *o, const Quadruple *q, const char *rd)
{
    int saved[NT];
    int nSaved = 0;
    int resultId = tempId(q->result);
    int k;

    for (k = 0; k < NT; k++) {
        if (regOwner[k] >= 0 && regOwner[k] != resultId) {
            fprintf(o, "    sw   %s,%d($fp)\n", T[k], spillBase - nSaved);
            saved[nSaved++] = k;
        }
    }
    fprintf(o, "    jal  %s\n", q->arg1);
    popArgCount(o, atoi(q->arg2));
    for (k = 0; k < nSaved; k++)
        fprintf(o, "    lw   %s,%d($fp)\n", T[saved[k]], spillBase - k);
    if (resultId >= 0)
        fprintf(o, "    add  %s,$v0,$zero\n", rd);
}

/* ============================================================ */
void asmGen(Quadruple *q, const char *asmFile)
{
    FILE *o = fopen(asmFile, "w");
    if (!o) {
        perror(asmFile);
        exit(EXIT_FAILURE);
    }

    fprintf(o, "# Assembly gerado automaticamente\n.text\n.globl main\n");
    /* PC=0 no .s; o encoder prefixa um NOP com o tamanho no .txt. */
    /* Não cair na primeira FUN (gcd/minloc). */
    if (targetOsUser) {
        fprintf(o, "    addi $gp,$zero,%d\n", USER_GP);
        fprintf(o, "    addi $sp,$zero,%d\n", USER_SP);
    } else {
        fprintf(o, "    addi $sp,$zero,%d\n", STACK_TOP);
    }
    fprintf(o, "    j    main\n");
    if (usesDispatch(q))
        emitTrapRoutine(o);

    scanTemps(q);
    for (quadIndex = 0; q; q = q->next, quadIndex++) {
        const char *op = q->op;
        scratchMask = 0;

        /* ---------- Labels ---------- */
        if (!strcmp(op, "LAB")) {
            fprintf(o, "%s:\n", q->arg1);
            continue;
        }

        /* ---------- Função ---------- */
        if(!strcmp(op,"FUN")){
            fprintf(o,"%s:\n", q->arg2);   /* arg2 = nome da função */
            currentArgIndex = 0;
            currentFunctionArgCount = countFunctionArgs(q->next);
            paramCount = currentFunctionArgCount;
            currentFunction = q->arg2;
            currentFunctionEndReachable = functionEndIsReachable(q);
            argBytes = 0;
            memset((void *)paramNames, 0, sizeof(paramNames));
            collectFrame(q);
            spillBase = -(frameLocalsSize + 1);
            frameLocalsSize += countSpillSlots(q, quadIndex);
            emitPrologue(o);
            continue;
        }

        /* ---------- Parâmetro de função: só registrar nome; acesso via $fp ---------- */
        if (!strcmp(op, "ARG")) {
            if (currentArgIndex < MAX_PARAMS)
                paramNames[currentArgIndex] = q->arg2;  /* arg2 = nome do parâmetro */
            currentArgIndex++;
            continue;
        }

        /* ponteiros de registradores ------------------------ */
        const char *r1 = mapT(q->arg1);
        const char *r2 = mapT(q->arg2);
        const char *rd = mapT(q->result);

        /* ---------- ALU (R‑type) ---------- */
        if (!strcmp(op, "ADD"))       fprintf(o, "    add  %s,%s,%s\n", rd, r1, r2);
        else if (!strcmp(op, "SUB"))  fprintf(o, "    sub  %s,%s,%s\n", rd, r1, r2);
        /* MUL/DIV: escreve em High/Low; copiamos Low para rd */
        else if (!strcmp(op, "MUL")) {
            fprintf(o, "    mult %s,%s\n", r1, r2);
            fprintf(o, "    move %s,$lo\n", rd);
        }
        else if (!strcmp(op, "DIV")) {
            fprintf(o, "    div  %s,%s\n", r1, r2);
            fprintf(o, "    move %s,$lo\n", rd);
        }
        else if (!strcmp(op, "AND"))  fprintf(o, "    and  %s,%s,%s\n", rd, r1, r2);
        else if (!strcmp(op, "OR"))   fprintf(o, "    or   %s,%s,%s\n", rd, r1, r2);
        else if (!strcmp(op, "XOR"))  fprintf(o, "    xor  %s,%s,%s\n", rd, r1, r2);
        else if (!strcmp(op, "SR"))   fprintf(o, "    sr   %s,%s,%s\n", rd, r1, r2);
        else if (!strcmp(op, "SL"))   fprintf(o, "    sl   %s,%s,%s\n", rd, r1, r2);
        else if (!strcmp(op, "SLT"))  fprintf(o, "    slt  %s,%s,%s\n", rd, r1, r2);
        else if (!strcmp(op, "NOT"))  fprintf(o, "    not  %s,%s\n", rd, r1);
        else if (!strcmp(op, "MOVE")) fprintf(o, "    move %s,%s\n", rd, r1);
        /* Comparações: resultado 0/1 em rd */
        else if (!strcmp(op, "EQUAL") || !strcmp(op, "EQ")) {
            int lab = asmLabNum++;
            fprintf(o, "    sub  %s,%s,%s\n", rd, r1, r2);
            fprintf(o, "    beq  %s,$zero,.L_eq_%d\n", rd, lab);
            fprintf(o, "    addi %s,$zero,0\n", rd);
            fprintf(o, "    j    .L_eq_%d\n", lab + 1);
            fprintf(o, ".L_eq_%d:\n", lab);
            fprintf(o, "    addi %s,$zero,1\n", rd);
            fprintf(o, ".L_eq_%d:\n", lab + 1);
            asmLabNum++;
        }
        else if (!strcmp(op, "NEQ")) {
            int lab = asmLabNum++;
            fprintf(o, "    sub  %s,%s,%s\n", rd, r1, r2);
            fprintf(o, "    beq  %s,$zero,.L_ne_%d\n", rd, lab);
            fprintf(o, "    addi %s,$zero,1\n", rd);
            fprintf(o, "    j    .L_ne_%d\n", lab + 1);
            fprintf(o, ".L_ne_%d:\n", lab);
            fprintf(o, "    addi %s,$zero,0\n", rd);
            fprintf(o, ".L_ne_%d:\n", lab + 1);
            asmLabNum++;
        }
        else if (!strcmp(op, "LT"))   fprintf(o, "    slt  %s,%s,%s\n", rd, r1, r2);
        else if (!strcmp(op, "GT"))   fprintf(o, "    slt  %s,%s,%s\n", rd, r2, r1);
        else if (!strcmp(op, "LTE")) {
            const char *tmp = scratch();
            fprintf(o, "    slt  %s,%s,%s\n", tmp, r2, r1);
            fprintf(o, "    addi %s,$zero,1\n", rd);
            fprintf(o, "    sub  %s,%s,%s\n", rd, rd, tmp);
        }
        else if (!strcmp(op, "GTE")) {
            const char *tmp = scratch();
            fprintf(o, "    slt  %s,%s,%s\n", tmp, r1, r2);
            fprintf(o, "    addi %s,$zero,1\n", rd);
            fprintf(o, "    sub  %s,%s,%s\n", rd, rd, tmp);
        }

        /* ---------- Imediatos (I‑type) ---------- */
        else if (!strcmp(op, "ADDI")) fprintf(o, "    addi %s,%s,%s\n", rd, r1, q->arg2);
        else if (!strcmp(op, "ANDI")) fprintf(o, "    andi %s,%s,%s\n", rd, r1, q->arg2);
        else if (!strcmp(op, "ORI"))  fprintf(o, "    ori  %s,%s,%s\n", rd, r1, q->arg2);
        /* SUBI/MULI/DIVI não são comuns em MIPS‑like; se existir opcode próprio, adicione aqui. */

        /* ---------- Atribuição pura ---------- */
        else if (!strcmp(op, "ASSIGN")) {
            if (q->arg1[0] == 't' || q->arg1[0] == '$')
                fprintf(o, "    add  %s,%s,$zero\n", rd, r1);
            else
                fprintf(o, "    addi %s,$zero,%s\n", rd, q->arg1);
        }

        /* ---------- Memória ---------- */
        else if (!strcmp(op, "LOAD")) {
            emitLoad(o, rd, q->arg1);
        }
        else if (!strcmp(op, "STORE")) {
            emitStore(o, r1, q->result);
        }

        /* Vetor: parâmetro (ponteiro em $fp), local ($fp+off) ou global ($gp+memloc) */
        else if (!strcmp(op, "LOADV")) {
            const char *arrName = q->arg1;
            const char *idxReg = mapT(q->arg2);
            const char *baseReg = scratch();
            const char *addrReg = scratch();
            emitBaseAddr(o, baseReg, arrName);
            fprintf(o, "    add  %s,%s,%s\n", addrReg, baseReg, idxReg);
            fprintf(o, "    lw   %s,0(%s)\n", rd, addrReg);
        }
        else if (!strcmp(op, "STOREV")) {
            const char *arrName = q->result;
            const char *idxReg = mapT(q->arg2);
            const char *baseReg = scratch();
            const char *addrReg = scratch();
            emitBaseAddr(o, baseReg, arrName);
            fprintf(o, "    add  %s,%s,%s\n", addrReg, baseReg, idxReg);
            fprintf(o, "    sw   %s,0(%s)\n", r1, addrReg);
        }

        /* Endereço de vetor/variável */
        else if (!strcmp(op, "ADDR")) {
            emitBaseAddr(o, rd, q->arg1);
        }

        /* ---------- Controle de fluxo ---------- */
        else if (!strcmp(op, "IFF"))  fprintf(o, "    beq  %s,$zero,%s\n", r1, q->arg2);
        else if (!strcmp(op, "BNE"))  fprintf(o, "    bne  %s,$zero,%s\n", r1, q->arg2);
        else if (!strcmp(op, "GOTO")) fprintf(o, "    j    %s\n", q->arg1);

        /* ---------- Funções ---------- */
        else if (!strcmp(op, "PARAM")) {
            pushArg(o, r1);
        }
        else if(!strcmp(op,"ARGS"))
            fprintf(o,"    # %s\n", op);
        else if(!strcmp(op,"END")) {
            fprintf(o,"    # END %s\n", currentFunction);
            if (currentFunctionEndReachable) {
                emitFunctionExit(o, NULL);
                if (!strcmp(currentFunction, "main"))
                    mainExitEmitted = 1;
            }
            currentFunction = "global";
            currentFunctionEndReachable = 1;
            currentArgIndex = 0;
            currentFunctionArgCount = 0;
            paramCount = 0;
            argBytes = 0;
            resetFrame();
        }
        else if(!strcmp(op,"ALLOC"))
            continue;
        else if(!strcmp(op,"NOOP"))
            fprintf(o,"    nop\n");
        else if (!strcmp(op, "CALL"))
            emitCall(o, q, rd);
        /* IN e OUT sempre por $v0: em modo usuário o kernel entrega e lê o
         * valor na posição de $v0 do contexto. */
        else if (!strcmp(op, "CALL_I")) {
            fprintf(o, "    in   $v0\n");
            fprintf(o, "    add  %s,$v0,$zero\n", rd);
        }
        else if (!strcmp(op, "CALL_O")) {
            fprintf(o, "    add  $v0,%s,$zero\n", r1);
            fprintf(o, "    out  $v0\n");
            popArgCount(o, 1);
        }
        else if (!strcmp(op, "HDLOAD"))
            emitHdTransfer(o, r1, r2, rd, HD_CMD_LOAD);
        else if (!strcmp(op, "HDROM"))
            emitHdTransfer(o, r1, r2, rd, HD_CMD_ROM);
        else if (!strcmp(op, "HDSTORE"))
            emitHdTransfer(o, r1, r2, rd, HD_CMD_STORE);
        else if (!strcmp(op, "LCD_MODE"))
            lcdModeReg = r1;
        else if (!strcmp(op, "LCD_ID"))
            lcdIdReg = r1;
        else if (!strcmp(op, "LCD_PID"))
            emitLcdShow(o, lcdModeReg, lcdIdReg, r1);
        else if (!strcmp(op, "LCDACK"))
            emitLcdField(o, rd, 27, 1);
        else if (!strcmp(op, "LCDSEL"))
            emitLcdField(o, rd, 22, 31);
        else if (!strcmp(op, "MEMREAD"))
            fprintf(o, "    lw   %s,0(%s)\n", rd, r1);
        else if (!strcmp(op, "MEMWRITE"))
            fprintf(o, "    sw   %s,0(%s)\n", r2, r1);
        else if (!strcmp(op, "DISPATCH"))
            emitDispatch(o);

        else if (!strcmp(op, "RET")) {
            emitFunctionExit(o, strcmp(q->arg1, "-") ? r1 : NULL);
            if (!strcmp(currentFunction, "main"))
                mainExitEmitted = 1;
        }

        /* ---------- Fim de programa ---------- */
        else if (!strcmp(op, "HALT")) {
            if (!mainExitEmitted)
                fprintf(o, "    hlt\n");
        }

        /* ---------- NOP explícito ---------- */
        else if (!strcmp(op, "NOP"))   fprintf(o, "    nop\n");

        /* ---------- Não reconhecido ---------- */
        else {
            fprintf(o, "    # op %s nao implementado\n", op);
        }

        releaseDead();
    }

    fclose(o);
}
