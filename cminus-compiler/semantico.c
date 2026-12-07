#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include "semantico.h"

/* ================================================================== */
/* estado da analise                                                   */
/* ================================================================== */

static TabelaSimbolos *T = NULL;       /* tabela em uso                                    */
static int n_erros = 0;
static int n_avisos = 0;

/* passada 1 */
static const char *func_atual = NULL;  /* funcao sendo analisada (NULL = escopo global)    */
static int nivel_atual = 0;            /* 0 = global, 1 = parametros/corpo da funcao, 2+ = blocos aninhados */

/* passada 2 */
static No *decl_func_atual = NULL;     /* no DECLARACAO_FUNCAO da funcao sendo verificada  */

/* ================================================================== */
/* mensagens                                                           */
/* ================================================================== */

#ifdef __GNUC__
#define FORMATO_PRINTF(a, b) __attribute__((format(printf, a, b)))
#else
#define FORMATO_PRINTF(a, b)
#endif

static void erro(int linha, const char *fmt, ...) FORMATO_PRINTF(2, 3);
static void aviso(int linha, const char *fmt, ...) FORMATO_PRINTF(2, 3);

static void relatar(const char *rotulo, int linha, const char *fmt, va_list ap) {
    printf("%s: ", rotulo);
    vprintf(fmt, ap);
    if (linha > 0) printf(" (linha %d)", linha);
    printf("\n");
}

static void erro(int linha, const char *fmt, ...) {
    va_list ap;
    n_erros++;
    va_start(ap, fmt);
    relatar("Erro Semantico", linha, fmt, ap);
    va_end(ap);
}

static void aviso(int linha, const char *fmt, ...) {
    va_list ap;
    n_avisos++;
    va_start(ap, fmt);
    relatar("Aviso Semantico", linha, fmt, ap);
    va_end(ap);
}

/* ================================================================== */
/* PASSADA 1: tabela de simbolos                                       */
/*   - declaracoes sao inseridas na tabela (redeclaracao = erro)       */
/*   - cada uso e resolvido e ligado a sua declaracao (No->simbolo)    */
/*   - blocos abrem (nivel+1) e fecham (tabela_fechar_bloco)           */
/* ================================================================== */

static void p1_visitar(No *n);

static void p1_filhos(No *n) {
    for (No *c = n->filho; c != NULL; c = c->irmao) {
        p1_visitar(c);
    }
}

static void p1_declarar_variavel(No *n) {
    int tamanho = 0;

    if (n->tipo_dado == TIPO_VOID) {
        erro(n->linha, "variavel '%s' nao pode ser do tipo void", n->valor);
    }

    if (n->eh_vetor) {
        No *t = n->filho;   /* expressao entre colchetes */
        if (t == NULL || t->tipo != NO_NUMERO) {
            erro(n->linha, "tamanho do vetor '%s' deve ser uma constante inteira", n->valor);
        } else {
            tamanho = atoi(t->valor);
            if (tamanho <= 0) {
                erro(n->linha, "tamanho do vetor '%s' deve ser maior que zero", n->valor);
                tamanho = 0;
            }
        }
    }

    Simbolo *existente = tabela_buscar_exato(T, n->valor, func_atual, nivel_atual);
    if (existente != NULL) {
        erro(n->linha, "redeclaracao de '%s' (ja declarado na linha %d, escopo '%s', nivel %d)",
             n->valor, existente->linha_decl, existente->escopo_funcao, existente->nivel);
        n->simbolo = NULL;
    } else {
        Simbolo *s = tabela_inserir(T, n->valor, func_atual, nivel_atual,
                                    n->eh_vetor ? SIMB_VETOR : SIMB_VAR, n->tipo_dado, n->linha);
        if (s == NULL) {
            erro(n->linha, "memoria insuficiente ao declarar '%s'", n->valor);
        } else {
            s->tamanho = tamanho;
            n->simbolo = s;
        }
    }

    p1_filhos(n);   /* resolve identificadores que apareçam na expressao do tamanho */
}

