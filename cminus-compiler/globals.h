#ifndef GLOBALS_H
#define GLOBALS_H

#include <stdio.h>
#include "arvore.h"

#ifdef __cplusplus
extern "C" {
#endif

/* variavel global de contagem de linha */
extern int linecount;

/* contadores de erro (a analise semantica so roda se ambos forem 0) */
extern int erros_lexicos;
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

#ifdef __cplusplus
}
#endif

#endif