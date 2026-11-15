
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
    NO_COMANDO
} TipoNo;

typedef struct No {
    TipoNo tipo;
    char *valor;
    struct No *filho;
    struct No *irmao;
} No;

No *criar_no(TipoNo tipo, const char *valor);
void adicionar_filho(No *pai, No *filho);
void liberar_arvore(No *raiz);
void imprimir_arvore(No *raiz, int nivel);

#ifdef __cplusplus
}
#endif

#endif
