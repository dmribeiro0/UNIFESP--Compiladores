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