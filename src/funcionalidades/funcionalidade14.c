/*
    funcionalidade14.c
    Atualização dos registros que satisfazem um critério de busca. Como os
    registros têm tamanho variável, o registro é atualizado no próprio lugar
    quando cabe e, caso contrário, é removido e reinserido em outra posição.
    Corresponde ao comando UPDATE da linguagem SQL.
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

/* Devolve uma cópia do registro com as strings duplicadas, de modo que a
   cópia continue válida depois que as strings do original forem liberadas
   (uma cópia simples da struct compartilharia os mesmos ponteiros). */

static RegistroPoPs clonarRegistroPoPs(RegistroPoPs *r) {
    RegistroPoPs copia = *r;
    copia.nomePoPs = meu_strdup(r->nomePoPs);
    copia.nomePais = meu_strdup(r->nomePais);
    return copia;
}

/* Aplica os p campos novos a um registro já lido, que está no byteOffset
   offset_atual, e o regrava no arquivo, mantendo o índice coerente. O
   cabeçalho é alterado só em memória e gravado pela funcionalidade no fim.

   Se o novo idPoPs já pertencer a outro registro, a troca da chave é
   desfeita. Se o registro atualizado couber no espaço antigo, ele é regravado
   no mesmo lugar e a sobra fica com lixo; senão, o espaço antigo vai para a
   lista de removidos e o registro é reinserido como em uma inserção. */

static void processarAtualizacaoRegistro(FILE *f, CabecalhoPoPs *cab, IndiceArray *idx, int64_t offset_atual, RegistroPoPs *reg, CriterioPoPs *novos, int p) {
    int oldId = reg->idPoPs; 
    int oldTam = reg->tamanhoRegistro;
    
    /* Aplica as alterações no registro em memória. */
    for(int k=0; k<p; k++) {
        AtualizarCampoPoPs(reg, &novos[k]);
    }
    /* Impede que a atualização gere um idPoPs repetido. */
    if (reg->idPoPs != oldId) {
        int64_t dummy;
        if (buscarNoIndice(idx, reg->idPoPs, &dummy)) {
            reg->idPoPs = oldId;
        }
    }
    
    int novoTamNecessario = tamanhoDoRegistroPoPs(reg);
    
    /* Caso 1, cabe no espaço antigo: o tamanhoRegistro original é mantido
       e, se o idPoPs mudou, só a chave do índice é trocada. */
    if(novoTamNecessario <= oldTam) {
        reg->tamanhoRegistro = oldTam;
        escreverRegistroPorOffset(f, reg, offset_atual);
        if(oldId != reg->idPoPs) {
            removerDoIndice(idx, oldId);
            inserirNoIndice(idx, reg->idPoPs, offset_atual);
        }
    } else {
        /* Caso 2, não cabe: guarda uma cópia do registro já atualizado,
           remove logicamente o antigo (com o id original, para tirá-lo do
           índice) e coloca o espaço dele na lista de removidos. */
        RegistroPoPs backup = clonarRegistroPoPs(reg);
        
        reg->idPoPs = oldId; 
        reg->removido = REMOVIDO;
        removerDoIndice(idx, oldId); 
        preencherComLixoRegistroPoPs(reg); 
        reg->tamanhoRegistro = oldTam;
        
        inserirNaLista(f, cab, reg, offset_atual);
        
        /* A cópia é reinserida como um registro novo: no maior removido,
           se couber, ou no fim do arquivo. nroPoPs não muda, pois o
           registro já existia. */
        int tamRecuperado = 0;
        int64_t offsetInsercao = retirarMaior(f, cab, novoTamNecessario, &tamRecuperado);
        if(offsetInsercao != -1) { 
            backup.tamanhoRegistro = tamRecuperado; 
            escreverRegistroPorOffset(f, &backup, offsetInsercao); 
        } else { 
            backup.tamanhoRegistro = novoTamNecessario; 
            offsetInsercao = cab->proxByteOffset; 
            escreverRegistroPorOffset(f, &backup, offsetInsercao); 
            cab->proxByteOffset += novoTamNecessario; 
        }
        inserirNoIndice(idx, backup.idPoPs, offsetInsercao); 
        liberarRegistroPoPs(&backup);
    }
}

/* Entrada: o nome do arquivo de dados, o nome do índice e a quantidade n de
   atualizações; para cada uma, a quantidade m de campos de busca com seus
   pares "nomeCampo" e "valor" e, em seguida, a quantidade p de campos a
   alterar com seus pares. Saída: o binarioNaTela do arquivo de dados e o do
   índice. */

