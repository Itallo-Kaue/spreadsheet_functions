/*
    buscaPoPs.c
    Implementação da leitura dos critérios de busca e da varredura sequencial
    do arquivo de dados dos PoPs. A comparação é feita campo a campo sobre o
    registro já lido em memória, e um registro só é considerado resposta
    quando satisfaz todos os critérios informados na entrada.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "buscaPoPs.h"
#include "fornecidas.h"

/* Lê da entrada o valor de um campo. Os campos de texto vêm entre aspas e
   são lidos com scan_quote_string; o idPoPs é lido como palavra. Nos dois
   casos, NULO vira a string vazia, que é como o programa representa um
   valor nulo. */

void LerValorDoCampoPoPs(const char *nomeCampo, char *destino) {
    if (strcmp(nomeCampo, "nomePoPs") == 0 || strcmp(nomeCampo, "nomePais") == 0 || strcmp(nomeCampo, "siglaPais") == 0) {
        scan_quote_string(destino);
    } else {
        if (scanf("%63s", destino) != 1) destino[0] = '\0';
        if (strcmp(destino, "NULO") == 0) destino[0] = '\0';
    }
}

/* Lê os n pares "nomeCampo valor" de uma busca e devolve um vetor alocado,
   que deve ser liberado por quem chamou. Retorna NULL se n <= 0 ou se a
   leitura falhar. */

CriterioPoPs *lerCriteriosPoPs(int n) {
    if (n <= 0) return NULL;
    CriterioPoPs *crit = malloc(n * sizeof(CriterioPoPs));
    for (int i = 0; i < n; i++) {
        if (scanf("%31s", crit[i].nomeCampo) != 1) { free(crit); return NULL; }
        LerValorDoCampoPoPs(crit[i].nomeCampo, crit[i].valor);
    }
    return crit;
}

/* Verifica se um único critério é satisfeito pelo registro. Valor vazio
   significa NULO: a busca por NULO casa com o campo nulo (string NULL ou
   sigla "$$"). O idPoPs nunca é nulo, então idPoPs NULO não casa com
   nada. */

static int campoCasaPoPs(RegistroPoPs *reg, CriterioPoPs *c) {
    int nulo = (c->valor[0] == '\0');
    if (strcmp(c->nomeCampo, "idPoPs") == 0) {
        if (nulo) return 0;
        return reg->idPoPs == atoi(c->valor);
    }
    if (strcmp(c->nomeCampo, "siglaPais") == 0) {
        if (nulo) return reg->siglaPais[0] == LIXO;
        return strncmp(reg->siglaPais, c->valor, 2) == 0;
    }
    if (strcmp(c->nomeCampo, "nomePoPs") == 0) {
        if (nulo) return reg->nomePoPs == NULL;
        return reg->nomePoPs != NULL && strcmp(reg->nomePoPs, c->valor) == 0;
    }
    if (strcmp(c->nomeCampo, "nomePais") == 0) {
        if (nulo) return reg->nomePais == NULL;
        return reg->nomePais != NULL && strcmp(reg->nomePais, c->valor) == 0;
    }
    return 0;
}

/* Retorna 1 se o registro não estiver removido e satisfizer todos os n
   critérios (eles são combinados com E). */

int registroSatisfazCriteriosPoPs(RegistroPoPs *reg, CriterioPoPs *crit, int n) {
    if (reg->removido == REMOVIDO) return 0;
    for (int i = 0; i < n; i++) {
        if (!campoCasaPoPs(reg, &crit[i])) return 0;
    }
    return 1;
}

/* Altera no registro em memória o campo indicado pelo critério. As strings
   antigas são liberadas antes de receber a cópia nova. Como o idPoPs é chave
   e não pode ser nulo, NULO nesse campo é ignorado. */

void AtualizarCampoPoPs(RegistroPoPs *reg, CriterioPoPs *c) {
    int nulo = (c->valor[0] == '\0');
    if (strcmp(c->nomeCampo, "idPoPs") == 0) {
        if (!nulo) reg->idPoPs = atoi(c->valor);
    } else if (strcmp(c->nomeCampo, "siglaPais") == 0) {
        if(nulo) { reg->siglaPais[0] = LIXO; reg->siglaPais[1] = LIXO; }
        else { 
            reg->siglaPais[0] = c->valor[0]; 
            reg->siglaPais[1] = (strlen(c->valor) > 1) ? c->valor[1] : LIXO; 
        }
    } else if (strcmp(c->nomeCampo, "nomePoPs") == 0) {
        if(reg->nomePoPs) { free(reg->nomePoPs); reg->nomePoPs = NULL; }
        reg->nomePoPs = nulo ? NULL : meu_strdup(c->valor);
    } else if (strcmp(c->nomeCampo, "nomePais") == 0) {
        if(reg->nomePais) { free(reg->nomePais); reg->nomePais = NULL; }
        reg->nomePais = nulo ? NULL : meu_strdup(c->valor);
    }
}


/* Prepara uma varredura sequencial: o próximo registro a ser lido é o
   primeiro, logo depois do cabeçalho de 25 bytes. */

void iniciarBuscaPoPs(FILE *bin, int64_t *proximoOffset) {
    *proximoOffset = 25;
    if (bin) fseek(bin, 25, SEEK_SET);
}

/* Continua a varredura a partir de proximoOffset e devolve em reg o próximo
   registro que satisfaz os critérios, com o seu byteOffset em offset_atual.
   Retorna 0 quando chega em limite (o proxByteOffset do cabeçalho) sem achar
   mais nenhum.

   A posição de cada registro é calculada somando os tamanhoRegistro, sem
   consultar o ftell a cada volta. O fseek do começo existe porque quem chama
   pode ter movido o arquivo entre duas chamadas (a remoção, por exemplo,
   escreve no registro encontrado e na lista de removidos).
   O registro devolvido precisa ser liberado por quem chamou. */

int buscarProximoPoPs(FILE *bin, CriterioPoPs *crit, int n, RegistroPoPs *reg,
                      int64_t *offset_atual, int64_t *proximoOffset, int64_t limite) {
    fseek(bin, *proximoOffset, SEEK_SET);
    while (*proximoOffset < limite) {
        *offset_atual = *proximoOffset;
        *reg = lerRegistroPoPs(bin);
        if (reg->removido == '2') return 0;

        /* lerRegistroPoPs deixou o arquivo no início do registro seguinte. */
        *proximoOffset += reg->tamanhoRegistro;

        if (registroSatisfazCriteriosPoPs(reg, crit, n)) {
            return 1;
        }
        liberarRegistroPoPs(reg);
    }
    return 0;
}
