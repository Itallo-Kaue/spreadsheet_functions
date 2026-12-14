/*
    funcionalidade11.c
    Recuperação dos registros que satisfazem um critério de busca, usando o
    índice primário quando o idPoPs faz parte do critério e a busca sequencial
    nos demais casos. Corresponde ao comando SELECT ... WHERE da linguagem
    SQL.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "funcionalidades.h"
#include "buscaPoPs.h"
#include "indicePrimario.h"
#include "utilPoPs.h"

/* Entrada: o nome do arquivo de dados, o nome do índice e a quantidade n de
   buscas; para cada busca, a quantidade m de campos seguida dos pares
   "nomeCampo" e "valor". Saída: os registros encontrados em cada busca (ou
   "Registro inexistente."), com uma linha em branco depois de cada busca.
   Esta funcionalidade só lê os arquivos, então nenhum status é alterado. */

void funcionalidade11() {
    char arqBin[TAM_NOME_ARQUIVO], arqIdx[TAM_NOME_ARQUIVO];
    int n;
    if (scanf("%63s %63s %d", arqBin, arqIdx, &n) != 3) return;

    /* O índice é carregado e validado antes de abrir o arquivo de dados. */
    IndiceArray *idx = carregarIndice(arqIdx);
    if (!idx) {
        printf(MSG_FALHA);
        return;
    }

    FILE *f = fopen(arqBin, "rb");
    if (!f) {
        printf(MSG_FALHA);
        liberarIndice(idx);
        return;
    }
    CabecalhoPoPs cab = lerCabecalhoPoPs(f);
    if (cab.status == '0') {
        printf(MSG_FALHA);
        fclose(f);
        liberarIndice(idx);
        return;
    }

    for (int i = 0; i < n; i++) {
        int m;
        if (scanf("%d", &m) != 1) break;
        CriterioPoPs *crit = lerCriteriosPoPs(m);
        if (!crit) continue;

        /* Procura entre os critérios um idPoPs com valor não nulo. Se houver,
           o registro é achado pelo índice; senão a busca é sequencial. */
        int temIdPoPs = 0, idBuscado = -1;
        for (int j = 0; j < m; j++) {
            if (strcmp(crit[j].nomeCampo, "idPoPs") == 0 && crit[j].valor[0] != '\0') {
                temIdPoPs = 1;
                idBuscado = atoi(crit[j].valor);
                break;
            }
        }

        int encontrados = 0;
        if (temIdPoPs) {
            /* Busca binária no índice e acesso direto pelo byteOffset. Como o
               idPoPs é chave primária, há no máximo um resultado, mas os
               outros campos da busca ainda precisam ser conferidos. */
            int64_t off;
            if (buscarNoIndice(idx, idBuscado, &off)) {
                RegistroPoPs r = lerRegistroPorOffset(f, off);
                if (registroSatisfazCriteriosPoPs(&r, crit, m)) {
                    ImprimirRegistroPoPs(&r);
                    encontrados++;
                }
                liberarRegistroPoPs(&r);
            }
        } else {
            /* Sem idPoPs: percorre o arquivo inteiro, imprimindo cada
               registro que satisfaz todos os critérios. */
            RegistroPoPs reg;
            int64_t offsetAtual, proximoOffset;
            iniciarBuscaPoPs(f, &proximoOffset);
            while (buscarProximoPoPs(f, crit, m, &reg, &offsetAtual, &proximoOffset, cab.proxByteOffset)) {
                ImprimirRegistroPoPs(&reg);
                encontrados++;
                liberarRegistroPoPs(&reg);
            }
        }
        if (encontrados == 0) printf(MSG_INEXISTENTE);
        printf("\n");
        free(crit);
    }
    liberarIndice(idx);
    fclose(f);
}
