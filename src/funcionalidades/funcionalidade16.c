/*
    funcionalidade16.c
    Junção do arquivo de PoPs com o arquivo de conexões pelo campo idPoPs,
    mostrando cada PoP seguido das suas conexões. Corresponde à junção
    (JOIN) do comando SELECT da linguagem SQL.
*/

#include <stdio.h>
#include <string.h>
#include "funcionalidades.h"
#include "juncao.h"

/* Entrada: o nome do arquivo de PoPs, o campo de junção, o nome do arquivo
   de conexões e o campo de junção (os dois devem ser idPoPs). Saída: uma
   linha por PoP com conexão, "Registro inexistente." se nenhum PoP tiver
   conexão, ou a mensagem de falha. */

void funcionalidade16() {
    char arq1[TAM_NOME_ARQUIVO], arq2[TAM_NOME_ARQUIVO];
    char campo1[64], campo2[64];

    if(scanf("%63s %63s %63s %63s", arq1, campo1, arq2, campo2) != 4) {
    printf(MSG_FALHA);
    return;
}

    if(strcmp(campo1, "idPoPs") != 0 || strcmp(campo2, "idPoPs") != 0) {
        printf(MSG_FALHA);
        return;
    }

    /* A junção imprime as linhas e devolve quantas imprimiu, ou -1 em caso
       de erro nos arquivos. */
    int qtd = juncaoPoPsConectaPoPs(arq1, arq2);
    if(qtd == -1) printf(MSG_FALHA);
    else if(qtd == 0) printf(MSG_INEXISTENTE);
}
