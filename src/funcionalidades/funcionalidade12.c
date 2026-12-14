/*
    funcionalidade12.c
    Remoção lógica dos registros que satisfazem um critério de busca, com
    reaproveitamento dinâmico de espaço por meio da lista de registros
    removidos e atualização do índice primário. Corresponde ao comando DELETE
    da linguagem SQL.
*/

#include <stdio.h>
#include <stdlib.h>
#include "funcionalidades.h"
#include "buscaPoPs.h"
#include "indicePrimario.h"
#include "listaRemovidos.h"
#include "fornecidas.h"

/* Entrada: o nome do arquivo de dados, o nome do índice e a quantidade n de
   remoções; para cada remoção, a quantidade m de campos seguida dos pares
   "nomeCampo" e "valor". Saída: o binarioNaTela do arquivo de dados e o do
   índice. */

void funcionalidade12() {
    char arqBin[TAM_NOME_ARQUIVO], arqIdx[TAM_NOME_ARQUIVO];
    int n;
    if (scanf("%63s %63s %d", arqBin, arqIdx, &n) != 3) return;

    /* O índice é carregado para a memória e validado antes de abrir o
       arquivo de dados: com índice inválido, nada é alterado. */
    IndiceArray *idx = carregarIndice(arqIdx);
    if (!idx) {
        printf(MSG_FALHA);
        return;
    }

    FILE *f = fopen(arqBin, "rb+");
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

    /* Os dois arquivos são marcados como inconsistentes ('0') logo no
       início e só voltam para '1' depois que todas as remoções terminarem. */
    cab.status = '0';
    escreverCabecalhoPoPs(f, &cab);
    FILE *fIdx = iniciarGravacaoIndice(arqIdx);

    for (int i = 0; i < n; i++) {
        int m;
        if (scanf("%d", &m) != 1) break;
        CriterioPoPs *crit = lerCriteriosPoPs(m);
        if (!crit) continue;

        /* Varre o arquivo e remove cada registro que satisfaz os critérios:
           tira o idPoPs do índice em memória, troca os bytes de dados por
           lixo e encadeia o espaço na lista de removidos. Tudo isso só mexe
           no cabeçalho em memória (nroPoPs, nroRegRem e topoLista). */
        RegistroPoPs reg;
        int64_t offsetAtual, proximoOffset;
        iniciarBuscaPoPs(f, &proximoOffset);
        while (buscarProximoPoPs(f, crit, m, &reg, &offsetAtual, &proximoOffset, cab.proxByteOffset)) {
            reg.removido = REMOVIDO;
            removerDoIndice(idx, reg.idPoPs);
            preencherComLixoRegistroPoPs(&reg);
            inserirNaLista(f, &cab, &reg, offsetAtual);
            cab.nroPoPs--;
            liberarRegistroPoPs(&reg);
        }
        free(crit);
    }

    /* Fim das remoções: o cabeçalho, que ficou em memória, é gravado uma
       única vez com status '1', e o índice é regravado e marcado como
       consistente. */
    cab.status = '1';
    escreverCabecalhoPoPs(f, &cab);
    finalizarGravacaoIndice(fIdx, idx);
    liberarIndice(idx);
    fclose(f);
    binarioNaTela(arqBin);
    binarioNaTela(arqIdx);
}