static void p1_declarar_funcao(No *n) {
    No *params = n->filho;                         /* LISTA_PARAMS */
    No *corpo  = (params != NULL) ? params->irmao : NULL;   /* BLOCO */

    /* monta a assinatura: numero de parametros e quais sao vetores */
    int np = 0;
    for (No *p = (params != NULL) ? params->filho : NULL; p != NULL; p = p->irmao) np++;

    int *param_vetor = (np > 0) ? calloc((size_t)np, sizeof(int)) : NULL;
    int i = 0;
    for (No *p = (params != NULL) ? params->filho : NULL; p != NULL && param_vetor != NULL; p = p->irmao) {
        param_vetor[i++] = p->eh_vetor;
    }

    /* a funcao entra no escopo global ANTES do corpo (permite recursao) */
    Simbolo *existente = tabela_buscar_exato(T, n->valor, ESCOPO_GLOBAL, 0);
    if (existente != NULL) {
        erro(n->linha, "redeclaracao de '%s' (ja declarado na linha %d)",
             n->valor, existente->linha_decl);
        n->simbolo = NULL;
    } else {
        Simbolo *s = tabela_inserir(T, n->valor, ESCOPO_GLOBAL, 0, SIMB_FUNC, n->tipo_dado, n->linha);
        if (s == NULL) {
            erro(n->linha, "memoria insuficiente ao declarar '%s'", n->valor);
        } else {
            simbolo_definir_params(s, np, param_vetor);
            n->simbolo = s;
        }
    }
    free(param_vetor);

    /* entra na funcao: nivel 1 guarda parametros e variaveis locais do corpo */
    func_atual = n->valor;
    nivel_atual = 1;

    for (No *p = (params != NULL) ? params->filho : NULL; p != NULL; p = p->irmao) {
        if (p->tipo_dado == TIPO_VOID) {
            erro(p->linha, "parametro '%s' nao pode ser do tipo void", p->valor);
        }
        if (tabela_buscar_exato(T, p->valor, func_atual, 1) != NULL) {
            erro(p->linha, "parametro '%s' duplicado na funcao '%s'", p->valor, n->valor);
            p->simbolo = NULL;
        } else {
            p->simbolo = tabela_inserir(T, p->valor, func_atual, 1,
                                        p->eh_vetor ? SIMB_PARAM_VETOR : SIMB_PARAM,
                                        p->tipo_dado, p->linha);
        }
    }

    /* o corpo NAO abre um nivel novo: parametros e locais do corpo dividem o nivel 1
       (assim "int f(int a) { int a; }" e redeclaracao) */
    if (corpo != NULL) p1_filhos(corpo);

    tabela_fechar_bloco(T, func_atual, 1);
    func_atual = NULL;
    nivel_atual = 0;
}

static void p1_resolver_uso(No *n) {
    Simbolo *s = tabela_buscar(T, n->valor, func_atual, nivel_atual);

    if (s == NULL) {
        if (n->tipo == NO_CHAMADA) erro(n->linha, "funcao '%s' nao declarada", n->valor);
        else                       erro(n->linha, "identificador '%s' nao declarado", n->valor);
        n->simbolo = NULL;
    } else {
        n->simbolo = s;
        simbolo_registrar_uso(s, n->linha);
    }
}

static void p1_visitar(No *n) {
    if (n == NULL) return;

    switch (n->tipo) {
        case NO_DECLARACAO_VARIAVEL:
            p1_declarar_variavel(n);
            break;

        case NO_DECLARACAO_FUNCAO:
            p1_declarar_funcao(n);
            break;

        case NO_COMANDO_COMPOSTO:               /* bloco aninhado: novo nivel */
            nivel_atual++;
            p1_filhos(n);
            tabela_fechar_bloco(T, func_atual, nivel_atual);
            nivel_atual--;
            break;

        case NO_IDENTIFICADOR:
        case NO_VETOR:                          /* usa o nome; o filho e a expressao do indice */
        case NO_CHAMADA:                        /* usa o nome; o filho e LISTA_ARGS */
            p1_resolver_uso(n);
            p1_filhos(n);
            break;

        default:                                /* PROGRAMA, LISTAS, IF, WHILE, RETURN, operadores... */
            p1_filhos(n);
            break;
    }
}

