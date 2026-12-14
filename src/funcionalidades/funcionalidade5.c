/*
    funcionalidade5.c
    Remoção lógica dos registros que satisfazem um critério de busca, com
    reaproveitamento dinâmico de espaço por meio da pilha de registros
    removidos. Corresponde ao comando DELETE da linguagem SQL.
*/

#include <stdio.h>
#include <stdlib.h>
#include "funcionalidades.h"
#include "busca.h"
#include "fornecidas.h"
#include "pilha.h"
#include "registro.h"

/* Entrada: o nome do arquivo de dados e a quantidade n de remoções; para cada
   remoção, a quantidade m de campos seguida dos pares "nomeCampo" e "valor".
   Saída: o binarioNaTela do arquivo de dados. */

void Funcionalidade_5() {
    char nomeArquivo[TAM_NOME_ARQUIVO];
    int n;
    if (scanf("%63s %d", nomeArquivo, &n) != 2) return;
    /* abrirArquivoBinario já marca o status como '0'; ele só volta a '1'
       em fecharArquivoBinario, depois de todas as remoções. */
    Cabecalho cab;
    FILE *bin = abrirArquivoBinario(nomeArquivo, &cab);
    if (bin == NULL) {
        printf(MSG_FALHA);
        return;
    }
    for (int i = 0; i < n; i++) {
        int m;
        if (scanf("%d", &m) != 1) break;
        Criterio *crit = lerCriterios(m);
        if (crit == NULL) continue;
        /* Para cada registro encontrado: troca os campos de dados por lixo,
           regrava o registro no mesmo RRN e empilha esse RRN na pilha de
           removidos. Como a gravação moveu o arquivo, a varredura continua
           a partir do registro seguinte (RRN + 1). */
        Registro reg;
        int rrn;
        iniciarBusca(bin);
        while (buscarProximo(bin, crit, m, &reg, &rrn)) {
            preencherComLixo(&reg);
            escreverRegistroPorRRN(bin, &reg, rrn);
            Empilhar(bin, &cab, rrn);
            fseek(bin, byteOffset(rrn + 1), SEEK_SET);
        }
        free(crit);
    }

    fecharArquivoBinario(bin, &cab);
    BinarioNaTela(nomeArquivo);
}