void funcionalidade14() {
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
    if(!f) { 
        printf(MSG_FALHA); 
        liberarIndice(idx);
        return; 
    }
    CabecalhoPoPs cab = lerCabecalhoPoPs(f);
    if(cab.status == '0') { 
        printf(MSG_FALHA); 
        fclose(f); 
        liberarIndice(idx);
        return; 
    }
    /* Os dois arquivos são marcados como inconsistentes ('0') logo no
       início e só voltam para '1' depois de todas as atualizações. */
    cab.status = '0'; 
    escreverCabecalhoPoPs(f, &cab);
    FILE *fIdx = iniciarGravacaoIndice(arqIdx);
    
    for (int i = 0; i < n; i++) {
        int m; if (scanf("%d", &m) != 1) break;
        CriterioPoPs *busca = lerCriteriosPoPs(m);
        int p; if (scanf("%d", &p) != 1) { free(busca); break; }
        CriterioPoPs *novos = lerCriteriosPoPs(p);
        if(!busca || !novos) { if(busca) free(busca); if(novos) free(novos); continue; }
        
        /* Verifica se algum campo da busca é o idPoPs com valor não nulo,
           o que permite localizar o registro direto pelo índice. */
        int temIdPoPs = 0, idBuscado = -1;
        for(int j=0; j<m; j++) {
            if(strcmp(busca[j].nomeCampo, "idPoPs") == 0 && busca[j].valor[0] != '\0') {
                temIdPoPs = 1; idBuscado = atoi(busca[j].valor); break;
            }
        }
        
        /* lidoDireto guarda o resultado da tentativa pelo índice: 1 quando o
           registro foi achado e satisfaz a busca; -1 quando foi achado mas
           não satisfaz os outros campos (e então nenhum outro pode
           satisfazer, pois o idPoPs é único); 0 quando o índice não foi
           usado ou não tem o idPoPs, caso em que a busca é sequencial. */
        RegistroPoPs reg; int64_t offset_atual = -1; int lidoDireto = 0;
        if(temIdPoPs && buscarNoIndice(idx, idBuscado, &offset_atual)) {
            reg = lerRegistroPorOffset(f, offset_atual);
            if(registroSatisfazCriteriosPoPs(&reg, busca, m)) lidoDireto = 1;
            else { liberarRegistroPoPs(&reg); lidoDireto = -1; }
        }
        
        if (lidoDireto == 1) {
            processarAtualizacaoRegistro(f, &cab, idx, offset_atual, &reg, novos, p);
            liberarRegistroPoPs(&reg);
        } else if (lidoDireto == 0) {
            /* Primeiro guarda os offsets e só depois atualiza, senão um registro que
               foi pra frente no arquivo seria atualizado de novo. */
            int64_t proximoOffset;
            iniciarBuscaPoPs(f, &proximoOffset);
            int cap_offsets = 10;
            int num_offsets = 0;
            int64_t *offsets = malloc(cap_offsets * sizeof(int64_t));
            if (!offsets) { free(busca); free(novos); break; }
            
            /* Primeira etapa: só anota o byteOffset de cada registro que
               satisfaz a busca, sem alterar nada. */
            while(buscarProximoPoPs(f, busca, m, &reg, &offset_atual, &proximoOffset, cab.proxByteOffset)) {
                if(num_offsets >= cap_offsets) {
                    cap_offsets *= 2;
                    int64_t *temp = realloc(offsets, cap_offsets * sizeof(int64_t));
                    if (!temp) break;
                    offsets = temp;
                }
                offsets[num_offsets++] = offset_atual; 
                liberarRegistroPoPs(&reg);
            }
            
            /* Segunda etapa: relê cada registro anotado e o atualiza. */
            for(int j=0; j<num_offsets; j++) {
                reg = lerRegistroPorOffset(f, offsets[j]);
                processarAtualizacaoRegistro(f, &cab, idx, offsets[j], &reg, novos, p);
                liberarRegistroPoPs(&reg);
            }
            free(offsets);
        }
        free(busca); 
        free(novos);
    }
    /* O cabeçalho, mantido em memória, é gravado uma única vez com status
       '1'; o índice é regravado e marcado como consistente. */
    cab.status = '1'; 
    escreverCabecalhoPoPs(f, &cab);
    finalizarGravacaoIndice(fIdx, idx);
    liberarIndice(idx); 
    fclose(f);
    binarioNaTela(arqBin); 
    binarioNaTela(arqIdx);
}
