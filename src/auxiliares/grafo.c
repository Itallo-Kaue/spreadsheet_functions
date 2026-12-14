/*
    grafo.c
    Implementação do grafo não direcionado e ponderado usado pelas
    funcionalidades 17 a 20. Os vértices (PoPs) ficam num vetor ordenado pelo
    idPoPs, o que permite a busca binária, e as arestas de cada vértice ficam
    numa lista linear ordenada pelo idPoPsConectado. O peso de cada aresta é
    a velocidade em Gbps.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "grafo.h"
#include "registro.h"
#include "registroPoPs.h"
#include "funcionalidades.h"

/* Busca binária pelo idPoPs no vetor de vértices, que já vem ordenado: a
   cada passo compara com o vértice do meio e descarta a metade em que o
   idPoPs não pode estar. Retorna a posição do vértice ou -1 se ele não
   existir. */

int buscarVertice(Grafo *g, int idPoPs) {
    int ini = 0;
    int fim = g->numVertices - 1;

    while(ini <= fim) {
        int meio = (ini + fim) / 2;
        if(g->vertices[meio].idPoPs == idPoPs) return meio;
        if(g->vertices[meio].idPoPs < idPoPs) ini = meio + 1;
        else fim = meio - 1;
    }
    return -1;
}

/* Converte a velocidade para Gbps: 'G' é mantida e 'M' é multiplicada por
   0.0009765625. Esse fator é 1/1024 = 2^-10, uma potência de 2, exata em
   ponto flutuante; por isso converter para Gbps e voltar para Mbps
   (multiplicando por 1024) não gera erro de arredondamento. Retorna -1 se a
   unidade for inválida. */

double converterParaGbps(int velocidade, char unidade) {
    if(unidade == 'G') return (double)velocidade;
    if(unidade == 'M') return (double)velocidade * 0.0009765625;
    return -1;
}

/* Insere uma aresta na lista do vértice v mantendo a ordem crescente de
   idPoPsConectado. A lista é percorrida com dois ponteiros (ant e atual)
   até o primeiro destino maior ou igual ao novo, e a aresta é encaixada
   entre eles. Se já existir aresta para o mesmo destino (conexão repetida
   no arquivo), nada é inserido. */

static void inserirArestaOrdenada(Vertice *v, int idDestino, int indiceDestino, double gbps) {
    Aresta *ant = NULL;
    Aresta *atual = v->adjacentes;

    while(atual != NULL && atual->idPoPsConectado < idDestino) {
        ant = atual;
        atual = atual->prox;
    }

    /* Aresta repetida: o destino já está na lista. */
    if(atual != NULL && atual->idPoPsConectado == idDestino) return;

    Aresta *nova = malloc(sizeof(Aresta));
    nova->idPoPsConectado = idDestino;
    nova->indiceDestino = indiceDestino;
    nova->velocidadeGbps = gbps;
    nova->prox = atual;

    /* Sem anterior, a nova aresta vira o início da lista. */
    if(ant == NULL) v->adjacentes = nova;
    else ant->prox = nova;
}

/* Monta o grafo a partir do arquivo de PoPs (ordenado por idPoPs) e do
   arquivo de conexões. Na fase 1 cada PoP vira um vértice, na mesma ordem
   do arquivo; na fase 2 cada conexão vira uma aresta. Retorna NULL se algum
   arquivo não existir ou estiver inconsistente. */

