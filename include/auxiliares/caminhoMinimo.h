/*
    caminhoMinimo.h
    Cálculo do caminho mínimo entre dois vértices pelo algoritmo de Dijkstra,
    em que o comprimento é a soma das velocidades das arestas, em Mbps.
*/

#ifndef CAMINHOMINIMO_H
#define CAMINHOMINIMO_H
#include "grafo.h"

/* Retorna o comprimento do caminho mínimo, em Mbps, entre os vértices nas
   posições indiceOrigem e indiceDestino do vetor, ou -1 se não houver
   caminho. */

double menorCaminho(Grafo *g, int indiceOrigem, int indiceDestino);
#endif
