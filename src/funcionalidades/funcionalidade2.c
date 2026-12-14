/*
    funcionalidade2.c
    Listagem sequencial de todos os registros não removidos do arquivo de
    dados. Corresponde ao comando SELECT sem a cláusula WHERE.
*/

#include <stdio.h>
#include "funcionalidades.h"
#include "registro.h"
#include "util.h"

/* Entrada: o nome do arquivo de dados. Saída: uma linha por registro não
   removido, ou "Registro inexistente." se não houver nenhum. */

void Funcionalidade_2() {
    char nomeArquivo[TAM_NOME_ARQUIVO];
    if (scanf("%63s", nomeArquivo) != 1) return;
    /* Abre só para leitura; falha se o arquivo não existir ou estiver
       inconsistente. */
    Cabecalho cab;
    FILE *bin = abrirArquivoBinarioLeitura(nomeArquivo, &cab);
    if (bin == NULL) {
        printf(MSG_FALHA);
        return;
    }

    /* Lê os registros em sequência, a partir do RRN 0, até o fim do
       arquivo. ImprimirRegistros devolve 0 para os removidos, que não são
       impressos nem contados. */
    Registro reg;
    int impressos = 0;
    while (lerRegistro(bin, &reg)) {
        impressos += ImprimirRegistros(&reg);
    }
    if (impressos == 0) printf(MSG_INEXISTENTE);
    fclose(bin);
}
