#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tabela.h"

/* ------------------------------------------------------------------ */
/* utilitarios                                                         */
/* ------------------------------------------------------------------ */

static char *copiar(const char *s) {
    size_t n = strlen(s) + 1;
    char *p = malloc(n);
    if (p != NULL) memcpy(p, s, n);
    return p;
}

static const char *funcao_ou_global(const char *funcao) {
    return (funcao != NULL && funcao[0] != '\0') ? funcao : ESCOPO_GLOBAL;
}

/* ------------------------------------------------------------------ */
/* hash                                                                */
/* ------------------------------------------------------------------ */

/* djb2 sobre a chave ja concatenada */
static unsigned int hash_string(const char *chave) {
    unsigned long h = 5381;
    for (const unsigned char *p = (const unsigned char *)chave; *p != '\0'; p++) {
        h = ((h << 5) + h) + *p;
    }
    return (unsigned int)(h % TABELA_TAM);
}

/*
 * Chave = ID concatenado com nome da funcao concatenado com nivel do bloco.
 * Usa '|' como separador para evitar ambiguidade (ex.: "x1"+"f"+"2" x "x"+"1f"+"2").
 * Exemplo: x declarado em main, nivel 2  ->  "x|main|2"
 * Se nao houver memoria para montar a chave, usa o balde 0 (a busca continua correta,
 * pois a comparacao final e feita campo a campo, nao pela chave).
 */
static int indice_hash(const char *nome, const char *funcao, int nivel) {
    char nivel_txt[16];
    snprintf(nivel_txt, sizeof nivel_txt, "%d", nivel);

    size_t n = strlen(nome) + strlen(funcao) + strlen(nivel_txt) + 3; /* 2 separadores + '\0' */
    char *chave = malloc(n);
    if (chave == NULL) return 0;

    snprintf(chave, n, "%s|%s|%s", nome, funcao, nivel_txt);
    int i = (int)hash_string(chave);
    free(chave);
    return i;
}

/* ------------------------------------------------------------------ */
/* linhas em que o identificador aparece                               */
/* ------------------------------------------------------------------ */

/* Acrescenta a linha ao fim da lista. Nao repete a mesma linha em sequencia
   (ex.: "x = x + 1;" lista a linha uma unica vez). */
static void adicionar_linha(Simbolo *s, int linha) {
    if (s == NULL || linha <= 0) return;
    if (s->linhas_fim != NULL && s->linhas_fim->linha == linha) return;

    LinhaRef *l = malloc(sizeof(LinhaRef));
    if (l == NULL) return;
    l->linha = linha;
    l->prox = NULL;

    if (s->linhas == NULL) s->linhas = l;
    else s->linhas_fim->prox = l;
    s->linhas_fim = l;
}

void simbolo_registrar_uso(Simbolo *s, int linha) {
    if (s == NULL) return;
    s->usado = 1;
    adicionar_linha(s, linha);
}

/* ------------------------------------------------------------------ */
/* criacao e liberacao                                                 */
/* ------------------------------------------------------------------ */

TabelaSimbolos *tabela_criar(void) {
    return calloc(1, sizeof(TabelaSimbolos));   /* baldes e listas iniciam em NULL */
}

static void liberar_simbolo(Simbolo *s) {
    if (s == NULL) return;

    LinhaRef *l = s->linhas;
    while (l != NULL) {
        LinhaRef *prox = l->prox;
        free(l);
        l = prox;
    }

    free(s->nome);
    free(s->escopo_funcao);
    free(s->param_vetor);
    free(s);
}

void tabela_liberar(TabelaSimbolos *t) {
    if (t == NULL) return;

    Simbolo *s = t->primeiro;       /* a lista de insercao contem todos os simbolos */
    while (s != NULL) {
        Simbolo *prox = s->prox_ordem;
        liberar_simbolo(s);
        s = prox;
    }
    free(t);
}

/* ------------------------------------------------------------------ */
/* busca e insercao                                                   */
/* ------------------------------------------------------------------ */

Simbolo *tabela_buscar_exato(const TabelaSimbolos *t, const char *nome,const char *funcao, int nivel) {
    if (t == NULL || nome == NULL) return NULL;

    funcao = funcao_ou_global(funcao);
    if (nivel < 0) nivel = 0;

    for (Simbolo *s = t->balde[indice_hash(nome, funcao, nivel)]; s != NULL; s = s->prox_hash) {
        if (s->ativo && s->nivel == nivel &&
            strcmp(s->nome, nome) == 0 &&
            strcmp(s->escopo_funcao, funcao) == 0) {
            return s;
        }
    }
    return NULL;
}