Grafo *montarGrafo(const char *arqPoPs, const char *arqConecta) {
    FILE *fPoPs = fopen(arqPoPs, "rb");
    if(!fPoPs) return NULL;

    CabecalhoPoPs cabPoPs = lerCabecalhoPoPs(fPoPs);
    if(cabPoPs.status != '1') {
        fclose(fPoPs);
        return NULL;
    }

    /* O vetor de vértices tem uma posição por PoP do arquivo. */
    Grafo *g = malloc(sizeof(Grafo));
    g->numVertices = cabPoPs.nroPoPs;
    g->vertices = malloc(sizeof(Vertice) * (g->numVertices > 0 ? g->numVertices : 1));

    /* Fase 1: um vértice por registro não removido. A posição de cada
       registro é controlada somando os tamanhoRegistro, como no T2. */
    int k = 0;
    int64_t offset = TAM_CABECALHO_POPS;
    while(offset < cabPoPs.proxByteOffset && k < g->numVertices) {
        RegistroPoPs r = lerRegistroPoPs(fPoPs);
        if(r.removido == '2') break;
        offset += r.tamanhoRegistro;

        if(r.removido == NAO_REMOVIDO) {
            /* As strings nomePoPs e nomePais já foram alocadas por
               lerRegistroPoPs. Em vez de copiá-las, os ponteiros passam a
               pertencer ao vértice, e por isso liberarRegistroPoPs não é
               chamada aqui: elas só são liberadas em liberarGrafo. */
            g->vertices[k].idPoPs = r.idPoPs;
            g->vertices[k].nomePoPs = r.nomePoPs;
            g->vertices[k].nomePais = r.nomePais;
            g->vertices[k].siglaPais[0] = r.siglaPais[0];
            g->vertices[k].siglaPais[1] = r.siglaPais[1];
            g->vertices[k].adjacentes = NULL;
            k++;
        } else {
            liberarRegistroPoPs(&r);
        }
    }
    g->numVertices = k;
    fclose(fPoPs);

    /* Fase 2: abre o arquivo de conexões (falha se inconsistente) e
       transforma cada conexão numa aresta. */
    Cabecalho cabCon;
    FILE *fCon = abrirArquivoBinarioLeitura(arqConecta, &cabCon);
    if(!fCon) {
        liberarGrafo(g);
        return NULL;
    }

    for(int i = 0; i < cabCon.proxRRN; i++) {
        Registro r;
        if(!lerRegistro(fCon, &r)) break;
        /* São ignoradas as conexões removidas, os laços (um PoP ligado a ele
           mesmo) e as conexões sem velocidade ou sem unidade. */
        if(r.removido != NAO_REMOVIDO) continue;
        if(r.idPoPs == r.idPoPsConectado) continue;
        if(r.velocidade == INT_NULO || r.unidadeMedida == LIXO) continue;

        /* Também é ignorada a conexão com um PoP que não está no arquivo de
           PoPs. */
        int u = buscarVertice(g, r.idPoPs);
        int v = buscarVertice(g, r.idPoPsConectado);
        if(u == -1 || v == -1) continue;

        double gbps = converterParaGbps(r.velocidade, r.unidadeMedida);
        if(gbps <= 0) continue;

        /* Grafo não direcionado: a aresta entra nas listas dos dois PoPs. */
        inserirArestaOrdenada(&g->vertices[u], r.idPoPsConectado, v, gbps);
        inserirArestaOrdenada(&g->vertices[v], r.idPoPs, u, gbps);
    }

    fclose(fCon);
    return g;
}

/* Imprime o grafo no formato da funcionalidade 17: para cada vértice com ao
   menos uma aresta, uma linha com idPoPs, nomePoPs, nomePais e siglaPais
   (NULO nos campos nulos), seguidos de cada aresta como "idPoPsConectado
   velocidade Mbps". Os vértices sem nenhuma aresta não são impressos. */

void imprimirGrafo(Grafo *g) {
    for(int i = 0; i < g->numVertices; i++) {
        Vertice *v = &g->vertices[i];
        if(v->adjacentes == NULL) continue;

        printf("%d ", v->idPoPs);
        if(v->nomePoPs) printf("%s ", v->nomePoPs);
        else printf("NULO ");

        if(v->nomePais) printf("%s ", v->nomePais);
        else printf("NULO ");

        if(v->siglaPais[0] != LIXO && v->siglaPais[1] != LIXO) {
            printf("%c%c", v->siglaPais[0], v->siglaPais[1]);
        } else {
            printf("NULO");
        }

        /* A velocidade está guardada em Gbps e é impressa em Mbps. */
        for(Aresta *a = v->adjacentes; a != NULL; a = a->prox) {
            printf(" %d %.0f Mbps", a->idPoPsConectado, a->velocidadeGbps * 1024.0);
        }
        printf("\n");
    }
}

/* Libera toda a memória do grafo: para cada vértice, as duas strings e os
   nós da lista de arestas; depois, o vetor de vértices e a estrutura. */

void liberarGrafo(Grafo *g) {
    if(!g) return;
    for(int i = 0; i < g->numVertices; i++) {
        free(g->vertices[i].nomePoPs);
        free(g->vertices[i].nomePais);
        Aresta *atual = g->vertices[i].adjacentes;
        while(atual) {
            Aresta *prox = atual->prox;
            free(atual);
            atual = prox;
        }
    }
    free(g->vertices);
    free(g);
}

/* Lê da entrada padrão os nomes dos dois arquivos e os dois campos de
   junção, confere se os dois campos são idPoPs e monta o grafo. Concentra a
   leitura que é igual nas funcionalidades 17 a 20. Retorna NULL em caso de
   erro. */

Grafo *lerEntradaEMontarGrafo() {
    char arq1[TAM_NOME_ARQUIVO];
    char arq2[TAM_NOME_ARQUIVO];
    char campo1[64];
    char campo2[64];

    if(scanf("%63s %63s %63s %63s", arq1, campo1, arq2, campo2) != 4) {
        return NULL;
    }
    if(strcmp(campo1, "idPoPs") != 0 || strcmp(campo2, "idPoPs") != 0) {
        return NULL;
    }

    return montarGrafo(arq1, arq2);
}
