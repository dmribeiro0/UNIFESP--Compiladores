%{
	#include "globals.h"
	#include "arvore.h"
	#include <stdlib.h>
    #include <string.h>
%}

/* Garante que parser.tab.h (usado pelo scanner) conheca No e TipoDado */
%code requires {
	#include "arvore.h"
}

%union {
    const char *texto;
    No *no;
    TipoDado tdado;
    int inteiro;
}


%start programa

//Define qual o tipo de informação que cada simbolo terminal carrega 

%token <texto> NUM ID
%token INT VOID
%token IF ELSE WHILE RETURN 
%token ASSIGN MEQ MAQ EQ SOM SUB MUL DIV APAR FPAR ACOL FCOL ACHA FCHA SEMI VIR
%token MEIG MAIG DIF

//Define qual o tipo de informação que cada simbolo nao-terminal carrega 

%type <texto> id var2 soma mult relacional
%type <tdado> tipo_especificador
%type <inteiro> fid
%type <no> programa declaracao_lista declaracao
%type <no> var_declaracao fun_declaracao
%type <no> composto_decl local_declaracoes statement_lista statement
%type <no> expressao_decl selecao_decl iteracao_decl retorno_decl
%type <no> expressao var simples_expressao
%type <no> soma_expressao termo fator ativacao args arg_lista
%type <no> params param_lista param


%% /* Grammar for C- */


programa
    : declaracao_lista {
        $$ = $1;
        raiz_ast = $$;
    }
    ;

declaracao_lista
    : declaracao_lista declaracao {
        $$ = $1;
        adicionar_filho($$, $2);
    }
    | declaracao {
        $$ = criar_no(NO_PROGRAMA, "programa");
        if ($1 != NULL) $$->linha = $1->linha;
        adicionar_filho($$, $1);
    }
    ;

declaracao
    : var_declaracao { $$ = $1; }
    | fun_declaracao { $$ = $1; }
    | error SEMI { yyerrok; $$ = NULL; }
    ;

id
    : ID { $$ = $1; }
    ;

/* regra vazia reduzida logo depois do nome da funcao: guarda a linha do nome */
fid
    : { $$ = linecount; }
    ;

/*
 * Declaracao de variavel: reaproveita o no que "var" ja criou
 * (IDENTIFICADOR ou VETOR) e o transforma em DECLARACAO_VARIAVEL:
 *   valor     = nome da variavel
 *   tipo_dado = int / void
 *   eh_vetor  = 1 se for "nome[N]"  (nesse caso o filho e a expressao do tamanho)
 */
var_declaracao
    : tipo_especificador var SEMI {
        $$ = $2;
        $$->eh_vetor = ($$->tipo == NO_VETOR);
        $$->tipo = NO_DECLARACAO_VARIAVEL;
        $$->tipo_dado = $1;
    }
    | tipo_especificador var error {
        liberar_arvore($2);
        $$ = NULL;
    }
    ;

tipo_especificador
    : INT  { $$ = TIPO_INT; }
    | VOID { $$ = TIPO_VOID; }
    ;

/*
 * Funcao: valor = nome, tipo_dado = tipo de retorno.
 * Filhos SEMPRE na ordem: [LISTA_PARAMS, BLOCO]
 */
fun_declaracao
    : tipo_especificador id fid APAR params FPAR composto_decl {
        $$ = criar_no(NO_DECLARACAO_FUNCAO, $2);
        $$->linha = $3;             /* linha do nome (e nao a do "}" final) */
        $$->tipo_dado = $1;
        adicionar_filho($$, $5);
        adicionar_filho($$, $7);
    }
    ;

/* params nunca e NULL: "void" e erro geram LISTA_PARAMS vazia */
params
    : param_lista { $$ = $1; }
    | VOID { $$ = criar_no(NO_LISTA_PARAMS, "parametros"); }
    | error { $$ = criar_no(NO_LISTA_PARAMS, "parametros"); }
    ;

param_lista
    : param_lista VIR param {
        $$ = $1;
        adicionar_filho($$, $3);
    }
    | param {
        $$ = criar_no(NO_LISTA_PARAMS, "parametros");
        adicionar_filho($$, $1);
    }
    ;

param
    : tipo_especificador id {
        $$ = criar_no(NO_PARAMETRO, $2);
        $$->tipo_dado = $1;
    }
    | tipo_especificador id ACOL FCOL {
        $$ = criar_no(NO_PARAMETRO, $2);
        $$->tipo_dado = $1;
        $$->eh_vetor = 1;
    }
    ;

/* BLOCO sempre tem 2 filhos: [DECLS_LOCAIS, INSTRUCOES] */
composto_decl
    : ACHA local_declaracoes statement_lista FCHA {
        $$ = criar_no(NO_COMANDO_COMPOSTO, "bloco");
        adicionar_filho($$, $2);
        adicionar_filho($$, $3);
    }
    ;

local_declaracoes
    : local_declaracoes var_declaracao {
        $$ = $1;
        adicionar_filho($$, $2);
    }
    | /*epsilon*/ {
        $$ = criar_no(NO_DECLS_LOCAIS, "declaracoes_locais");
    }
    ;

statement_lista
    : statement_lista statement {
        $$ = $1;
        adicionar_filho($$, $2);
    }
    | /*epsilon*/ {
        $$ = criar_no(NO_INSTRUCOES, "instrucoes");
    }
    ;

