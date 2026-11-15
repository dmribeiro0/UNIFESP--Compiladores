#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "arvore.h"

No *criar_no(TipoNo tipo, const char *valor) {

    // Aloca memória para o nó
    No *novo = malloc(sizeof(No));

    if (novo == NULL) {
        return NULL;
    }

    novo->tipo = tipo;
    novo->filho = NULL;
    novo->irmao = NULL;
    novo->valor = NULL;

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

    if(pai == NULL || filho == NULL) return; //Caso um esteja invalido, encerrar
    if (filho->irmao != NULL) return; //Caso o filho ja tenha irmao


    if (pai->filho == NULL) {

        pai->filho = filho;

    } else {

        No *aux = pai->filho;

        while(aux->irmao != NULL){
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
    free(raiz->valor);

    // Libera o próprio nó
    free(raiz);
}

void imprimir_arvore(No *raiz, int nivel) {
    if (raiz == NULL) return;

    for (int i = 0; i < nivel; i++) {
        printf("  ");
    }

    switch (raiz->tipo) {
        case NO_NUMERO: printf("NUMERO"); break;
        case NO_IDENTIFICADOR: printf("IDENTIFICADOR"); break;
        case NO_OPERADOR: printf("OPERADOR"); break;
        case NO_ATRIBUICAO: printf("ATRIBUICAO"); break;
        case NO_VETOR: printf("VETOR"); break;
        case NO_CHAMADA: printf("CHAMADA"); break;
        case NO_DECLARACAO_VARIAVEL: printf("DECLARACAO_VARIAVEL"); break;
        case NO_DECLARACAO_FUNCAO: printf("DECLARACAO_FUNCAO"); break;
        case NO_PARAMETRO: printf("PARAMETRO"); break;
        case NO_COMANDO_COMPOSTO: printf("BLOCO"); break;
        case NO_IF: printf("IF"); break;
        case NO_WHILE: printf("WHILE"); break;
        case NO_RETURN: printf("RETURN"); break;
        case NO_COMANDO: printf("COMANDO"); break;
    }

    if (raiz->valor != NULL) {
        printf(": %s", raiz->valor);
    }

    printf("\n");

    imprimir_arvore(raiz->filho, nivel + 1);
    imprimir_arvore(raiz->irmao, nivel);
}