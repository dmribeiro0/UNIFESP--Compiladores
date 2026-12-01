#ifndef TABELA_H
#define TABELA_H

#include "arvore.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    SIMB_VAR,
    SIMB_VETOR,
    SIMB_FUNC,
    SIMB_PARAM,
    SIMB_PARAM_VETOR
} Categoria;

typedef struct Simbolo {
    char *nome;
    Categoria cat;
    TipoDado tipo;          /* TIPO_INT ou TIPO_VOID (para funcao: o retorno). Nunca TIPO_VETOR:
                               vetor = cat SIMB_VETOR / SIMB_PARAM_VETOR com tipo TIPO_INT */
    int linha_decl;         /* 0 = pre-definido (input/output) */
    int tamanho;            /* vetores: tamanho declarado (0 se desconhecido / parametro) */
    int n_params;           /* funcoes */
    int *param_vetor;       /* funcoes: param_vetor[i] = 1 se o i-esimo parametro e int[] */
    int usado;              /* 1 apos o primeiro uso (aviso "declarada e nao usada") */
    struct Simbolo *prox;   /* proximo simbolo do mesmo escopo */
} Simbolo;

typedef struct Escopo {
    char *nome;             /* "global", nome da funcao ou "bloco" */
    int nivel;              /* 0 = global */
    Simbolo *simbolos;      /* lista, na ordem de declaracao */
    struct Escopo *pai;
    struct Escopo *filhos;  /* primeiro escopo filho */
    struct Escopo *irmao;   /* proximo escopo filho do mesmo pai */
} Escopo;

/* Cria um escopo e o registra como filho de 'pai' (pai == NULL -> escopo global). */
Escopo *escopo_criar(const char *nome, Escopo *pai);

/* Insere no escopo 'e'. Retorna NULL se o nome ja existe NESTE escopo (redeclaracao)
   ou se faltar memoria. O chamador preenche tamanho / parametros no simbolo retornado. */
Simbolo *simbolo_inserir(Escopo *e, const char *nome, Categoria cat, TipoDado tipo, int linha);

/* Copia as informacoes dos parametros para um simbolo de funcao. */
void simbolo_definir_params(Simbolo *funcao, int n, const int *param_vetor);

/* So procura em 'e'. */
Simbolo *simbolo_buscar_local(const Escopo *e, const char *nome);

/* Procura em 'e' e depois nos escopos pais, ate o global. */
Simbolo *simbolo_buscar(const Escopo *e, const char *nome);

/* Insere int input(void) e void output(int) no escopo global. */
void tabela_inserir_predefinidas(Escopo *global);

/* Imprime o escopo e todos os seus descendentes. */
void tabela_imprimir(const Escopo *global);

/* Libera o escopo, seus simbolos, filhos e irmaos. */
void tabela_liberar(Escopo *e);

const char *nome_categoria(Categoria c);

#ifdef __cplusplus
}
#endif

#endif
