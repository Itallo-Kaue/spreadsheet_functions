/*
    funcionalidade17.c
    Geração do grafo não direcionado e ponderado que representa a topologia
    da rede, a partir dos arquivos de PoPs e de conexões, e impressão das
    suas listas de adjacências.
*/

#include <stdio.h>
#include "funcionalidades.h"
#include "grafo.h"

/* Entrada: o nome do arquivo de PoPs, o campo de junção, o nome do arquivo
   de conexões e o campo de junção. Saída: uma linha por vértice com aresta,
   com as arestas e as velocidades em Mbps, ou a mensagem de falha. A leitura
   da entrada e a montagem do grafo ficam em lerEntradaEMontarGrafo
   (grafo.c). */

void funcionalidade17() {
    Grafo *g = lerEntradaEMontarGrafo();
    if(!g) {
        printf(MSG_FALHA_EXEC);
        return;
    }

    imprimirGrafo(g);
    liberarGrafo(g);
}
