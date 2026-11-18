%{
	#include "globals.h"
	#include "arvore.h"
	#include <stdlib.h>
    #include <string.h>
%}

%union {
    const char *texto;
    No *no;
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
    | declaracao { $$ = criar_no(NO_COMANDO, "programa"); adicionar_filho($$, $1); }
    ;

declaracao
    : var_declaracao { $$ = $1; }
    | fun_declaracao { $$ = $1; }
    | error SEMI { yyerrok; $$ = NULL; }
    ;

id
    : ID { $$ = $1; }
    ;

fid
    : { }
    ;

var_declaracao
    : tipo_especificador var SEMI {
        $$ = criar_no(NO_DECLARACAO_VARIAVEL, "variavel");
        adicionar_filho($$, $2);
    }
    | tipo_especificador var error { $$ = NULL; }
    ;

tipo_especificador
    : INT { }
    | VOID { }
    ;

fun_declaracao
    : tipo_especificador id fid APAR params FPAR composto_decl {
        $$ = criar_no(NO_DECLARACAO_FUNCAO, $2);
        adicionar_filho($$, $5);
        adicionar_filho($$, $7);
    }
    ;

params
    : param_lista { $$ = $1; }
    | VOID { $$ = NULL; }
    | error { $$ = NULL; }
    ;

param_lista
    : param_lista VIR param {
        $$ = $1;
        adicionar_filho($$, $3);
    }
    | param {
        $$ = criar_no(NO_COMANDO, "parametros");
        adicionar_filho($$, $1);
    }
    ;

param
    : tipo_especificador id {
        $$ = criar_no(NO_PARAMETRO, $2);
    }
    | tipo_especificador id ACOL FCOL {
        $$ = criar_no(NO_PARAMETRO, $2);
    }
    ;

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
        $$ = criar_no(NO_COMANDO, "declaracoes_locais");
    }
    ;

statement_lista
    : statement_lista statement {
        $$ = $1;
        adicionar_filho($$, $2);
    }
    | /*epsilon*/ {
        $$ = criar_no(NO_COMANDO, "instrucoes");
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

expressao_decl
    : expressao SEMI { $$ = $1; }
    | SEMI { $$ = NULL; }
    ;

selecao_decl
    : IF APAR expressao FPAR statement {
        $$ = criar_no(NO_IF, "if");
        adicionar_filho($$, $3);
        adicionar_filho($$, $5);
    }
    | IF APAR expressao FPAR statement ELSE statement {
        $$ = criar_no(NO_IF, "if-else");
        adicionar_filho($$, $3);
        adicionar_filho($$, $5);
        adicionar_filho($$, $7);
    }
    ;

iteracao_decl
    : WHILE APAR expressao FPAR statement {
        $$ = criar_no(NO_WHILE, "while");
        adicionar_filho($$, $3);
        adicionar_filho($$, $5);
    }
    ;

retorno_decl
    : RETURN SEMI {
        $$ = criar_no(NO_RETURN, "return");
    }
    | RETURN expressao SEMI {
        $$ = criar_no(NO_RETURN, "return");
        adicionar_filho($$, $2);
    }
    ;

expressao
    : var ASSIGN expressao {
        $$ = criar_no(NO_ATRIBUICAO, "=");
        adicionar_filho($$, $1);
        adicionar_filho($$, $3);
    }
    | simples_expressao { $$ = $1; }
    | error { yyerrok; $$ = NULL; }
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

ativacao
    : var2 APAR args FPAR {
        $$ = criar_no(NO_CHAMADA, $1);
        adicionar_filho($$, $3);
    }
    ;

args
    : arg_lista { $$ = $1; }
    | /*epsilon*/ { $$ = NULL; }
    ;

arg_lista
    : arg_lista VIR expressao {
        $$ = $1;
        adicionar_filho($$, $3);
    }
    | expressao {
        $$ = criar_no(NO_COMANDO, "argumentos");
        adicionar_filho($$, $1);
    }
    ;

%%

int linecount = 1;

void yyerror(const char *s) {
    sintError = 1;
	printf("Erro Sintatico: '%s' %d\n", yytext, linecount);
}