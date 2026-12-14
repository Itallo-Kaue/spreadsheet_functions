/*
    fluxoMaximo.c
    Implementação do fluxo máximo usado pela funcionalidade 19, pelo
    algoritmo de Edmonds-Karp: o método de Ford-Fulkerson em que cada caminho
    de aumento é encontrado por busca em largura.
*/

#include <stdlib.h>
#include "fluxoMaximo.h"

/* Calcula o fluxo máximo, em Mbps, entre os PoPs idOrigem e idDestino.
   A rede residual é uma matriz n x n com a capacidade que ainda sobra em
   cada sentido de cada enlace. Enquanto a busca em largura achar um caminho
   da origem ao destino usando só capacidades positivas, o menor valor do
   caminho (gargalo) é somado ao fluxo, subtraído no sentido percorrido e
   somado no sentido contrário. Esse acréscimo no sentido contrário permite
   que um caminho encontrado depois desfaça parte de uma escolha anterior.
   Retorna -1 se a origem ou o destino não existir, se forem o mesmo PoP ou
   se não houver caminho. */

double calcularFluxoMaximo(Grafo *g, int idOrigem, int idDestino) {
    int s = buscarVertice(g, idOrigem);
    int t = buscarVertice(g, idDestino);
    if(s == -1 || t == -1 || s == t) return -1;

    /* Matriz residual zerada, alocada linha a linha. */
    int n = g->numVertices;
    double **residual = malloc(sizeof(double *) * n);
    for(int i = 0; i < n; i++) {
        residual[i] = calloc(n, sizeof(double));
    }

    /* Capacidade inicial de cada enlace, em Mbps. Como cada aresta está nas
       listas dos dois vértices, os dois sentidos recebem a capacidade. */
    for(int u = 0; u < n; u++) {
        for(Aresta *a = g->vertices[u].adjacentes; a != NULL; a = a->prox) {
            residual[u][a->indiceDestino] += a->velocidadeGbps * 1024.0;
        }
    }

    /* pai guarda de onde a busca chegou em cada vértice, para reconstruir o
       caminho; fila é a fila da busca em largura. */
    int *pai = malloc(sizeof(int) * n);
    int *fila = malloc(sizeof(int) * n);
    double fluxo = 0;

    while(1) {
        /* Busca em largura da origem até o destino, só por capacidades
           positivas. pai[v] == -1 indica vértice ainda não alcançado. */
        for(int i = 0; i < n; i++) pai[i] = -1;
        pai[s] = s;

        int ini = 0, fim = 0;
        fila[fim++] = s;

        while(ini < fim && pai[t] == -1) {
            int u = fila[ini++];
            for(int v = 0; v < n; v++) {
                if(pai[v] == -1 && residual[u][v] > 0) {
                    pai[v] = u;
                    fila[fim++] = v;
                }
            }
        }

        /* O destino não foi alcançado: não há mais caminho de aumento. */
        if(pai[t] == -1) break;

        /* Gargalo: a menor capacidade residual do caminho, percorrido do
           destino até a origem pelo vetor pai. */
        double gargalo = -1;
        for(int v = t; v != s; v = pai[v]) {
            int u = pai[v];
            if(gargalo < 0 || residual[u][v] < gargalo) {
                gargalo = residual[u][v];
            }
        }

        /* Atualiza a rede residual ao longo do caminho: desconta o gargalo no
           sentido percorrido e soma no sentido contrário. */
        for(int v = t; v != s; v = pai[v]) {
            int u = pai[v];
            residual[u][v] -= gargalo;
            residual[v][u] += gargalo;
        }

        fluxo += gargalo;
    }

    free(pai);
    free(fila);
    for(int i = 0; i < n; i++) free(residual[i]);
    free(residual);

    return fluxo > 0 ? fluxo : -1;
}
