/*
    funcionalidade6.c
    Inserção de novos registros no arquivo de dados, com reaproveitamento
    dinâmico do espaço dos registros logicamente removidos. Corresponde ao
    comando INSERT INTO da linguagem SQL.
*/

#include <stdio.h>
#include <stdlib.h>
#include "funcionalidades.h"
#include "busca.h"
#include "fornecidas.h"
#include "pilha.h"
#include "registro.h"

/* Entrada: o nome do arquivo de dados e a quantidade n de inserções; para
   cada inserção, os valores de idPoPs, idPoPsConectado, velocidade e
   unidadeMedida, nessa ordem (NULO para campo nulo). Saída: o binarioNaTela
   do arquivo de dados. */

void Funcionalidade_6() {
    char nomeArquivo[TAM_NOME_ARQUIVO];
    int n;
    if (scanf("%63s %d", nomeArquivo, &n) != 2) return;
    /* Status '0' do início ao fim das inserções. */
    Cabecalho cab;
    FILE *bin = abrirArquivoBinario(nomeArquivo, &cab);
    if (bin == NULL) {
        printf(MSG_FALHA);
        return;
    }
    for (int i = 0; i < n; i++) {
        char valor[TAM_VALOR];
        Registro reg;

        reg.removido = NAO_REMOVIDO;
        reg.encadeamentoPilha = -1;

        /* Monta o registro em memória. Nulo: -1 no inteiro e '$' na
           unidade. */
        LerValorNumerico(valor); reg.idPoPs = atoi(valor);
        LerValorNumerico(valor); reg.idPoPsConectado = atoi(valor);
        LerValorNumerico(valor); reg.velocidade = (valor[0] != '\0') ? atoi(valor) : INT_NULO;
        ScanQuoteString(valor);  reg.unidadeMedida = (valor[0] != '\0') ? valor[0] : LIXO;

        /* Reaproveitamento de espaço: usa o RRN do topo da pilha de
           removidos; se a pilha estiver vazia, o registro vai para o fim
           do arquivo (proxRRN). */
        int rrn = Desempilhar(bin, &cab);
        if (rrn == -1) {
            rrn = cab.proxRRN;
            cab.proxRRN++;
        }
        escreverRegistroPorRRN(bin, &reg, rrn);
    }
    fecharArquivoBinario(bin, &cab);
    BinarioNaTela(nomeArquivo);
}
