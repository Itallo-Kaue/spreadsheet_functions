/*
    grafo.h
    Definição das estruturas do grafo não direcionado e ponderado que
    representa a topologia da rede, além das operações de construção, busca,
    impressão e liberação. O grafo é guardado como lista de adjacências: um
    vetor de vértices ordenado pelo idPoPs, em que cada vértice aponta para
    uma lista linear de arestas ordenada pelo idPoPsConectado.
*/

#ifndef GRAFO_H
#define GRAFO_H

/* Elemento da lista linear: uma aresta entre o vértice dono da lista e o
   vértice idPoPsConectado. */
typedef struct Aresta {
    int idPoPsConectado;     /* idPoPs do vértice da outra ponta.            */
    int indiceDestino;       /* Posição desse vértice no vetor de vértices.  */
    double velocidadeGbps;   /* Peso da aresta, sempre em Gbps.              */
    struct Aresta *prox;     /* Próxima aresta, em ordem de idPoPsConectado. */
} Aresta;

/* Elemento do vetor: um vértice do grafo, que corresponde a um PoP. */
typedef struct {
    int idPoPs;              /* Identificador do PoP.                        */
    char *nomePoPs;          /* NULL quando nulo.                            */
    char *nomePais;          /* NULL quando nulo.                            */
    char siglaPais[2];       /* '$$' quando nula.                            */
    Aresta *adjacentes;      /* Início da lista linear de arestas.           */
} Vertice;

/* O grafo: vetor de |V| vértices em ordem crescente de idPoPs. */
typedef struct {
    Vertice *vertices;       /* Vetor de vértices.                           */
    int numVertices;         /* Quantidade de vértices no vetor.             */
} Grafo;

/* Monta o grafo a partir do arquivo de PoPs (ordenado por idPoPs) e do
   arquivo de conexões (ordenado por idPoPs e idPoPsConectado). Retorna NULL
   se algum arquivo não existir ou estiver inconsistente. */

Grafo *montarGrafo(const char *arqPoPs, const char *arqConecta);

/* Busca binária pelo idPoPs no vetor de vértices. Retorna a posição do
   vértice ou -1 se ele não existir. */

int buscarVertice(Grafo *g, int idPoPs);

/* Converte uma velocidade para Gbps: 'G' é mantida e 'M' é multiplicada por
   0.0009765625 (1/1024). Retorna -1 se a unidade for inválida. */

double converterParaGbps(int velocidade, char unidade);

/* Imprime, no formato da funcionalidade 17, cada vértice que tem ao menos uma
   aresta, seguido das suas arestas com a velocidade em Mbps. */

void imprimirGrafo(Grafo *g);

/* Libera toda a memória do grafo: listas de arestas, strings dos vértices,
   vetor de vértices e a própria estrutura. */

void liberarGrafo(Grafo *g);

/* Lê da entrada padrão "arq1 campo1 arq2 campo2", confere se os dois campos
   são idPoPs e monta o grafo. Retorna NULL em caso de erro. É usada pelas
   funcionalidades 17 a 20. */

Grafo *lerEntradaEMontarGrafo();
#endif
