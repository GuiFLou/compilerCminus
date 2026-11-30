/* analyze.c – analisador semântico */

#include "globals.h"
#include "symtab.h"
#include "analyze.h"

/******************* utilidades ************************/ 
static void typeError(TreeNode *t, char *message)
{
    fprintf(listing, "Type error at line %d: %s\n", t->lineno, message);
    Error = TRUE;
}

static ExpType typeDataToExpType(const char *typeData)
{
    if (!typeData) return integerK;
    if (strncmp(typeData, "void", 4) == 0) return voidK;
    if (strncmp(typeData, "integer", 7) == 0) return integerK;
    if (strncmp(typeData, "boolean", 7) == 0) return booleanK;
    return integerK;
}

static const char *expTypeName(ExpType type)
{
    switch (type) {
    case voidK:
        return "void";
    case booleanK:
        return "boolean";
    case integerK:
    default:
        return "integer";
    }
}

static const char *lookupDeclaredType(TreeNode *t)
{
    const char *declType = st_lookup_type(t->attr.name, t->attr.scope);
    if (!declType)
        declType = st_lookup_type(t->attr.name, "global");
    return declType;
}

static int countSiblings(TreeNode *t)
{
    int n = 0;
    for (; t; t = t->sibling)
        ++n;
    return n;
}

static int isHdBuiltin(const char *name)
{
    return name && (!strcmp(name, "loadHD") || !strcmp(name, "storeHD") ||
                    !strcmp(name, "loadROM"));
}

static int isLcdBuiltin(const char *name)
{
    return name && (!strcmp(name, "lcdshow") || !strcmp(name, "lcdack") ||
                    !strcmp(name, "lcdsel"));
}

static int isDispatchBuiltin(const char *name)
{
    return name && !strcmp(name, "dispatch");
}

static int isMemReadBuiltin(const char *name)
{
    return name && !strcmp(name, "mem_read");
}

static int isMemWriteBuiltin(const char *name)
{
    return name && !strcmp(name, "mem_write");
}

/* contador de endereços de variável */
static int location = 0;
static int dataUsed = 0;
#define USER_STACK_MARGIN 128

/* O backend guarda nomes em campos de 32 bytes. */
#define MAX_NAME_LEN 31

/* Aridade das funções do usuário, registrada na declaração. */
#define MAX_FUNCS 128
static const char *funcNames[MAX_FUNCS];
static int funcArity[MAX_FUNCS];
static int funcCount = 0;

static int paramCount(TreeNode *params)
{
    int n = 0;
    for (; params; params = params->sibling)
        if (params->child[0])
            ++n;
    return n;
}

static int lookupArity(const char *name)
{
    int i;
    for (i = 0; i < funcCount; i++)
        if (!strcmp(funcNames[i], name))
            return funcArity[i];
    return -1;
}

static int namedNode(TreeNode *t)
{
    if (t->nodekind == StmtK)
        return t->kind.stmt == variableK || t->kind.stmt == functionK ||
               t->kind.stmt == callK;
    return t->kind.exp == IdK || t->kind.exp == vectorK;
}

/******************* travessia genérica ****************/ 
static void traverse(TreeNode *t,
                     void (*preProc)(TreeNode *),
                     void (*postProc)(TreeNode *))
{
    if (!t) return;
    preProc(t);
    for (int i = 0; i < MAXCHILDREN; ++i)
        traverse(t->child[i], preProc, postProc);
    postProc(t);
    traverse(t->sibling, preProc, postProc);
}

static void nullProc(TreeNode *t) { (void)t; }

