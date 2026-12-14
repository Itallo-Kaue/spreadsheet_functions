# Makefile
# Compilação do trabalho de Estrutura de Dados III.
# apps/main.c                 ponto de entrada do programa
# src/funcionalidades/*.c     uma funcionalidade por arquivo
# src/auxiliares/*.c          módulos auxiliares (arquivos, índice, grafo...)
# include/funcionalidades/    cabeçalho das funcionalidades
# include/auxiliares/         cabeçalhos dos módulos auxiliares

CC     = gcc
CFLAGS = -std=c99 -Wall -Wextra -Iinclude/funcionalidades -Iinclude/auxiliares
EXEC   = programaTrab

# A diretiva all contém apenas o comando de compilação e a diretiva run
# apenas o comando de execução, conforme exigido pela especificação.
all:
	$(CC) $(CFLAGS) -o $(EXEC) apps/main.c src/funcionalidades/*.c src/auxiliares/*.c

run:
	./$(EXEC)

valgrind:
	valgrind --leak-check=full --show-leak-kinds=all ./$(EXEC)

# Remove os arquivos gerados pela compilação.
clean:
	rm -f $(EXEC)

.PHONY: all run valgrind clean