/*
    funcionalidade19.c
    Cálculo do fluxo máximo de transmissão de dados entre dois PoPs, com base
    nas velocidades dos enlaces, repetido para n pares de PoPs.
*/

#include <stdio.h>
#include "funcionalidades.h"
#include "grafo.h"
#include "fluxoMaximo.h"

/* Entrada: os mesmos quatro parâmetros da funcionalidade 17 e a quantidade
   n de consultas; em seguida, n linhas "m origem destino". Saída: uma linha
   "Fluxo máximo entre origem e destino: valor Mbps" por consulta, com -1 no
   lugar do valor quando não for possível calculá-lo. */

void funcionalidade19() {
    Grafo *g = lerEntradaEMontarGrafo();
    if(!g) {
        printf(MSG_FALHA_EXEC);
        return;
    }

    /* O grafo é montado uma única vez e usado em todas as consultas. */
    int n;
    if(scanf("%d", &n) != 1) {
        liberarGrafo(g);
        printf(MSG_FALHA_EXEC);
        return;
    }

    for(int i = 0; i < n; i++) {
        int m, origem, destino;
        if(scanf("%d %d %d", &m, &origem, &destino) != 3) break;

        double fluxo = calcularFluxoMaximo(g, origem, destino);
        if(fluxo < 0) {
            printf("Fluxo máximo entre %d e %d: -1\n", origem, destino);
        } else {
            printf("Fluxo máximo entre %d e %d: %.0f Mbps\n", origem, destino, fluxo);
        }
    }

    liberarGrafo(g);
}
