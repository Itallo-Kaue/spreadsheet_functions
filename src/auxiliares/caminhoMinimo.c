/*
    caminhoMinimo.c
    Implementação do caminho mínimo usado pela funcionalidade 20, pelo
    algoritmo de Dijkstra na versão com vetor (O(V²)). O comprimento de um
    caminho é a soma das velocidades das arestas, em Mbps.
*/

#include <stdlib.h>
#include <float.h>
#include "caminhoMinimo.h"

/* Calcula o caminho mínimo entre os vértices nas posições indiceOrigem e
   indiceDestino. dist guarda a menor distância conhecida até cada vértice e
   fechado marca os vértices cuja distância já é definitiva. A cada volta, o
   vértice aberto de menor distância é fechado e as suas arestas são
   relaxadas. Como todas as velocidades são positivas, a distância de um
   vértice fechado não muda mais, o que garante a resposta certa.
   Retorna -1 se o destino não puder ser alcançado. */

double menorCaminho(Grafo *g, int indiceOrigem, int indiceDestino) {
    int n = g->numVertices;
    double *dist = malloc(sizeof(double) * n);
    int *fechado = calloc(n, sizeof(int));

    /* No início, só a origem tem distância conhecida (zero); as demais
       ficam "infinitas" (DBL_MAX). */
    for(int i = 0; i < n; i++) dist[i] = DBL_MAX;
    dist[indiceOrigem] = 0;

    for(int k = 0; k < n; k++) {
        int u = -1;
        double menor = DBL_MAX;

        /* Escolhe o vértice aberto de menor distância. */
        for(int i = 0; i < n; i++) {
            if(!fechado[i] && dist[i] < menor) {
                menor = dist[i];
                u = i;
            }
        }

        /* Para se não sobrar vértice alcançável ou se o escolhido for o
           destino, cuja distância já é a mínima. */
        if(u == -1 || u == indiceDestino) break;
        fechado[u] = 1;

        /* Relaxamento: passar por u pode encurtar o caminho até v. */
        for(Aresta *a = g->vertices[u].adjacentes; a != NULL; a = a->prox) {
            int v = a->indiceDestino;
            double peso = a->velocidadeGbps * 1024.0;
            if(!fechado[v] && dist[u] + peso < dist[v]) {
                dist[v] = dist[u] + peso;
            }
        }
    }

    double resp = dist[indiceDestino] < DBL_MAX ? dist[indiceDestino] : -1;
    free(dist);
    free(fechado);
    return resp;
}
