all: exec

parser.tab.c parser.tab.h: parser.y globals.h arvore.h
	bison -d -v -g parser.y

lex.yy.c: scanner.l parser.tab.h globals.h arvore.h
	flex scanner.l

lex.yy.o: lex.yy.c
	gcc -c lex.yy.c

arvore.o: arvore.c arvore.h
	gcc -c arvore.c

tabela.o: tabela.c tabela.h arvore.h
	gcc -c tabela.c

semantico.o: semantico.c semantico.h tabela.h arvore.h
	gcc -c semantico.c

exec: lex.yy.o arvore.o tabela.o semantico.o parser.tab.c main.c globals.h arvore.h tabela.h semantico.h
	g++ -o exec lex.yy.o arvore.o tabela.o semantico.o parser.tab.c main.c -ly -lfl

clean:
	rm -f exec lex.yy.c lex.yy.o arvore.o tabela.o semantico.o parser.tab.c parser.tab.h parser.output parser.gv

.PHONY: all clean