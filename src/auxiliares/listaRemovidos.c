/*
    listaRemovidos.c
    Implementação da lista encadeada de registros logicamente removidos, usada
    no reaproveitamento dinâmico de espaço. A lista fica no próprio arquivo de
    dados: o cabeçalho guarda o byteOffset do primeiro removido (topoLista) e
    cada removido guarda o byteOffset do próximo em encadeamentoLista. Ela é
    mantida em ordem decrescente de tamanho, de modo que o topo é sempre o
    maior espaço disponível (estratégia worst fit).

    As rotinas daqui só alteram o cabeçalho em memória (topoLista e
    nroRegRem). Quem grava o cabeçalho no disco é a funcionalidade, uma única
    vez, ao terminar todas as operações.
*/

#include <stdio.h>
#include "listaRemovidos.h"

/* Lê, de um registro removido que está em offset, apenas os campos usados
   pela lista: o tamanhoRegistro e o encadeamentoLista (o byte removido, que
   vem antes do tamanho, é pulado). */

static void lerNoDaLista(FILE *f, int64_t offset, int *tamanho, int64_t *proximo) {
    fseek(f, offset + 1, SEEK_SET);
    fread(tamanho, 4, 1, f);
    fread(proximo, 8, 1, f);
}

/* Insere o registro removido que está em offset na lista, mantendo a ordem
   decrescente de tamanho.

   A lista é percorrida a partir do topo até achar o primeiro removido menor
   ou igual ao novo; o novo entra antes dele. prevOff guarda o removido
   anterior, cujo encadeamentoLista precisa passar a apontar para o novo.
   Se não houver anterior, o novo vira o topo da lista. */

void inserirNaLista(FILE *f, CabecalhoPoPs *c, RegistroPoPs *r, int64_t offset) {
    int64_t currOff = c->topoLista;   /* removido sendo comparado      */
    int64_t prevOff = -1;             /* removido anterior a currOff   */
    while (currOff != -1) {
        int tamAtual;
        int64_t proximo;
        lerNoDaLista(f, currOff, &tamAtual, &proximo);
        if (r->tamanhoRegistro >= tamAtual) break;
        prevOff = currOff;
        currOff = proximo;
    }

    /* O novo removido aponta para o primeiro menor que ele e é gravado no
       arquivo já com os bytes de dados preenchidos com lixo. */
    r->encadeamentoLista = currOff;
    escreverRegistroPorOffset(f, r, offset);

    /* Liga o anterior ao novo: no cabeçalho em memória, se o novo for o
       topo, ou só nos 8 bytes do encadeamentoLista do anterior (que ficam
       depois do removido e do tamanhoRegistro, ou seja, no byte 5). */
    if (prevOff == -1) {
        c->topoLista = offset;
    } else {
        fseek(f, prevOff + 5, SEEK_SET);
        fwrite(&offset, 8, 1, f);
    }
    c->nroRegRem++;
}

/* Estratégia worst fit: como a lista está em ordem decrescente, basta olhar
   o topo. Se o novo registro couber nele, o topo sai da lista, o seu tamanho
   original é devolvido em tamanhoRecuperado e a função retorna o byteOffset
   onde o registro deve ser escrito. Se não couber no maior, não cabe em
   nenhum outro e a função retorna -1 (o registro vai para o fim do
   arquivo). */

int64_t retirarMaior(FILE *f, CabecalhoPoPs *c, int tamanhoNecessario, int *tamanhoRecuperado) {
    if (c->topoLista == -1) return -1;

    int tamTopo;
    int64_t proximo;
    lerNoDaLista(f, c->topoLista, &tamTopo, &proximo);
    if (tamTopo < tamanhoNecessario) return -1;

    int64_t offsetRetornado = c->topoLista;
    c->topoLista = proximo;
    c->nroRegRem--;
    *tamanhoRecuperado = tamTopo;
    return offsetRetornado;
}
