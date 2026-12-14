/*
    funcionalidade10.c
    Listagem de todos os registros não removidos do arquivo de dados dos PoPs.
    Corresponde ao comando SELECT da linguagem SQL, sem a cláusula WHERE.
*/

#include <stdio.h>
#include "funcionalidades.h"
#include "registroPoPs.h"
#include "utilPoPs.h"

/* Entrada: o nome do arquivo de dados. Saída: uma linha por registro não
   removido, ou "Registro inexistente." se não houver nenhum. */

void funcionalidade10() {
    char arqBin[TAM_NOME_ARQUIVO];
    if (scanf("%63s", arqBin) != 1) return;
    FILE *f = fopen(arqBin, "rb");
    if (!f) { printf(MSG_FALHA); return; }
    CabecalhoPoPs c = lerCabecalhoPoPs(f);
    if (c.status == '0') { printf(MSG_FALHA); fclose(f); return; }

    /* Leitura sequencial do primeiro registro (byte 25) até o
       proxByteOffset. A posição é controlada somando o tamanhoRegistro de
       cada registro lido, em vez de consultar o ftell a cada volta. Os
       removidos são pulados pela própria lerRegistroPoPs e não são
       impressos. */
    int64_t offsetAtual = 25;
    int encontrados = 0;
    fseek(f, offsetAtual, SEEK_SET);
    while (offsetAtual < c.proxByteOffset) {
        RegistroPoPs r = lerRegistroPoPs(f);
        if (r.removido == '2') break;      /* fim inesperado do arquivo */
        if (ImprimirRegistroPoPs(&r)) encontrados++;
        offsetAtual += r.tamanhoRegistro;
        liberarRegistroPoPs(&r);
    }
    if (!encontrados) printf(MSG_INEXISTENTE);
    fclose(f);
}
