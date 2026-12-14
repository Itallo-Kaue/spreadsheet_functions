/*
    funcionalidade4.c
    Recuperação de um único registro por acesso direto, a partir do seu RRN.
    O acesso direto só é possível porque os registros têm tamanho fixo.
*/

#include <stdio.h>
#include "funcionalidades.h"
#include "registro.h"
#include "util.h"

/* Entrada: o nome do arquivo de dados e o RRN do registro. Saída: o registro
   naquele RRN, ou "Registro inexistente." se o RRN estiver fora do arquivo
   ou o registro estiver removido. */

void Funcionalidade_4() {
    char nomeArquivo[TAM_NOME_ARQUIVO];
    int rrn;
    if (scanf("%63s %d", nomeArquivo, &rrn) != 2) return;
    Cabecalho cab;
    FILE *bin = abrirArquivoBinarioLeitura(nomeArquivo, &cab);
    if (bin == NULL) {
        printf(MSG_FALHA);
        return;
    }
    /* Antes de ler, confere se o RRN está entre 0 e proxRRN - 1, ou seja,
       se corresponde a um registro que existe no arquivo. A leitura em si
       é um único fseek para 17 + RRN * 18. */
    Registro reg;
    if (rrn < 0 || rrn >= cab.proxRRN || !lerRegistroPorRRN(bin, &reg, rrn)) {
        printf(MSG_INEXISTENTE);
    } else if (!ImprimirRegistros(&reg)) {
        printf(MSG_INEXISTENTE);
    }
    fclose(bin);
}
