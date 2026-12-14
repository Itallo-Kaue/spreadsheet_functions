/*
    funcionalidade15.c
    Ordenação de um arquivo de dados do Trabalho 1 ou do Trabalho 2 por um
    ou mais campos, gerando um novo arquivo sem os registros removidos.
    Corresponde à cláusula ORDER BY da linguagem SQL.
*/

#include <stdio.h>
#include <stdlib.h>
#include "funcionalidades.h"
#include "ordenacao.h"
#include "fornecidas.h"

/* Entrada: o nome do arquivo de entrada, o tipo do arquivo (1 para
   conectaPoPs e 2 para PoPs), o nome do arquivo de saída e a quantidade n de
   campos; em seguida, n linhas "m nomeCampo", em que m é a posição do campo
   na ordem de ordenação. Saída: o binarioNaTela do arquivo ordenado, ou a
   mensagem de falha. */

void funcionalidade15() {
    char entrada[TAM_NOME_ARQUIVO];
    char saida[TAM_NOME_ARQUIVO];
    int tipoArquivo, n;

    if(scanf("%63s %d %63s %d", entrada, &tipoArquivo, saida, &n) != 4) {
    printf(MSG_FALHA);
    return;
}

    if((tipoArquivo != 1 && tipoArquivo != 2) || n <= 0) {
        printf(MSG_FALHA);
        return;
    }

    /* campos[i] é o (i+1)º campo de ordenação. Começa todo inválido, o que
       permite detectar uma posição m repetida. */
    CampoOrdenacao *campos = malloc(sizeof(CampoOrdenacao) * n);
    for(int i = 0; i < n; i++) campos[i] = CAMPO_INVALIDO;

    /* Lê as n linhas e guarda cada campo na posição m - 1. A entrada é
       inválida se m estiver fora de 1..n, se repetir uma posição ou se o
       campo não existir no tipo de arquivo. */
    int ok = 1;
    for(int i = 0; i < n; i++) {
        int m;
        char nomeCampo[64];
        if(scanf("%d %63s", &m, nomeCampo) != 2) {
            ok = 0;
            break;
        }

        if(m < 1 || m > n || campos[m - 1] != CAMPO_INVALIDO) {
            ok = 0;
        } else {
            campos[m - 1] = converterNomeCampo(nomeCampo, tipoArquivo);
            if(campos[m - 1] == CAMPO_INVALIDO) ok = 0;
        }
    }

    if(!ok) {
        free(campos);
        printf(MSG_FALHA);
        return;
    }

    /* Ordena conforme o tipo do arquivo. */
    if(tipoArquivo == 1) ok = ordenarArquivoConectaPoPs(entrada, saida, campos, n);
    else ok = ordenarArquivoPoPs(entrada, saida, campos, n);

    free(campos);

    if(!ok) {
        printf(MSG_FALHA);
        return;
    }

    binarioNaTela(saida);
}
