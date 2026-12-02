#ifndef SEMANTICO_H
#define SEMANTICO_H

#include "arvore.h"
#include "tabela.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int erros;
    int avisos;
} ResultadoSemantico;

/*
 * Analise semantica completa. A AST deve vir de uma analise sintatica SEM erros.
 *
 *   Passada 1: percorre a AST, preenche a tabela de simbolos (declaracoes), resolve
 *              cada uso (No->simbolo) e abre/fecha os blocos.
 *   Passada 2: usa No->simbolo para verificar tipos e demais regras, e grava o tipo
 *              inferido de cada expressao em No->tipo_dado.
 *
 * Erros e avisos sao impressos na saida padrao. A tabela fica preenchida em 'tabela'
 * (o chamador cria com tabela_criar, imprime e libera).
 */
ResultadoSemantico analise_semantica(No *raiz, TabelaSimbolos *tabela);

#ifdef __cplusplus
}
#endif

#endif