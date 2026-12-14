/*
    ciclos.c
    Implementação da contagem de ciclos simples usada pela funcionalidade 18.
    Um ciclo simples volta ao vértice de origem sem repetir nenhum outro
    vértice. A contagem é feita por busca em profundidade com backtracking.
*/

#include <stdlib.h>
#include "ciclos.h"

/* Busca em profundidade recursiva a partir do vértice atual, num caminho que
   começou no vértice s e já tem tamanho vértices. noCaminho marca os
   vértices do caminho atual, para que nenhum se repita.
   Voltar a s conta um ciclo só se o caminho tiver 3 ou mais vértices: em
   grafo não direcionado, ir de A para B e voltar pela mesma aresta (A-B-A)
   não é ciclo. Além disso, só são visitados vértices de índice maior que s,
   de modo que cada ciclo é encontrado apenas a partir do seu menor vértice.
   Ao voltar da recursão, o vértice é desmarcado (backtracking). */

static void explorar(Grafo *g, int s, int atual, int tamanho, int *noCaminho, long long *cont) {
    for(Aresta *a = g->vertices[atual].adjacentes; a != NULL; a = a->prox) {
        int w = a->indiceDestino;
        if(w == s && tamanho >= 3) {
            (*cont)++;
        } else if(w > s && !noCaminho[w]) {
            noCaminho[w] = 1;
            explorar(g, s, w, tamanho + 1, noCaminho, cont);
            noCaminho[w] = 0;
        }
    }
}

/* Começa uma busca em cada vértice s e soma os ciclos encontrados. Mesmo com
   a regra do menor vértice, cada ciclo ainda é encontrado duas vezes, uma em
   cada sentido (A-B-C-A e A-C-B-A), por isso o total é dividido por 2. */

long long contarCiclosSimples(Grafo *g) {
    int *noCaminho = calloc(g->numVertices, sizeof(int));
    long long total = 0;

    for(int s = 0; s < g->numVertices; s++) {
        noCaminho[s] = 1;
        explorar(g, s, s, 1, noCaminho, &total);
        noCaminho[s] = 0;
    }

    free(noCaminho);
    /* Cada ciclo foi contado uma vez em cada sentido. */
    return total / 2;
}
