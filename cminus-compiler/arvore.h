#ifndef ARVORE_H
#define ARVORE_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    NO_NUMERO,
    NO_IDENTIFICADOR,
    NO_OPERADOR,
    NO_ATRIBUICAO,
    NO_VETOR,
    NO_CHAMADA,
    NO_DECLARACAO_VARIAVEL,
    NO_DECLARACAO_FUNCAO,
    NO_PARAMETRO,
    NO_COMANDO_COMPOSTO,
    NO_IF,
    NO_WHILE,
    NO_RETURN,
    /* nos estruturais (antes eram NO_COMANDO + strcmp no valor) */
    NO_PROGRAMA,        /* raiz: filhos = declaracoes globais            */
    NO_LISTA_PARAMS,    /* sempre filho 1 de DECLARACAO_FUNCAO (pode ser vazio) */
    NO_LISTA_ARGS,      /* sempre filho 1 de CHAMADA (pode ser vazio)    */
    NO_DECLS_LOCAIS,    /* sempre filho 1 de COMANDO_COMPOSTO            */
    NO_INSTRUCOES,      /* sempre filho 2 de COMANDO_COMPOSTO            */
    NO_VAZIO            /* comando vazio:  ;                             */
} TipoNo;

/* Tipo de dado: declarado (declaracoes/parametros) ou inferido (expressoes) */
typedef enum {
    TIPO_NENHUM,
    TIPO_INT,
    TIPO_VOID,
    TIPO_VETOR,   /* int[] -- usado apenas na inferencia de tipo das expressoes */
    TIPO_ERRO     /* evita erros em cascata na analise semantica */
} TipoDado;

struct Simbolo; /* definida em tabela.h */

typedef struct No {
    TipoNo tipo;
    char *valor;
    int linha;                 /* linha do codigo-fonte                              */
    TipoDado tipo_dado;        /* DECLARACAO_VARIAVEL / PARAMETRO: tipo declarado
                                  DECLARACAO_FUNCAO: tipo de retorno
                                  expressoes: preenchido pela analise semantica      */
    int eh_vetor;              /* 1 em "int v[10]" (declaracao) e "int a[]" (param)  */
    struct Simbolo *simbolo;   /* usos (IDENTIFICADOR/VETOR/CHAMADA): aponta para a
                                  declaracao; preenchido pela analise semantica      */
    struct No *filho;
    struct No *irmao;
} No;

No *criar_no(TipoNo tipo, const char *valor);
void adicionar_filho(No *pai, No *filho);
void liberar_arvore(No *raiz);
void imprimir_arvore(No *raiz, int nivel);

const char *nome_tipo_dado(TipoDado t);

#ifdef __cplusplus
}
#endif

#endif