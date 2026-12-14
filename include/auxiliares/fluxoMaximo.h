/*
    fluxoMaximo.h
    Cálculo do fluxo máximo entre dois PoPs pelo algoritmo de Edmonds-Karp
    (Ford-Fulkerson com busca em largura).
*/

#ifndef FLUXOMAXIMO_H
#define FLUXOMAXIMO_H
#include "grafo.h"

/* Retorna o fluxo máximo, em Mbps, entre os PoPs idOrigem e idDestino, ou -1
   se algum deles não existir, se forem o mesmo PoP ou se não houver caminho
   entre eles. */

double calcularFluxoMaximo(Grafo *g, int idOrigem, int idDestino);
#endif
