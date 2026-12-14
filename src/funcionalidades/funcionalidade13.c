/*
    funcionalidade13.c
    Inserção de novos registros, reaproveitando o espaço dos registros
    removidos e impedindo a inserção de um idPoPs repetido. Corresponde ao
    comando INSERT INTO da linguagem SQL.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "funcionalidades.h"
#include "buscaPoPs.h"
#include "indicePrimario.h"
#include "listaRemovidos.h"
#include "fornecidas.h"
#include "registroPoPs.h"

/* Entrada: o nome do arquivo de dados, o nome do índice e a quantidade n de
   inserções; para cada inserção, os valores de idPoPs, nomePoPs, nomePais e
   siglaPais, nessa ordem (NULO para campo nulo). Saída: o binarioNaTela do
   arquivo de dados e o do índice. */

void funcionalidade13() {
    char arqBin[TAM_NOME_ARQUIVO], arqIdx[TAM_NOME_ARQUIVO];
    int n;
    if (scanf("%63s %63s %d", arqBin, arqIdx, &n) != 3) return;

    /* O índice é carregado e validado antes de abrir o arquivo de dados. */
    IndiceArray *idx = carregarIndice(arqIdx);
    if (!idx) {
        printf(MSG_FALHA);
        return;
    }

    FILE *f = fopen(arqBin, "rb+");
    if (!f) {
        printf(MSG_FALHA);
        liberarIndice(idx);
        return;
    }
    CabecalhoPoPs cab = lerCabecalhoPoPs(f);
    if (cab.status == '0') {
        printf(MSG_FALHA);
        fclose(f);
        liberarIndice(idx);
        return;
    }

    /* Os dois arquivos ficam com status '0' do início ao fim das
       inserções. */
    cab.status = '0';
    escreverCabecalhoPoPs(f, &cab);
    FILE *fIdx = iniciarGravacaoIndice(arqIdx);

    for (int i = 0; i < n; i++) {
        char val[100];
        RegistroPoPs reg = {0};
        reg.removido = NAO_REMOVIDO;
        reg.encadeamentoLista = -1;

        LerValorDoCampoPoPs("idPoPs", val);
        reg.idPoPs = atoi(val);

        /* idPoPs já existente (consulta no índice): os outros três campos
           da linha ainda são lidos, para não atrapalhar a leitura da
           próxima inserção, e o registro é descartado. */
        int64_t dummyOff;
        if (buscarNoIndice(idx, reg.idPoPs, &dummyOff)) {
            LerValorDoCampoPoPs("nomePoPs", val);
            LerValorDoCampoPoPs("nomePais", val);
            LerValorDoCampoPoPs("siglaPais", val);
            liberarRegistroPoPs(&reg);
            continue;
        }

        /* Monta o registro em memória. String vazia (NULO) vira NULL e a
           sigla nula vira "$$". */
        LerValorDoCampoPoPs("nomePoPs", val);
        reg.nomePoPs = (val[0] != '\0') ? meu_strdup(val) : NULL;
        LerValorDoCampoPoPs("nomePais", val);
        reg.nomePais = (val[0] != '\0') ? meu_strdup(val) : NULL;
        LerValorDoCampoPoPs("siglaPais", val);
        if (val[0] != '\0') {
            reg.siglaPais[0] = val[0];
            reg.siglaPais[1] = (strlen(val) > 1) ? val[1] : LIXO;
        } else {
            reg.siglaPais[0] = LIXO;
            reg.siglaPais[1] = LIXO;
        }

        /* Worst fit: tenta o maior espaço removido (topo da lista). Se
           couber, o registro herda o tamanhoRegistro do espaço e a sobra
           vira lixo; se não couber, vai para o fim do arquivo e o
           proxByteOffset avança. */
        int tamNecessario = tamanhoDoRegistroPoPs(&reg);
        int tamRecuperado = 0;
        int64_t offsetInsercao = retirarMaior(f, &cab, tamNecessario, &tamRecuperado);
        if (offsetInsercao != -1) {
            reg.tamanhoRegistro = tamRecuperado;
            escreverRegistroPorOffset(f, &reg, offsetInsercao);
        } else {
            reg.tamanhoRegistro = tamNecessario;
            offsetInsercao = cab.proxByteOffset;
            escreverRegistroPorOffset(f, &reg, offsetInsercao);
            cab.proxByteOffset += tamNecessario;
        }

        /* O novo registro entra no índice na posição ordenada. */
        cab.nroPoPs++;
        inserirNoIndice(idx, reg.idPoPs, offsetInsercao);
        liberarRegistroPoPs(&reg);
    }

    /* O cabeçalho é gravado uma única vez, ao final, com status '1'; o
       índice é regravado e também marcado como consistente. */
    cab.status = '1';
    escreverCabecalhoPoPs(f, &cab);
    finalizarGravacaoIndice(fIdx, idx);
    liberarIndice(idx);
    fclose(f);
    binarioNaTela(arqBin);
    binarioNaTela(arqIdx);
}