Simbolo *tabela_buscar(const TabelaSimbolos *t, const char *nome,
                       const char *funcao, int nivel_atual) {
    if (t == NULL || nome == NULL) return NULL;

    funcao = funcao_ou_global(funcao);

    /* blocos da funcao, do mais interno para o mais externo */
    for (int n = nivel_atual; n >= 1; n--) {
        Simbolo *s = tabela_buscar_exato(t, nome, funcao, n);
        if (s != NULL) return s;
    }

    /* por fim, o escopo global */
    return tabela_buscar_exato(t, nome, ESCOPO_GLOBAL, 0);
}

Simbolo *tabela_inserir(TabelaSimbolos *t, const char *nome, const char *funcao,
                        int nivel, Categoria cat, TipoDado tipo, int linha) {
    if (t == NULL || nome == NULL) return NULL;

    funcao = funcao_ou_global(funcao);
    if (nivel < 0) nivel = 0;

    /* redeclaracao: ja existe simbolo ativo com a mesma chave */
    if (tabela_buscar_exato(t, nome, funcao, nivel) != NULL) return NULL;

    Simbolo *s = calloc(1, sizeof(Simbolo));
    if (s == NULL) return NULL;

    s->nome = copiar(nome);
    s->escopo_funcao = copiar(funcao);
    if (s->nome == NULL || s->escopo_funcao == NULL) {
        liberar_simbolo(s);
        return NULL;
    }

    s->cat = cat;
    s->nivel = nivel;
    s->tipo = tipo;
    s->linha_decl = linha;
    s->ativo = 1;
    adicionar_linha(s, linha);          /* a declaracao e a primeira linha da lista */

    /* insere no inicio do balde */
    s->indice_hash = indice_hash(nome, funcao, nivel);
    s->prox_hash = t->balde[s->indice_hash];
    t->balde[s->indice_hash] = s;

    /* insere no fim da lista de insercao */
    if (t->primeiro == NULL) t->primeiro = s;
    else t->ultimo->prox_ordem = s;
    t->ultimo = s;

    return s;
}

void tabela_fechar_bloco(TabelaSimbolos *t, const char *funcao, int nivel) {
    if (t == NULL) return;

    funcao = funcao_ou_global(funcao);

    for (Simbolo *s = t->primeiro; s != NULL; s = s->prox_ordem) {
        if (s->ativo && s->nivel == nivel && strcmp(s->escopo_funcao, funcao) == 0) {
            s->ativo = 0;
        }
    }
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

void tabela_inserir_predefinidas(TabelaSimbolos *t) {
    Simbolo *in = tabela_inserir(t, "input", ESCOPO_GLOBAL, 0, SIMB_FUNC, TIPO_INT, 0);
    if (in != NULL) simbolo_definir_params(in, 0, NULL);

    Simbolo *out = tabela_inserir(t, "output", ESCOPO_GLOBAL, 0, SIMB_FUNC, TIPO_VOID, 0);
    if (out != NULL) {
        int p[1] = { 0 };               /* um parametro int (escalar) */
        simbolo_definir_params(out, 1, p);
    }
}

/* ------------------------------------------------------------------ */
/* impressao                                                           */
/* ------------------------------------------------------------------ */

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

void tabela_imprimir(const TabelaSimbolos *t) {
    if (t == NULL) return;

    printf("\n===== TABELA DE SIMBOLOS =====\n");
    printf("%-5s %-12s %-16s %-6s %-12s %-5s %-24s %s\n",
           "Hash", "Nome", "Categoria", "Tipo", "Escopo", "Nivel", "Detalhes", "Linhas");

    for (const Simbolo *s = t->primeiro; s != NULL; s = s->prox_ordem) {
        char detalhes[128];
        montar_detalhes(s, detalhes, sizeof detalhes);

        printf("%-5d %-12s %-16s %-6s %-12s %-5d %-24s ",
               s->indice_hash, s->nome, nome_categoria(s->cat), nome_tipo_dado(s->tipo),
               s->escopo_funcao, s->nivel, detalhes);

        if (s->linhas == NULL) {
            printf("-");
        } else {
            for (const LinhaRef *l = s->linhas; l != NULL; l = l->prox) {
                printf("%s%d", (l == s->linhas) ? "" : ", ", l->linha);
            }
        }
        printf("\n");
    }
}