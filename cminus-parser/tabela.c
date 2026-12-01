#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tabela.h"

static char *copiar(const char *s) {
    size_t n = strlen(s) + 1;
    char *p = malloc(n);
    if (p != NULL) memcpy(p, s, n);
    return p;
}

/* ---------- escopos ---------- */

Escopo *escopo_criar(const char *nome, Escopo *pai) {
    Escopo *e = calloc(1, sizeof(Escopo));
    if (e == NULL) return NULL;

    e->nome = copiar(nome != NULL ? nome : "bloco");
    if (e->nome == NULL) {
        free(e);
        return NULL;
    }

    e->pai = pai;
    e->nivel = (pai != NULL) ? pai->nivel + 1 : 0;

    /* registra como ultimo filho do pai (mantem a ordem do codigo-fonte) */
    if (pai != NULL) {
        if (pai->filhos == NULL) {
            pai->filhos = e;
        } else {
            Escopo *ult = pai->filhos;
            while (ult->irmao != NULL) ult = ult->irmao;
            ult->irmao = e;
        }
    }

    return e;
}

/* ---------- simbolos ---------- */

Simbolo *simbolo_buscar_local(const Escopo *e, const char *nome) {
    if (e == NULL || nome == NULL) return NULL;

    for (Simbolo *s = e->simbolos; s != NULL; s = s->prox) {
        if (strcmp(s->nome, nome) == 0) return s;
    }
    return NULL;
}

Simbolo *simbolo_buscar(const Escopo *e, const char *nome) {
    for (; e != NULL; e = e->pai) {
        Simbolo *s = simbolo_buscar_local(e, nome);
        if (s != NULL) return s;
    }
    return NULL;
}

Simbolo *simbolo_inserir(Escopo *e, const char *nome, Categoria cat, TipoDado tipo, int linha) {
    if (e == NULL || nome == NULL) return NULL;
    if (simbolo_buscar_local(e, nome) != NULL) return NULL;   /* redeclaracao */

    Simbolo *s = calloc(1, sizeof(Simbolo));
    if (s == NULL) return NULL;

    s->nome = copiar(nome);
    if (s->nome == NULL) {
        free(s);
        return NULL;
    }

    s->cat = cat;
    s->tipo = tipo;
    s->linha_decl = linha;

    /* insere no fim da lista (mantem a ordem de declaracao) */
    if (e->simbolos == NULL) {
        e->simbolos = s;
    } else {
        Simbolo *ult = e->simbolos;
        while (ult->prox != NULL) ult = ult->prox;
        ult->prox = s;
    }

    return s;
}

void simbolo_definir_params(Simbolo *funcao, int n, const int *param_vetor) {
    if (funcao == NULL) return;

    free(funcao->param_vetor);
    funcao->param_vetor = NULL;
    funcao->n_params = 0;

    if (n > 0) {
        funcao->param_vetor = malloc(sizeof(int) * (size_t)n);
        if (funcao->param_vetor == NULL) return;
        for (int i = 0; i < n; i++) {
            funcao->param_vetor[i] = (param_vetor != NULL) ? param_vetor[i] : 0;
        }
        funcao->n_params = n;
    }
}

void tabela_inserir_predefinidas(Escopo *global) {
    Simbolo *in = simbolo_inserir(global, "input", SIMB_FUNC, TIPO_INT, 0);
    if (in != NULL) simbolo_definir_params(in, 0, NULL);

    Simbolo *out = simbolo_inserir(global, "output", SIMB_FUNC, TIPO_VOID, 0);
    if (out != NULL) {
        int p[1] = { 0 };   /* um parametro int (escalar) */
        simbolo_definir_params(out, 1, p);
    }
}

/* ---------- impressao ---------- */

const char *nome_categoria(Categoria c) {
    switch (c) {
        case SIMB_VAR:         return "variavel";
        case SIMB_VETOR:       return "vetor";
        case SIMB_FUNC:        return "funcao";
        case SIMB_PARAM:       return "parametro";
        case SIMB_PARAM_VETOR: return "parametro-vetor";
    }
    return "?";
}

static void anexar(char *buf, size_t tam, const char *txt) {
    size_t len = strlen(buf);
    if (len + 1 < tam) strncat(buf, txt, tam - len - 1);
}

static void montar_detalhes(const Simbolo *s, char *buf, size_t tam) {
    buf[0] = '\0';

    if (s->cat == SIMB_FUNC) {
        anexar(buf, tam, "params: (");
        if (s->n_params == 0) {
            anexar(buf, tam, "void");
        }
        for (int i = 0; i < s->n_params; i++) {
            if (i > 0) anexar(buf, tam, ", ");
            anexar(buf, tam, (s->param_vetor != NULL && s->param_vetor[i]) ? "int[]" : "int");
        }
        anexar(buf, tam, ")");
    } else if (s->cat == SIMB_VETOR && s->tamanho > 0) {
        char t[32];
        snprintf(t, sizeof t, "tamanho %d", s->tamanho);
        anexar(buf, tam, t);
    }
}

static void imprimir_escopo(const Escopo *e) {
    int ind = e->nivel * 2;

    printf("%*sEscopo: %s (nivel %d)\n", ind, "", e->nome, e->nivel);

    if (e->simbolos == NULL) {
        printf("%*s  (vazio)\n", ind, "");
    }

    for (const Simbolo *s = e->simbolos; s != NULL; s = s->prox) {
        char linha[16];
        char detalhes[128];

        if (s->linha_decl > 0) snprintf(linha, sizeof linha, "%d", s->linha_decl);
        else snprintf(linha, sizeof linha, "-");

        montar_detalhes(s, detalhes, sizeof detalhes);

        printf("%*s  %-12s %-16s %-6s linha %-4s %s\n",
               ind, "", s->nome, nome_categoria(s->cat), nome_tipo_dado(s->tipo), linha, detalhes);
    }

    for (const Escopo *f = e->filhos; f != NULL; f = f->irmao) {
        imprimir_escopo(f);
    }
}

void tabela_imprimir(const Escopo *global) {
    if (global == NULL) return;
    imprimir_escopo(global);
}

/* ---------- liberacao ---------- */

void tabela_liberar(Escopo *e) {
    if (e == NULL) return;

    tabela_liberar(e->filhos);
    tabela_liberar(e->irmao);

    Simbolo *s = e->simbolos;
    while (s != NULL) {
        Simbolo *prox = s->prox;
        free(s->nome);
        free(s->param_vetor);
        free(s);
        s = prox;
    }

    free(e->nome);
    free(e);
}