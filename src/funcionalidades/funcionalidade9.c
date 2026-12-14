/*
    funcionalidade9.c
    Criação do arquivo de índice primário sobre o campo idPoPs a partir do
    arquivo de dados. Corresponde ao comando CREATE INDEX da linguagem SQL.
*/

#include <stdio.h>
#include "funcionalidades.h"
#include "registroPoPs.h"
#include "indicePrimario.h"
#include "fornecidas.h"

/* Entrada: o nome do arquivo de dados e o nome do arquivo de índice a ser
   criado. Saída: o binarioNaTela do índice, ou a mensagem de falha. */

void funcionalidade9() {
    char arqBin[TAM_NOME_ARQUIVO], arqIdx[TAM_NOME_ARQUIVO];
    if (scanf("%63s %63s", arqBin, arqIdx) != 2) return;

    /* O arquivo de dados só é lido; se não existir ou estiver inconsistente,
       o índice nem chega a ser criado. */
    FILE *f = fopen(arqBin, "rb");
    if (!f) { printf(MSG_FALHA); return; }
    CabecalhoPoPs cab = lerCabecalhoPoPs(f);
    if (cab.status == '0') { printf(MSG_FALHA); fclose(f); return; }

    /* O arquivo de índice é criado com status '0' antes de qualquer
       entrada ser montada ou gravada. */
    FILE *fIdx = iniciarGravacaoIndice(arqIdx);
    if (!fIdx) { printf(MSG_FALHA); fclose(f); return; }

    /* Monta em memória um par (idPoPs, byteOffset) por registro válido,
       ordena pelo idPoPs e grava tudo; só então o status passa a '1'. */
    IndiceArray *idx = criarIndiceDeDados(f, cab.proxByteOffset);
    ordenarIndice(idx);
    finalizarGravacaoIndice(fIdx, idx);

    liberarIndice(idx);
    fclose(f);
    binarioNaTela(arqIdx);
}
