#ifndef GLOBALS_H
#define GLOBALS_H

#include <stdio.h>
#include "arvore.h"

#ifdef __cplusplus
extern "C" {
#endif

/* variavel global de contagem de linha */
extern int linecount;
extern int erros_sintaticos;

/* arquivo de entrada */
extern FILE *source;

/* raiz da AST*/
extern No *raiz_ast;

/* funcoes do flex/bison */
int yylex(void);
int yyparse(void);
void yyerror(const char *s);

/* variaveis do flex */
extern char *yytext;
extern FILE *yyin;

extern int sintError;

#ifdef __cplusplus
}
#endif

#endif
