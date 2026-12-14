/*
    ordenacao.h
    Ordenação em memória dos arquivos de dados do Trabalho 1 (conectaPoPs) e
    do Trabalho 2 (PoPs) por um ou mais campos, gerando um novo arquivo sem
    os registros logicamente removidos.
*/

#ifndef ORDENACAO_H
#define ORDENACAO_H

/* Campos que podem ser usados na ordenação. */
typedef enum {
    CAMPO_ID_POPS, CAMPO_ID_POPS_CONECTADO, CAMPO_VELOCIDADE, CAMPO_UNIDADE,   /* T1 */
    CAMPO_NOME_POPS, CAMPO_NOME_PAIS, CAMPO_SIGLA_PAIS,                        /* T2 */
    CAMPO_INVALIDO
} CampoOrdenacao;

/* Converte o nome do campo lido da entrada no valor do enum. Retorna
   CAMPO_INVALIDO se o campo não existir no tipo de arquivo informado (1 para
   conectaPoPs e 2 para PoPs). */

CampoOrdenacao converterNomeCampo(const char *nome, int tipoArquivo);

/* Ordena o arquivo de conexões (tipo 1) pelos n campos informados e grava o
   resultado no arquivo de saída. Retorna 1 em caso de sucesso e 0 em caso de
   falha. */

int ordenarArquivoConectaPoPs(const char *entrada, const char *saida, const CampoOrdenacao *campos, int n);

/* Ordena o arquivo de PoPs (tipo 2) pelos n campos informados e grava o
   resultado no arquivo de saída, sem lixo nos registros. Retorna 1 em caso
   de sucesso e 0 em caso de falha. */

int ordenarArquivoPoPs(const char *entrada, const char *saida, const CampoOrdenacao *campos, int n);
#endif