statement
    : expressao_decl { $$ = $1; }
    | composto_decl { $$ = $1; }
    | selecao_decl { $$ = $1; }
    | iteracao_decl { $$ = $1; }
    | retorno_decl { $$ = $1; }
    | error SEMI { yyerrok; $$ = NULL; }
    ;

/* ";" sozinho gera NO_VAZIO (assim "if (x) ;" continua com 2 filhos) */
expressao_decl
    : expressao SEMI { $$ = $1; }
    | SEMI { $$ = criar_no(NO_VAZIO, "vazio"); }
    ;

/* IF: filhos [condicao, then]  ou  [condicao, then, else] */
selecao_decl
    : IF APAR expressao FPAR statement {
        $$ = criar_no(NO_IF, "if");
        if ($3 != NULL) $$->linha = $3->linha;
        adicionar_filho($$, $3);
        adicionar_filho($$, $5);
    }
    | IF APAR expressao FPAR statement ELSE statement {
        $$ = criar_no(NO_IF, "if-else");
        if ($3 != NULL) $$->linha = $3->linha;
        adicionar_filho($$, $3);
        adicionar_filho($$, $5);
        adicionar_filho($$, $7);
    }
    ;

iteracao_decl
    : WHILE APAR expressao FPAR statement {
        $$ = criar_no(NO_WHILE, "while");
        if ($3 != NULL) $$->linha = $3->linha;
        adicionar_filho($$, $3);
        adicionar_filho($$, $5);
    }
    ;

/* RETURN: sem filho = "return;"   com filho = "return expr;" */
retorno_decl
    : RETURN SEMI {
        $$ = criar_no(NO_RETURN, "return");
    }
    | RETURN expressao SEMI {
        $$ = criar_no(NO_RETURN, "return");
        if ($2 != NULL) $$->linha = $2->linha;
        adicionar_filho($$, $2);
    }
    ;

expressao
    : var ASSIGN expressao {
        $$ = criar_no(NO_ATRIBUICAO, "=");
        if ($1 != NULL) $$->linha = $1->linha;
        adicionar_filho($$, $1);
        adicionar_filho($$, $3);
    }
    | simples_expressao { $$ = $1; }
    | error { $$ = NULL; }     /* sem yyerrok: a regra nao consome token, ver explicacao no chat */
    ;

var
    : id {
        $$ = criar_no(NO_IDENTIFICADOR, $1);
    }
    | id ACOL expressao FCOL {
        $$ = criar_no(NO_VETOR, $1);
        adicionar_filho($$, $3);
    }
    ;

var2
    : id { $$ = $1; }
    ;

simples_expressao
    : soma_expressao relacional soma_expressao {
        $$ = criar_no(NO_OPERADOR, $2);
        if ($1 != NULL) $$->linha = $1->linha;
        adicionar_filho($$, $1);
        adicionar_filho($$, $3);
    }
    | soma_expressao { $$ = $1; }
    ;

relacional
    : MEIG { $$ = "<="; }
    | MEQ  { $$ = "<"; }
    | MAQ  { $$ = ">"; }
    | MAIG { $$ = ">="; }
    | EQ   { $$ = "=="; }
    | DIF  { $$ = "!="; }
    ;

soma_expressao
    : soma_expressao soma termo {
        $$ = criar_no(NO_OPERADOR, $2);
        if ($1 != NULL) $$->linha = $1->linha;
        adicionar_filho($$, $1);
        adicionar_filho($$, $3);
    }
    | termo { $$ = $1; }
    ;

soma
    : SOM { $$ = "+"; }
    | SUB { $$ = "-"; }
    ;

termo
    : termo mult fator {
        $$ = criar_no(NO_OPERADOR, $2);
        if ($1 != NULL) $$->linha = $1->linha;
        adicionar_filho($$, $1);
        adicionar_filho($$, $3);
    }
    | fator { $$ = $1; }
    ;

mult
    : MUL { $$ = "*"; }
    | DIV { $$ = "/"; }
    ;

fator
    : APAR expressao FPAR { $$ = $2; }
    | var { $$ = $1; }
    | ativacao { $$ = $1; }
    | NUM { $$ = criar_no(NO_NUMERO, $1); }
    ;

/* CHAMADA: valor = nome da funcao; filho SEMPRE = LISTA_ARGS (pode ser vazia) */
ativacao
    : var2 APAR args FPAR {
        $$ = criar_no(NO_CHAMADA, $1);
        adicionar_filho($$, $3);
    }
    ;

args
    : arg_lista { $$ = $1; }
    | /*epsilon*/ { $$ = criar_no(NO_LISTA_ARGS, "argumentos"); }
    ;

arg_lista
    : arg_lista VIR expressao {
        $$ = $1;
        adicionar_filho($$, $3);
    }
    | expressao {
        $$ = criar_no(NO_LISTA_ARGS, "argumentos");
        adicionar_filho($$, $1);
    }
    ;

%%

int linecount = 1;
int erros_lexicos = 0;
int erros_sintaticos = 0;

void yyerror(const char *s) {
	erros_sintaticos++;
	printf("Erro Sintatico: '%s' %d\n", yytext, linecount);
}
