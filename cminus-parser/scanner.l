%{
	#include "globals.h"
	#include "arvore.h"
	#include "parser.tab.h"
	#include <string.h>
%}

LETRA	[a-zA-Z]
DIGITO	[0-9]

%%
else				{return ELSE;}
if					{return IF;}
int					{return INT;}
return				{return RETURN;}
void				{return VOID;}
while				{return WHILE;}
{LETRA}{LETRA}* {
    yylval.texto = strdup(yytext); //Faz o analisador lexico devolver alem do token, o conteúdo dele (utilizado na geração de AST)
    return ID;
}

{DIGITO}{DIGITO}* {
    yylval.texto = strdup(yytext); //Faz o analisador lexico devolver alem do token, o conteúdo dele (utilizado na geração de AST)
    return NUM;
}
"+"					{return SOM;}
"-"					{return SUB;}
"*"					{return MUL;}
"/"					{return DIV;}
"<="				{return MEIG;}
">="				{return MAIG;}
"=="				{return EQ;}
"!="				{return DIF;}
"<"					{return MEQ;}
">"					{return MAQ;}
"="					{return ASSIGN;}
";"					{return SEMI;}
","					{return VIR;}
"("					{return APAR;}
")"					{return FPAR;}
"["					{return ACOL;}
"]"					{return FCOL;}
"{"					{return ACHA;}
"}"					{return FCHA;}
"/*"    			{
			            int c;
			           	for ( ; ; ) {
			           		while ( (c = input()) != '*' && c != 0 ) {	// Consome o comentario
			           			if (c == '\n') linecount++;
			           		}
			           		if (c == '*') {
			           			while((c = input()) == '*');			// Consome multiplos '*'
			           			if (c == '\n') linecount++;
			           			if (c == '/') break;					// Fim do comentario
			           		}
			           		if (c == 0) {
			           			erros_lexicos++; printf("Erro Lexico: EOF encontrado na linha %d dentro do comentario\n", linecount);								
			           			break;
			           		}

			           	}
			        }
[ ]					{ }
\t					{ }
\r 					{ }
\n 					{ linecount++; }
<<EOF>>				{ return 0; }
.   				{ erros_lexicos++; printf("Erro Lexico: '%s' linha: %d\n", yytext, linecount); }

%%