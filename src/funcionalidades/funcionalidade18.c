/*
    funcionalidade18.c
    Contagem dos ciclos simples do grafo da topologia da rede, isto é, dos
    grupos de PoPs interligados ciclicamente.
*/

#include <stdio.h>
#include "funcionalidades.h"
#include "grafo.h"
#include "ciclos.h"

/* Entrada: os mesmos quatro parâmetros da funcionalidade 17. Saída:
   "Quantidade de ciclos: X" (0 se o grafo for acíclico), ou a mensagem de
   falha. */

void funcionalidade18() {
    Grafo *g = lerEntradaEMontarGrafo();
    if(!g) {
        printf(MSG_FALHA_EXEC);
        return;
    }

    printf("Quantidade de ciclos: %lld\n", contarCiclosSimples(g));
    liberarGrafo(g);
}
