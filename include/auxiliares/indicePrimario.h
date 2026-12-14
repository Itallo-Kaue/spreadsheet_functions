/*
    indicePrimario.h
    Índice primário sobre o campo idPoPs, mantido em memória como um vetor
    ordenado de pares (idPoPs, byteOffset).
*/

#ifndef INDICEPRIMARIO_H
#define INDICEPRIMARIO_H
#include <stdint.h>
#include <stdio.h>

/* Entrada do índice (12 bytes no arquivo) */
typedef struct {
    int idPoPs;         /* Chave de busca                          - 4 bytes. */
    int64_t byteOffset; /* Posição do registro no arquivo de dados - 8 bytes. */
} IndiceEntry;

/* Vetor dinâmico com as entradas do índice, ordenado pelo idPoPs. */
typedef struct {
    IndiceEntry *entradas;  /* Vetor de entradas.                 */
    int tamanho;            /* Quantidade de entradas usadas.     */
    int capacidade;         /* Quantidade de entradas alocadas.   */
} IndiceArray;

/* Monta o índice a partir dos registros não removidos do arquivo de dados. */

IndiceArray* criarIndiceDeDados(FILE *f, int64_t limite);

/* Ordena as entradas pelo idPoPs. */

void ordenarIndice(IndiceArray *indice);

/* Cria o arquivo de índice já com status '0' (inconsistente). Deve ser
   chamada no início da funcionalidade, antes de qualquer entrada ser
   inserida. Retorna NULL em caso de falha. */

FILE *iniciarGravacaoIndice(const char *arqIdx);

/* Grava todas as entradas depois do status, troca o status para '1'
   (consistente) e fecha o arquivo. Chamada ao final da funcionalidade. */

void finalizarGravacaoIndice(FILE *f, IndiceArray *indice);

/* Carrega o índice do disco; retorna NULL se não existir ou estiver
   inconsistente. */

IndiceArray* carregarIndice(const char *arqIdx);

/* Libera a memória do índice. */

void liberarIndice(IndiceArray *indice);

/* Busca binária pelo idPoPs; retorna 1 e o byteOffset em outOffset se
   encontrar. */

int buscarNoIndice(IndiceArray *indice, int idBusca, int64_t *outOffset);

/* Insere um par (idPoPs, offset) mantendo o índice ordenado. */

void inserirNoIndice(IndiceArray *indice, int idPoPs, int64_t offset);

/* Remove a entrada do idPoPs informado, se existir. */

void removerDoIndice(IndiceArray *indice, int idPoPs);
#endif