/* ================================================================== */
/* PASSADA 2: tipos e demais regras (usa No->simbolo da passada 1)     */
/* ================================================================== */

static TipoDado p2_expr(No *n);
static void p2_stmt(No *n);

static int contem_return(const No *n) {
    for (; n != NULL; n = n->irmao) {
        if (n->tipo == NO_RETURN) return 1;
        if (contem_return(n->filho)) return 1;
    }
    return 0;
}

/* operando de operador aritmetico/relacional: precisa ser int */
static void exigir_int_operando(const No *op, const No *operando, TipoDado t, const char *lado) {
    if (t != TIPO_INT && t != TIPO_ERRO) {
        erro(op->linha, "operando %s de '%s' deve ser int, mas e %s",
             lado, op->valor, nome_tipo_dado(t));
        (void)operando;
    }
}

static TipoDado p2_expr_calculada(No *n) {
    switch (n->tipo) {

        case NO_NUMERO:
            return TIPO_INT;

        case NO_IDENTIFICADOR: {
            Simbolo *s = n->simbolo;
            if (s == NULL) return TIPO_ERRO;                 /* ja reportado na passada 1 */
            switch (s->cat) {
                case SIMB_VAR:
                case SIMB_PARAM:
                    return (s->tipo == TIPO_INT) ? TIPO_INT : TIPO_ERRO;   /* var void: ja reportado */
                case SIMB_VETOR:
                case SIMB_PARAM_VETOR:
                    return (s->tipo == TIPO_INT) ? TIPO_VETOR : TIPO_ERRO;
                case SIMB_FUNC:
                    erro(n->linha, "funcao '%s' usada como variavel", n->valor);
                    return TIPO_ERRO;
            }
            return TIPO_ERRO;
        }

        case NO_VETOR: {                                     /* nome[indice] */
            No *indice = n->filho;
            TipoDado ti = (indice != NULL) ? p2_expr(indice) : TIPO_ERRO;
            if (ti != TIPO_INT && ti != TIPO_ERRO) {
                erro(n->linha, "indice do vetor '%s' deve ser int, mas e %s", n->valor, nome_tipo_dado(ti));
            }

            Simbolo *s = n->simbolo;
            if (s == NULL) return TIPO_ERRO;
            if (s->cat != SIMB_VETOR && s->cat != SIMB_PARAM_VETOR) {
                erro(n->linha, "'%s' nao e um vetor", n->valor);
                return TIPO_ERRO;
            }

            /* heuristica: indice literal fora dos limites (so vetores com tamanho conhecido) */
            if (s->cat == SIMB_VETOR && s->tamanho > 0 && indice != NULL && indice->tipo == NO_NUMERO) {
                int v = atoi(indice->valor);
                if (v >= s->tamanho) {
                    aviso(n->linha, "indice %d fora dos limites do vetor '%s' (tamanho %d)",
                          v, n->valor, s->tamanho);
                }
            }
            return (s->tipo == TIPO_INT) ? TIPO_INT : TIPO_ERRO;
        }

        case NO_CHAMADA: {
            Simbolo *s = n->simbolo;
            No *args = n->filho;                             /* LISTA_ARGS */
            int eh_funcao = (s != NULL && s->cat == SIMB_FUNC);

            if (s != NULL && !eh_funcao) {
                erro(n->linha, "'%s' nao e uma funcao", n->valor);
            }

            int na = 0;
            for (No *a = (args != NULL) ? args->filho : NULL; a != NULL; a = a->irmao) na++;

            if (eh_funcao && na != s->n_params) {
                erro(n->linha, "chamada de '%s' com %d argumento(s), mas a funcao espera %d",
                     n->valor, na, s->n_params);
            }

            int i = 0;
            for (No *a = (args != NULL) ? args->filho : NULL; a != NULL; a = a->irmao, i++) {
                TipoDado ta = p2_expr(a);       /* sempre avalia: acha erros dentro dos argumentos */
                if (eh_funcao && na == s->n_params && ta != TIPO_ERRO) {
                    TipoDado esperado = (s->param_vetor != NULL && s->param_vetor[i]) ? TIPO_VETOR : TIPO_INT;
                    if (ta != esperado) {
                        erro(a->linha, "argumento %d de '%s': esperado %s, mas e %s",
                             i + 1, n->valor, nome_tipo_dado(esperado), nome_tipo_dado(ta));
                    }
                }
            }

            return eh_funcao ? s->tipo : TIPO_ERRO;        /* int ou void */
        }

        case NO_ATRIBUICAO: {                                /* var = expressao */
            No *lhs = n->filho;
            No *rhs = (lhs != NULL) ? lhs->irmao : NULL;
            TipoDado tl = (lhs != NULL) ? p2_expr(lhs) : TIPO_ERRO;
            TipoDado tr = (rhs != NULL) ? p2_expr(rhs) : TIPO_ERRO;

            if (tl == TIPO_VETOR) {
                erro(n->linha, "nao e possivel atribuir ao vetor '%s' inteiro (use um indice)", lhs->valor);
            } else if (tl == TIPO_INT && tr != TIPO_INT && tr != TIPO_ERRO) {
                erro(n->linha, "atribuicao a '%s': o valor deve ser int, mas e %s", lhs->valor, nome_tipo_dado(tr));
            }
            return (tl == TIPO_INT) ? TIPO_INT : TIPO_ERRO;
        }

        case NO_OPERADOR: {
            No *esq = n->filho;
            No *dir = (esq != NULL) ? esq->irmao : NULL;
            TipoDado te = (esq != NULL) ? p2_expr(esq) : TIPO_ERRO;
            TipoDado td = (dir != NULL) ? p2_expr(dir) : TIPO_ERRO;

            exigir_int_operando(n, esq, te, "esquerdo");
            exigir_int_operando(n, dir, td, "direito");

            /* heuristica: divisao por zero literal */
            if (strcmp(n->valor, "/") == 0 && dir != NULL && dir->tipo == NO_NUMERO && atoi(dir->valor) == 0) {
                aviso(n->linha, "divisao por zero");
            }
            return TIPO_INT;        /* o resultado de qualquer operador de C- e int */
        }

        default:
            return TIPO_ERRO;
    }
}

