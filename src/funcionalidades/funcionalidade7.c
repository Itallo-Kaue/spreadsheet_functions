/*
    funcionalidade7.c
    Atualização dos registros que satisfazem um critério de busca.
    Corresponde ao comando UPDATE da linguagem SQL.
*/

#include <stdio.h>
#include <stdlib.h>
#include "funcionalidades.h"
#include "busca.h"
#include "fornecidas.h"
#include "registro.h"

/* Entrada: o nome do arquivo de dados e a quantidade n de atualizações; para
   cada uma, a quantidade m de campos de busca com seus pares "nomeCampo" e
   "valor" e, em seguida, a quantidade p de campos a alterar com seus pares.
   Saída: o binarioNaTela do arquivo de dados. */

void Funcionalidade_7() {
    char nomeArquivo[TAM_NOME_ARQUIVO];
    int n;
    if (scanf("%63s %d", nomeArquivo, &n) != 2) return;
    /* Status '0' do início ao fim das atualizações. */
    Cabecalho cab;
    FILE *bin = abrirArquivoBinario(nomeArquivo, &cab);
    if (bin == NULL) {
        printf(MSG_FALHA);
        return;
    }
    for (int i = 0; i < n; i++) {
        int m;
        if (scanf("%d", &m) != 1) break;
        Criterio *busca = lerCriterios(m);
        int p;
        if (scanf("%d", &p) != 1) {
            free(busca);
            break;
        }
        Criterio *novos = lerCriterios(p);
        if (busca == NULL || novos == NULL) {
            free(busca); free(novos); continue;
        }
        /* Como os registros têm tamanho fixo, o registro atualizado sempre
           cabe no mesmo lugar: aplica os p campos novos em memória e regrava
           no mesmo RRN. Depois, a varredura continua no RRN seguinte. */
        Registro reg;
        int rrn;
        iniciarBusca(bin);
        while (buscarProximo(bin, busca, m, &reg, &rrn)) {
            for (int k = 0; k < p; k++) AtualizarCampo(&reg, &novos[k]);
            escreverRegistroPorRRN(bin, &reg, rrn);
            fseek(bin, byteOffset(rrn + 1), SEEK_SET);
        }
        free(novos); free(busca);
    }
    fecharArquivoBinario(bin, &cab);
    BinarioNaTela(nomeArquivo);
}
