#ifndef _GLOBALS_H_
#define _GLOBALS_H_

#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>


#ifndef YYPARSER

#include "Parser.tab.h"

#endif


#ifndef FALSE
#define FALSE 0
#endif

#ifndef TRUE
#define TRUE 1
#endif

extern FILE* source; /* source code text file */
extern FILE* listing; /* listing output text file */

typedef int TokenType;

extern int lineno; /* source line number for listing */

/**************************************************/
/***********   Syntax tree for parsing ************/
/**************************************************/

typedef enum 
{
    StmtK, ExpK
} NodeKind;

typedef enum
{
    IfK, whileK, AssignK, variableK, functionK, callK, returnK
} StmtKind;

typedef enum 
{
    OpK, ConstK, IdK, vectorK, typeK
} ExpKind;

/* ExpType is used for type checking */
typedef enum 
{
    voidK, integerK, booleanK
} ExpType;

#define MAXCHILDREN 3


typedef struct treeNode
   { 
    struct treeNode * child[MAXCHILDREN];
    struct treeNode * sibling;
    int lineno;

    NodeKind nodekind;

    union 
    { 
        StmtKind stmt; 
        ExpKind exp;
    } kind;

    struct 
    { 
        TokenType op;
        int val;
        int len;
        char* name; 
        char* scope;
    } attr;

    ExpType type; /* for type checking of exps */
   } TreeNode;

/**************************************************/
/***********   Flags for tracing       ************/
/**************************************************/

extern int TraceScan;

extern int TraceParse;

extern int TraceAnalyze;

extern int Error;

/* 1 quando a CLI recebe --target=os-user. O alvo padrão permanece 0. */
extern int targetOsUser;
#endif
