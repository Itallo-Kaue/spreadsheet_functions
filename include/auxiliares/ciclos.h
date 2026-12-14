/*
    ciclos.h
    Contagem dos ciclos simples do grafo não direcionado por meio de busca em
    profundidade com backtracking.
*/

#ifndef CICLOS_H
#define CICLOS_H
#include "grafo.h"

/* Retorna a quantidade de ciclos simples (com 3 ou mais vértices) do grafo. */

long long contarCiclosSimples(Grafo *g);
#endif
