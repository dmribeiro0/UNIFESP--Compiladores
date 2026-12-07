#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "arvore.h"

/* contador de linhas do scanner (definido em parser.y) */
extern int linecount;

No *criar_no(TipoNo tipo, const char *valor) {

    // Aloca memória para o nó
    No *novo = malloc(sizeof(No));

    if (novo == NULL) {
        return NULL;
    }

    novo->tipo = tipo;
    novo->valor = NULL;
    novo->linha = linecount;
    novo->tipo_dado = TIPO_NENHUM;
    novo->eh_vetor = 0;
    novo->simbolo = NULL;
    novo->filho = NULL;
    novo->irmao = NULL;

    // Aloca memória para a string, caso exista
    if (valor != NULL) {
        novo->valor = malloc(strlen(valor) + 1);

        if (novo->valor == NULL) {
            free(novo);
            return NULL;
        }

        strcpy(novo->valor, valor);
    }

    return novo;
}

void adicionar_filho(No *pai, No *filho) {

    if (pai == NULL || filho == NULL) return; //Caso um esteja invalido, encerrar
    if (filho->irmao != NULL) return; //Caso o filho ja tenha irmao

    if (pai->filho == NULL) {

        pai->filho = filho;

    } else {

        No *aux = pai->filho;

        while (aux->irmao != NULL) {
            aux = aux->irmao;
        }

        aux->irmao = filho;

    }
}

void liberar_arvore(No *raiz) {

    if (raiz == NULL) {
        return;
    }

    // Libera todos os filhos
    liberar_arvore(raiz->filho);

    // Libera os próximos irmãos
    liberar_arvore(raiz->irmao);

    // Libera o conteúdo do nó
    // (o simbolo apontado por raiz->simbolo pertence a tabela de simbolos, nao e liberado aqui)
    free(raiz->valor);

    // Libera o próprio nó
    free(raiz);
}

const char *nome_tipo_dado(TipoDado t) {
    switch (t) {
        case TIPO_INT:   return "int";
        case TIPO_VOID:  return "void";
        case TIPO_VETOR: return "int[]";
        case TIPO_ERRO:  return "erro";
        default:         return "-";
    }
}

static const char *nome_tipo_no(TipoNo t) {
    switch (t) {
        case NO_NUMERO:             return "NUMERO";
        case NO_IDENTIFICADOR:      return "IDENTIFICADOR";
        case NO_OPERADOR:           return "OPERADOR";
        case NO_ATRIBUICAO:         return "ATRIBUICAO";
        case NO_VETOR:              return "VETOR";
        case NO_CHAMADA:            return "CHAMADA";
        case NO_DECLARACAO_VARIAVEL:return "DECLARACAO_VARIAVEL";
        case NO_DECLARACAO_FUNCAO:  return "DECLARACAO_FUNCAO";
        case NO_PARAMETRO:          return "PARAMETRO";
        case NO_COMANDO_COMPOSTO:   return "BLOCO";
        case NO_IF:                 return "IF";
        case NO_WHILE:              return "WHILE";
        case NO_RETURN:             return "RETURN";
        case NO_PROGRAMA:           return "PROGRAMA";
        case NO_LISTA_PARAMS:       return "LISTA_PARAMS";
        case NO_LISTA_ARGS:         return "LISTA_ARGS";
        case NO_DECLS_LOCAIS:       return "DECLS_LOCAIS";
        case NO_INSTRUCOES:         return "INSTRUCOES";
        case NO_VAZIO:              return "VAZIO";
    }
    return "?";
}

/*
 * Formato de cada linha:
 *   TIPO_DO_NO: valor <tipo[]>  (linha N)
 * onde <tipo[]> so aparece quando o no tem tipo_dado:
 *   DECLARACAO_VARIAVEL / PARAMETRO -> tipo declarado ("[]" se vetor)
 *   DECLARACAO_FUNCAO               -> tipo de retorno
 */
void imprimir_arvore(No *raiz, int nivel) {
    if (raiz == NULL) return;

    for (int i = 0; i < nivel; i++) {
        printf("  ");
    }

    printf("%s", nome_tipo_no(raiz->tipo));

    if (raiz->valor != NULL) {
        printf(": %s", raiz->valor);
    }

    if (raiz->tipo_dado != TIPO_NENHUM) {
        printf(" <%s%s>", nome_tipo_dado(raiz->tipo_dado), raiz->eh_vetor ? "[]" : "");
    }

    printf("  (linha %d)\n", raiz->linha);

    imprimir_arvore(raiz->filho, nivel + 1);
    imprimir_arvore(raiz->irmao, nivel);
}