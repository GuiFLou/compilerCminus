/* main.c – CLI aprimorada com suporte a --txt
 * Compilador C‑ → MIPS‑Lite
 * Nilton, 2025
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "globals.h"

#include "util.h"
#include "parse.h"
#include "analyze.h"
#include "cgen.h"

/* ---------------------- variáveis globais ---------------------- */
int lineno = 0;
FILE *source;
FILE *listing;

/* flags de tracing */
int TraceScan    = TRUE;
int TraceParse   = TRUE;
int TraceAnalyze = TRUE;

int Error = FALSE;

/* ---------------------- protótipos ----------------------------- */
int targetOsUser = 0;

static void usage(const char *prog) {
    fprintf(stderr,"usage: %s [--txt] [--target=os-user] <file[.cms]>\n", prog);
}

/* ---------------------- função principal ----------------------- */
int main(int argc, char *argv[]) {
    int outTxt = 0;      /* flag --txt */
    char *inPath = NULL; /* arquivo de entrada */

    /* --- parse de argumentos simples --- */
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--txt") == 0) {
            outTxt = 1;
        } else if (strcmp(argv[i], "--target=os-user") == 0) {
            targetOsUser = 1;
        } else if (!strncmp(argv[i], "--target=", 9)) {
            fprintf(stderr, "alvo desconhecido: %s\n", argv[i]);
            usage(argv[0]);
            return 1;
        } else if (!inPath) {
            inPath = argv[i];
        } else {
            usage(argv[0]);
            return 1;
        }
    }

    if (!inPath) {
        usage(argv[0]);
        return 1;
    }

    /* cria nome do arquivo .cms se não tiver extensão */
    char pgm[260];
    strncpy(pgm, inPath, sizeof(pgm) - 1);
    pgm[sizeof(pgm) - 1] = '\0';
    if (strchr(pgm, '.') == NULL) strcat(pgm, ".cms");

    /* abre fonte */
    source = fopen(pgm, "r");
    if (!source) {
        fprintf(stderr, "File %s not found\n", pgm);
        return 1;
    }

    listing = stdout;
    fprintf(listing, "\nC- COMPILATION: %s\n", pgm);

    /* ---------------------- FRONT‑END ---------------------- */
    TreeNode *syntaxTree = parse();
    if (TraceParse) {
        fprintf(listing, "\nSyntax tree:\n");
        printTree(syntaxTree);
    }

    if (!Error) {
        if (TraceAnalyze) fprintf(listing, "\nBuilding Symbol Table...\n");
        buildSymtab(syntaxTree);
        if (TraceAnalyze) fprintf(listing, "\nChecking Types...\n");
        typeCheck(syntaxTree);
        if (TraceAnalyze) fprintf(listing, "\nType Checking Finished\n");
    }

    if (!Error) {
        /* gera nome‑base (sem extensão) */
        char base[260];
        strncpy(base, pgm, sizeof(base) - 1);
        base[sizeof(base) - 1] = '\0';
        char *dot = strrchr(base, '.');
        if (dot) *dot = '\0';

        /* codeGen deve produzir também <base>.mem */
        if (codeGen(syntaxTree, base) != 0) {
            fprintf(stderr, "Falha ao gerar o binário de %s\n", pgm);
            fclose(source);
            return 1;
        }

        /* se --txt, renomeia <base>.mem → <base>.txt */
        if (outTxt) {
            char memName[264], txtName[264];
            snprintf(memName, sizeof(memName), "%s.mem", base);
            snprintf(txtName, sizeof(txtName), "%s.txt", base);
            if (rename(memName, txtName) != 0) {
                perror("rename .mem → .txt");
                fclose(source);
                return 1;
            }
        }
    }

    fclose(source);
    return Error ? 1 : 0;
}