/******************* inserção na ST *******************/
static void insertNode(TreeNode *t)
{
    if (namedNode(t) && t->attr.name && strlen(t->attr.name) > MAX_NAME_LEN)
        typeError(t, "identifier longer than 31 characters");

    switch (t->nodekind) {
    case StmtK:
        switch (t->kind.stmt) {
        case variableK:
            if (st_lookup(t->attr.name, t->attr.scope) == -1 &&
                st_lookup(t->attr.name, "global") == -1) {
                if (t->attr.len > 0) {
                    st_insert(t->attr.name, t->lineno, location, t->attr.scope,
                              "vector", "integer");
                    location += t->attr.len;
                } else {
                    st_insert(t->attr.name, t->lineno, location++, t->attr.scope,
                              "variable", "integer");
                }
                if (location > dataUsed)
                    dataUsed = location;
            } else
                typeError(t, "Error 4: Invalid Declaration. Already declared.");
            break;
        case functionK:
            if (st_lookup(t->attr.name, t->attr.scope) == -1 &&
                st_lookup(t->attr.name, "global") == -1) {
                st_insert(t->attr.name, t->lineno, location++, t->attr.scope,
                           "function",
                           (t->type == integerK) ? "integer" : "void");
                if (funcCount < MAX_FUNCS) {
                    funcNames[funcCount] = t->attr.name;
                    funcArity[funcCount] = paramCount(t->child[0]);
                    funcCount++;
                } else
                    typeError(t, "more than 128 functions");
            } else
                typeError(t, "Error 4: Invalid Declaration. Already declared.");
            break;
        case callK:
            /* built-ins input/output/HD/LCD já estão na ST */
            if (st_lookup(t->attr.name, t->attr.scope) == -1 &&
                st_lookup(t->attr.name, "global") == -1)
                typeError(t, "Error 5: Invalid Call. It was not declared.");
            else {
                const char *declType = lookupDeclaredType(t);
                t->type = typeDataToExpType(declType);
                /* apenas anota a linha */
                st_insert(t->attr.name, t->lineno, 0, t->attr.scope, "call",
                          (char *)expTypeName(t->type));
                if (targetOsUser &&
                    (isHdBuiltin(t->attr.name) || isLcdBuiltin(t->attr.name) ||
                     isDispatchBuiltin(t->attr.name) || isMemReadBuiltin(t->attr.name) ||
                     isMemWriteBuiltin(t->attr.name)))
                    typeError(t, "os-user nao pode chamar HD, LCD, dispatch nem mem_read/mem_write");
                if (isHdBuiltin(t->attr.name) && countSiblings(t->child[0]) != 2)
                    typeError(t, "loadHD/storeHD/loadROM expects two integer arguments");
                if (!strcmp(t->attr.name, "lcdshow") && countSiblings(t->child[0]) != 3)
                    typeError(t, "lcdshow expects mode, id and pid");
                if (isDispatchBuiltin(t->attr.name) && countSiblings(t->child[0]) != 0)
                    typeError(t, "dispatch expects no arguments");
                if (isMemReadBuiltin(t->attr.name) && countSiblings(t->child[0]) != 1)
                    typeError(t, "mem_read expects one integer argument");
                if (isMemWriteBuiltin(t->attr.name) && countSiblings(t->child[0]) != 2)
                    typeError(t, "mem_write expects address and value");
                if ((!strcmp(t->attr.name, "lcdack") || !strcmp(t->attr.name, "lcdsel")) &&
                    countSiblings(t->child[0]) != 0)
                    typeError(t, "lcdack/lcdsel expect no arguments");
                if (!strcmp(t->attr.name, "input") && countSiblings(t->child[0]) != 0)
                    typeError(t, "input expects no arguments");
                if (!strcmp(t->attr.name, "output") && countSiblings(t->child[0]) != 1)
                    typeError(t, "output expects one integer argument");
                {
                    int arity = lookupArity(t->attr.name);
                    if (arity >= 0 && countSiblings(t->child[0]) != arity)
                        typeError(t, "wrong number of arguments");
                }
            }
            break;
        case returnK:
            break;
        default:
            break;
        }
        break;
    case ExpK:
        switch (t->kind.exp) {
        case IdK: {
            const char *idType = st_lookup_typeid(t->attr.name, t->attr.scope);
            if (!idType)
                idType = st_lookup_typeid(t->attr.name, "global");
            if (!idType)
                typeError(t, "Error 1: it was not declared");
            else if (!strcmp(idType, "function"))
                typeError(t, "function used as a variable");
            break;
        }
        case vectorK:
            if (st_lookup(t->attr.name, t->attr.scope) == -1 &&
                st_lookup(t->attr.name, "global") == -1)
                typeError(t, "Error 1: it was not declared");
            else if (st_lookup(t->attr.name, t->attr.scope) != -1)
                st_insert(t->attr.name, t->lineno, 0, t->attr.scope, "vector",
                           "integer");
            else
                /* Uso de vetor global: anota na declaração. Um símbolo novo
                 * no escopo da função gravaria memloc 0 e esconderia o endereço. */
                st_insert(t->attr.name, t->lineno, 0, "global", "vector",
                           "integer");
            break;
        default:
            break;
        }
        break;
    default:
        break;
    }
}

/******************* construção da ST *****************/
void buildSymtab(TreeNode *syntaxTree)
{
    symtabInit(); /* built-ins input/output/HD/LCD + reset */

    dataUsed = 0;
    funcCount = 0;
    traverse(syntaxTree, insertNode, nullProc);

    /* A janela tem 768 palavras; 128 ficam para a pilha. */
    if (targetOsUser && dataUsed > 768 - USER_STACK_MARGIN) {
        fprintf(listing,
                "os-user: dados estaticos ocupam %d palavras; o limite e %d "
                "(768 menos %d de pilha)\n",
                dataUsed, 768 - USER_STACK_MARGIN, USER_STACK_MARGIN);
        Error = TRUE;
    }

    if (st_lookup("main", "global") == -1) {
        fprintf(listing, "Error: main was not declared\n");
        Error = TRUE;
    }

    if (TraceAnalyze) {
        fprintf(listing, "\nSymbol table:\n\n");
        printSymTab(listing);
    }
}

/******************* verificação de tipos *************/
static int isVoidCall(TreeNode *e)
{
    return e && e->nodekind == StmtK && e->kind.stmt == callK &&
           typeDataToExpType(lookupDeclaredType(e)) == voidK;
}

/* Chamada void só vale como comando: em expressão, o valor seria lixo. */
static void checkValue(TreeNode *e)
{
    if (isVoidCall(e))
        typeError(e, "void value used in an expression");
}

static void checkNode(TreeNode *t)
{
    if (t->nodekind == ExpK && t->kind.exp == OpK) {
        checkValue(t->child[0]);
        checkValue(t->child[1]);
    }
    if (t->nodekind == ExpK && t->kind.exp == vectorK)
        checkValue(t->child[0]);

    switch (t->nodekind) {
    case StmtK:
        switch (t->kind.stmt) {
        case variableK:
            if (st_lookup(t->attr.name, t->attr.scope) == -1 &&
                st_lookup(t->attr.name, "global") == -1)
                typeError(t, "Error 1: it was not declared");
            break;
        case IfK:
        case whileK:
        case returnK:
            checkValue(t->child[0]);
            break;
        case AssignK:
            if (isVoidCall(t->child[1]))
                typeError(t->child[1], "assignment of void return");
            break;
        case callK: {
            TreeNode *a;
            for (a = t->child[0]; a; a = a->sibling)
                checkValue(a);
            break;
        }

        default:
            break;
        }
        break;
    default:
        break;
    }
}

void typeCheck(TreeNode *syntaxTree)
{
    traverse(syntaxTree, nullProc, checkNode);
}
