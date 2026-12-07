#include "globals.h"
#include "arvore.h"
#include "tabela.h"
#include "semantico.h"

FILE *source  = NULL;

No *raiz_ast = NULL;


int main(int argc, char *argv[]) {
	if (argc != 2) {
		printf("Uso: %s <source_file>\n", argv[0]);
		return 1;
	}

	source = fopen(argv[1], "r");
	if (source == NULL) {
		perror("fopen");
		return -1;
	}
	yyin = source;

	/* yyparse() pode devolver 0 mesmo com erros (a gramatica tem regras "error"
	   que se recuperam), por isso os contadores tambem sao consultados */
	int status = yyparse();

	if (status != 0 || erros_lexicos > 0 || erros_sintaticos > 0) {
		printf("\nCompilacao interrompida: %d erro(s) lexico(s), %d erro(s) sintatico(s).\n",
		       erros_lexicos, erros_sintaticos);
		printf("A analise semantica nao foi executada.\n");
		liberar_arvore(raiz_ast);
		fclose(source);
		return 1;
	}

	/* ===== ANALISE SEMANTICA (erros e avisos saem durante a analise) ===== */
	TabelaSimbolos *tabela = tabela_criar();
	ResultadoSemantico sem = analise_semantica(raiz_ast, tabela);

	/* a arvore sai depois da analise: ja com o tipo inferido de cada expressao */
	printf("\n===== ARVORE SINTATICA =====\n");
	imprimir_arvore(raiz_ast, 0);

	tabela_imprimir(tabela);

	printf("\nAnalise semantica: %d erro(s), %d aviso(s).\n", sem.erros, sem.avisos);

	tabela_liberar(tabela);
	liberar_arvore(raiz_ast);
	fclose(source);
	return (sem.erros > 0) ? 1 : 0;
}