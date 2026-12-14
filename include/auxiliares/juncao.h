/*
    juncao.h
    Junção por intercalação (merge join) do arquivo de PoPs com o arquivo de
    conexões, ambos ordenados pelo campo idPoPs.
*/

#ifndef JUNCAO_H
#define JUNCAO_H

/* Junta os dois arquivos pelo idPoPs e imprime cada PoP seguido das suas
   conexões. Retorna a quantidade de linhas impressas (0 se nenhum PoP tiver
   conexão) ou -1 se algum arquivo não existir ou estiver inconsistente. */

int juncaoPoPsConectaPoPs(const char *arqPoPs, const char *arqConecta);
#endif
