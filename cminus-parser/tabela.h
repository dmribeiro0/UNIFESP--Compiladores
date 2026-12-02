#ifndef TABELA_H
#define TABELA_H

#include "arvore.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Numero de baldes da tabela hash (primo). */
#define TABELA_TAM 211

/* "Funcao" usada na chave dos simbolos de nivel 0 (funcoes e variaveis globais). */
#define ESCOPO_GLOBAL "global"

/* Tipo do identificador */
typedef enum {
    SIMB_VAR,
    SIMB_VETOR,
    SIMB_FUNC,
    SIMB_PARAM,
    SIMB_PARAM_VETOR
} Categoria;

/* Lista encadeada com os numeros de linha em que o identificador aparece */
typedef struct LinhaRef {
    int linha;
    struct LinhaRef *prox;
} LinhaRef;

typedef struct Simbolo {
    /* ---- atributos da tabela ---- */
    char *nome;             /* nome do identificador                                     */
    Categoria cat;          /* tipo do identificador: variavel, vetor, funcao, parametro */
    char *escopo_funcao;    /* escopo: funcao onde foi declarado ("global" se nivel 0)   */
    int nivel;              /* escopo: nivel do bloco (0 = global, 1 = parametros e corpo
                               da funcao, 2+ = blocos aninhados)                         */
    TipoDado tipo;          /* tipo de dados: TIPO_INT ou TIPO_VOID (funcao: o retorno).
                               Vetor = cat SIMB_VETOR/SIMB_PARAM_VETOR com TIPO_INT      */
    LinhaRef *linhas;       /* linhas em que aparece: declaracao primeiro, depois usos   */
    LinhaRef *linhas_fim;

    /* ---- informacoes extras para a analise semantica ---- */
    int linha_decl;         /* linha da declaracao (0 = pre-definido: input/output)      */
    int tamanho;            /* vetores: tamanho declarado (0 se desconhecido/parametro)  */
    int n_params;           /* funcoes: quantidade de parametros                         */
    int *param_vetor;       /* funcoes: param_vetor[i] = 1 se o i-esimo parametro e int[]*/
    int usado;              /* 1 apos o primeiro uso                                     */
    int ativo;              /* 1 enquanto o bloco do simbolo esta aberto                 */

    /* ---- encadeamentos internos ---- */
    int indice_hash;        /* balde em que o simbolo foi guardado                       */
    struct Simbolo *prox_hash;   /* proximo simbolo do mesmo balde                       */
    struct Simbolo *prox_ordem;  /* proximo simbolo na ordem de insercao                 */
} Simbolo;

typedef struct TabelaSimbolos {
    Simbolo *balde[TABELA_TAM];
    Simbolo *primeiro;      /* ordem de insercao (impressao e fechamento de blocos) */
    Simbolo *ultimo;
} TabelaSimbolos;

/* Cria uma tabela vazia. */
TabelaSimbolos *tabela_criar(void);

/* Libera a tabela e todos os simbolos. Os ponteiros No->simbolo ficam invalidos. */
void tabela_liberar(TabelaSimbolos *t);

/*
 * Insere um simbolo. A chave de hash e:  nome | funcao | nivel
 * (funcao NULL ou "" equivale a ESCOPO_GLOBAL).
 * Retorna NULL se ja existe um simbolo ATIVO com a mesma chave (redeclaracao)
 * ou se faltar memoria. A 'linha' vira a primeira linha da lista do simbolo.
 */
Simbolo *tabela_inserir(TabelaSimbolos *t, const char *nome, const char *funcao,
                        int nivel, Categoria cat, TipoDado tipo, int linha);

/* Procura exatamente a chave (nome, funcao, nivel), so entre simbolos ativos. */
Simbolo *tabela_buscar_exato(const TabelaSimbolos *t, const char *nome,
                             const char *funcao, int nivel);

/*
 * Resolve um uso: tenta (nome, funcao, nivel_atual), depois nivel_atual-1, ..., 1
 * e por fim (nome, global, 0). Retorna NULL se nao estiver declarado.
 */
Simbolo *tabela_buscar(const TabelaSimbolos *t, const char *nome,
                       const char *funcao, int nivel_atual);

/* Chamar ao SAIR de um bloco: desativa os simbolos (funcao, nivel). Eles continuam na
   tabela (para impressao e para os ponteiros No->simbolo), mas deixam de ser visiveis. */
void tabela_fechar_bloco(TabelaSimbolos *t, const char *funcao, int nivel);

/* Registra um uso do identificador: marca como usado e acrescenta a linha. */
void simbolo_registrar_uso(Simbolo *s, int linha);

/* Guarda numero e tipo (int / int[]) dos parametros em um simbolo de funcao. */
void simbolo_definir_params(Simbolo *funcao, int n, const int *param_vetor);

/* Insere int input(void) e void output(int) no escopo global. */
void tabela_inserir_predefinidas(TabelaSimbolos *t);

/* Imprime a tabela inteira, na ordem de insercao. */
void tabela_imprimir(const TabelaSimbolos *t);

const char *nome_categoria(Categoria c);

#ifdef __cplusplus
}
#endif

#endif