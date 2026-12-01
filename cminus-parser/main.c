#include "globals.h"
#include "arvore.h"

FILE *source  = NULL;

No *raiz_ast = NULL;

int sintError = 0;

int main(int argc, char *argv[]) {
	if (argc != 2) {
		printf("Uso: %s <source_file>\n", argv[0]);
		return 0;
	}

	source = fopen(argv[1], "r");
	if (source == NULL) {
		perror("fopen");
		return -1;
	}
	
	yyin = source;
	
    yyparse();

	//Aqui chamar a análise semântica somente se erros_sintacos = 0

	if(sintError == 0){
	printf("\n===== ARVORE SINTATICA =====\n");

	imprimir_arvore(raiz_ast, 0);

	liberar_arvore(raiz_ast);
	}

    fclose(source);
	return 0;
}