/* calcula o tipo da expressao e o grava no no */
static TipoDado p2_expr(No *n) {
    if (n == NULL) return TIPO_ERRO;
    TipoDado t = p2_expr_calculada(n);
    n->tipo_dado = t;
    return t;
}

static void p2_condicao(const No *comando, No *cond, const char *palavra) {
    if (cond == NULL) return;
    TipoDado t = p2_expr(cond);
    if (t != TIPO_INT && t != TIPO_ERRO) {
        erro(comando->linha, "condicao do %s deve ser int, mas e %s", palavra, nome_tipo_dado(t));
    }
}

/* INSTRUCOES de um bloco: detecta codigo depois de um return */
static void p2_lista_instrucoes(No *lista) {
    int apos_return = 0;
    int avisou = 0;

    for (No *c = lista->filho; c != NULL; c = c->irmao) {
        if (apos_return && !avisou && c->tipo != NO_VAZIO) {
            aviso(c->linha, "codigo inalcancavel apos return");
            avisou = 1;
        }
        p2_stmt(c);
        if (c->tipo == NO_RETURN) apos_return = 1;
    }
}

static void p2_funcao(No *n) {
    No *params = n->filho;
    No *corpo  = (params != NULL) ? params->irmao : NULL;

    decl_func_atual = n;
    if (corpo != NULL) p2_stmt(corpo);

    if (n->tipo_dado == TIPO_INT && corpo != NULL && !contem_return(corpo->filho)) {
        aviso(n->linha, "funcao int '%s' nao possui nenhum return", n->valor);
    }
    decl_func_atual = NULL;
}

