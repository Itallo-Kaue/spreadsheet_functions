/*
    funcionalidade20.c
    Cálculo do comprimento do caminho mínimo entre dois PoPs passando
    obrigatoriamente por um terceiro PoP (parada obrigatória), repetido para
    n consultas. O comprimento é a soma das velocidades, em Mbps.
*/

#include <stdio.h>
#include "funcionalidades.h"
#include "grafo.h"
#include "caminhoMinimo.h"

/* Entrada: os mesmos quatro parâmetros da funcionalidade 17 e a quantidade
   n de consultas; em seguida, n linhas "m origem destino parada". Saída: uma
   linha "Comprimento do caminho entre origem e destino parando em parada:
   valor Mbps" por consulta, com -1 no lugar do valor quando não houver
   caminho. */

void funcionalidade20() {
    /* Monta o grafo uma única vez antes de processar as n consultas */
    Grafo *g = lerEntradaEMontarGrafo();
    if(!g) {
        printf(MSG_FALHA_EXEC);
        return;
    }

    int n;
    if(scanf("%d", &n) != 1) {
        liberarGrafo(g);
        printf(MSG_FALHA_EXEC);
        return;
    }

    for(int i = 0; i < n; i++) {
        int m, origem, destino, parada;
        if(scanf("%d %d %d %d", &m, &origem, &destino, &parada) != 4) break;

        int idxOrigem = buscarVertice(g, origem);
        int idxDestino = buscarVertice(g, destino);
        int idxParada = buscarVertice(g, parada);

        if(idxOrigem == -1 || idxDestino == -1 || idxParada == -1) {
            printf("Comprimento do caminho entre %d e %d parando em %d: -1\n", origem, destino, parada);
            continue;
        }
        /* O menor caminho com parada obrigatória é a soma dos dois trechos:
           origem -> parada e parada -> destino */
        double d1 = menorCaminho(g, idxOrigem, idxParada);
        double d2 = menorCaminho(g, idxParada, idxDestino);

        if(d1 < 0 || d2 < 0) {
            printf("Comprimento do caminho entre %d e %d parando em %d: -1\n", origem, destino, parada);
        } else {
            printf("Comprimento do caminho entre %d e %d parando em %d: %.0f Mbps\n", origem, destino, parada, d1 + d2);
        }
    }

    liberarGrafo(g);
}