static void p2_stmt(No *n) {
    if (n == NULL) return;

    switch (n->tipo) {
        case NO_PROGRAMA:
            for (No *c = n->filho; c != NULL; c = c->irmao) p2_stmt(c);
            break;

        case NO_DECLARACAO_VARIAVEL:
            break;                                  /* declaracoes: tudo ja foi checado na passada 1 */

        case NO_DECLARACAO_FUNCAO:
            p2_funcao(n);
            break;

        case NO_COMANDO_COMPOSTO:                   /* filhos: DECLS_LOCAIS, INSTRUCOES */
            for (No *c = n->filho; c != NULL; c = c->irmao) {
                if (c->tipo == NO_INSTRUCOES) p2_lista_instrucoes(c);
            }
            break;

        case NO_IF: {                               /* filhos: condicao, then [, else] */
            No *cond = n->filho;
            No *entao = (cond != NULL) ? cond->irmao : NULL;
            No *senao = (entao != NULL) ? entao->irmao : NULL;
            p2_condicao(n, cond, "if");
            p2_stmt(entao);
            p2_stmt(senao);
            break;
        }

        case NO_WHILE: {                            /* filhos: condicao, corpo */
            No *cond = n->filho;
            No *corpo = (cond != NULL) ? cond->irmao : NULL;
            p2_condicao(n, cond, "while");
            p2_stmt(corpo);
            break;
        }

        case NO_RETURN: {
            No *e = n->filho;
            TipoDado t = (e != NULL) ? p2_expr(e) : TIPO_NENHUM;

            if (decl_func_atual == NULL) break;

            if (e != NULL) {
                if (decl_func_atual->tipo_dado == TIPO_VOID) {
                    erro(n->linha, "funcao void '%s' nao pode retornar um valor", decl_func_atual->valor);
                } else if (t != TIPO_INT && t != TIPO_ERRO) {
                    erro(n->linha, "return em '%s': o valor deve ser int, mas e %s",
                         decl_func_atual->valor, nome_tipo_dado(t));
                }
            } else if (decl_func_atual->tipo_dado == TIPO_INT) {
                erro(n->linha, "funcao int '%s' deve retornar um valor", decl_func_atual->valor);
            }
            break;
        }

        case NO_VAZIO:
            break;

        default:                                    /* comando de expressao */
            p2_expr(n);
            break;
    }
}

/* ================================================================== */
/* verificacoes finais                                                 */
/* ================================================================== */

static void verificar_main(void) {
    Simbolo *m = tabela_buscar_exato(T, "main", ESCOPO_GLOBAL, 0);

    if (m == NULL) {
        erro(0, "funcao 'main' nao encontrada");
    } else if (m->cat != SIMB_FUNC) {
        erro(m->linha_decl, "'main' deve ser uma funcao");
    } else if (m->tipo != TIPO_VOID || m->n_params != 0) {
        aviso(m->linha_decl, "'main' deveria ser declarada como void main(void)");
    }
}

static void avisar_variaveis_nao_usadas(void) {
    for (const Simbolo *s = T->primeiro; s != NULL; s = s->prox_ordem) {
        if ((s->cat == SIMB_VAR || s->cat == SIMB_VETOR) && !s->usado) {
            aviso(s->linha_decl, "variavel '%s' (escopo '%s', nivel %d) declarada mas nunca utilizada",
                  s->nome, s->escopo_funcao, s->nivel);
        }
    }
}

/* ================================================================== */
/* ponto de entrada                                                    */
/* ================================================================== */

ResultadoSemantico analise_semantica(No *raiz, TabelaSimbolos *tabela) {
    ResultadoSemantico r = { 0, 0 };
    if (raiz == NULL || tabela == NULL) return r;

    T = tabela;
    n_erros = 0;
    n_avisos = 0;
    func_atual = NULL;
    nivel_atual = 0;
    decl_func_atual = NULL;

    tabela_inserir_predefinidas(T);     /* input() e output(int) */

    p1_visitar(raiz);                   /* passada 1: tabela de simbolos e resolucao de nomes */
    p2_stmt(raiz);                      /* passada 2: tipos e demais regras                   */

    verificar_main();
    avisar_variaveis_nao_usadas();

    r.erros = n_erros;
    r.avisos = n_avisos;
    return r;
}