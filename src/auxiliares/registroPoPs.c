/*
    registroPoPs.c
    Implementação da leitura e da escrita, campo a campo, do cabeçalho e dos
    registros de tamanho variável do arquivo de dados dos PoPs.
*/

#include <stdlib.h>
#include <string.h>
#include "registroPoPs.h"

/* Devolve uma cópia alocada da string (ou NULL se s for NULL). Substitui a
   strdup, que não faz parte do C99. */

char *meu_strdup(const char *s) {
    if (!s) return NULL;
    size_t len = strlen(s) + 1;
    char *p = malloc(len);
    if (!p) return NULL;
    memcpy(p, s, len);
    return p;
}

/* Grava o cabeçalho na posição 0, campo a campo: status (1 byte), topoLista
   (8), proxByteOffset (8), nroRegRem (4) e nroPoPs (4), num total de 25
   bytes. */

void escreverCabecalhoPoPs(FILE *f, CabecalhoPoPs *c) {
    if (!f || !c) return;
    fseek(f, 0, SEEK_SET);
    fwrite(&c->status, 1, 1, f);
    fwrite(&c->topoLista, 8, 1, f);
    fwrite(&c->proxByteOffset, 8, 1, f);
    fwrite(&c->nroRegRem, 4, 1, f);
    fwrite(&c->nroPoPs, 4, 1, f);
}

/* Lê o cabeçalho a partir da posição 0. Se o status não for '1', o arquivo
   está inconsistente: a leitura para ali e quem chamou só precisa olhar o
   status para recusar o arquivo. */

CabecalhoPoPs lerCabecalhoPoPs(FILE *f) {
    CabecalhoPoPs c = {'0', -1, 25, 0, 0};
    if (!f) return c;
    fseek(f, 0, SEEK_SET);
    if (fread(&c.status, 1, 1, f) != 1) {
        c.status = '0';
        return c;
    }
    if (c.status != '1') {
        return c;
    }
    fread(&c.topoLista, 8, 1, f);
    fread(&c.proxByteOffset, 8, 1, f);
    fread(&c.nroRegRem, 4, 1, f);
    fread(&c.nroPoPs, 4, 1, f);
    return c;
}

/* Calcula quantos bytes o registro ocupa, sem lixo: 19 bytes da parte fixa,
   mais o tamanho de cada string e um '|' para cada uma (um campo nulo ocupa
   só o '|'). */

int tamanhoDoRegistroPoPs(RegistroPoPs *r) {
    int size = 19;
    if (r->nomePoPs) size += strlen(r->nomePoPs);
    size += 1; 
    if (r->nomePais) size += strlen(r->nomePais);
    size += 1; 
    return size;
}

/* Lê o registro que começa na posição atual do arquivo e deixa o arquivo
   posicionado no início do registro seguinte. Quando a leitura falha (fim do
   arquivo), o campo removido vale '2'.

   Para um registro logicamente removido só interessam o removido e o
   tamanhoRegistro: o restante é pulado com um único fseek. As strings ficam
   NULL quando o campo é nulo ou quando o registro está removido. */

RegistroPoPs lerRegistroPoPs(FILE *f) {
    RegistroPoPs r;
    r.removido = '2';
    r.tamanhoRegistro = 0;
    r.encadeamentoLista = -1;
    r.idPoPs = -1;
    r.siglaPais[0] = LIXO;
    r.siglaPais[1] = LIXO;
    r.nomePoPs = NULL;
    r.nomePais = NULL;

    if (!f) return r;
    if (fread(&r.removido, 1, 1, f) != 1) { r.removido = '2'; return r; }
    if (fread(&r.tamanhoRegistro, 4, 1, f) != 1) { r.removido = '2'; return r; }

    /* Registro removido: pula os bytes que faltam (tamanhoRegistro menos os
       5 já lidos) sem ler mais nenhum campo. */
    if (r.removido == REMOVIDO) {
        fseek(f, r.tamanhoRegistro - 5, SEEK_CUR);
        return r;
    }

    /* Registro válido: lê o restante da parte fixa. */
    fread(&r.encadeamentoLista, 8, 1, f);
    fread(&r.idPoPs, 4, 1, f);
    fread(&r.siglaPais, 2, 1, f);
    
    /* Parte variável: lida de uma vez para um buffer e separada pelos '|'.
       O primeiro trecho é o nomePoPs e o segundo, o nomePais. Um trecho
       vazio é campo nulo e fica NULL. O que sobrar depois do segundo '|' é
       lixo e é ignorado. */
    int bytesRestantes = r.tamanhoRegistro - 19;
    if (bytesRestantes > 0) {
        char *buffer = malloc(bytesRestantes + 1);
        if (!buffer) return r;
        if (fread(buffer, 1, bytesRestantes, f) != (size_t)bytesRestantes) {
            free(buffer);
            return r;
        }
        buffer[bytesRestantes] = '\0';
        
        char *p = buffer;
        int lenPoPs = 0;
        while(p[lenPoPs] != '|' && p[lenPoPs] != '\0') lenPoPs++;
        if (lenPoPs > 0) {
            r.nomePoPs = malloc(lenPoPs + 1);
            if (r.nomePoPs) {
                strncpy(r.nomePoPs, p, lenPoPs);
                r.nomePoPs[lenPoPs] = '\0';
            }
        }
        
        p += lenPoPs + 1;
        int lenPais = 0;
        while(p[lenPais] != '|' && p[lenPais] != '\0') lenPais++;
        if (lenPais > 0) {
            r.nomePais = malloc(lenPais + 1);
            if (r.nomePais) {
                strncpy(r.nomePais, p, lenPais);
                r.nomePais[lenPais] = '\0';
            }
        }
        free(buffer);
    }
    return r;
}

/* Escreve o registro na posição atual, campo a campo. Num registro removido,
   depois dos campos de controle todo o restante é lixo ('$'). Num registro
   válido, as strings são escritas cada uma seguida de '|' e, se o espaço
   (tamanhoRegistro) for maior do que o necessário, a sobra é preenchida com
   '$'; isso acontece quando o registro reaproveita o espaço de um maior. */

void escreverRegistroPoPs(FILE *f, RegistroPoPs *r) {
    if (!f || !r) return;
    fwrite(&r->removido, 1, 1, f);
    fwrite(&r->tamanhoRegistro, 4, 1, f);
    fwrite(&r->encadeamentoLista, 8, 1, f);
    fwrite(&r->idPoPs, 4, 1, f);
    fwrite(&r->siglaPais, 2, 1, f);
    
    if (r->removido == REMOVIDO) {
        int lixoSize = r->tamanhoRegistro - 19;
        if (lixoSize > 0) {
            char *lixo = malloc(lixoSize);
            if (lixo) {
                memset(lixo, LIXO, lixoSize);
                fwrite(lixo, 1, lixoSize, f);
                free(lixo);
            }
        }
        return;
    }
    
    int bytesVariaveis = 0;
    if (r->nomePoPs) {
        int len = strlen(r->nomePoPs);
        fwrite(r->nomePoPs, 1, len, f);
        bytesVariaveis += len;
    }
    char sep = '|';
    fwrite(&sep, 1, 1, f); bytesVariaveis++;
    
    if (r->nomePais) {
        int len = strlen(r->nomePais);
        fwrite(r->nomePais, 1, len, f);
        bytesVariaveis += len;
    }
    fwrite(&sep, 1, 1, f); bytesVariaveis++;
    
    /* Completa com lixo até o tamanhoRegistro. */
    int lixoSize = r->tamanhoRegistro - (19 + bytesVariaveis);
    if(lixoSize > 0) {
        char *lixo = malloc(lixoSize);
        if (lixo) {
            memset(lixo, LIXO, lixoSize);
            fwrite(lixo, 1, lixoSize, f);
            free(lixo);
        }
    }
}

/* Posiciona o arquivo no byteOffset informado e lê o registro que está ali. */

RegistroPoPs lerRegistroPorOffset(FILE *f, int64_t offset) {
    RegistroPoPs r = {0};
    r.removido = '2';
    if (!f) return r;
    fseek(f, offset, SEEK_SET);
    return lerRegistroPoPs(f);
}

/* Posiciona o arquivo no byteOffset informado e escreve o registro ali. */

void escreverRegistroPorOffset(FILE *f, RegistroPoPs *r, int64_t offset) {
    if (!f || !r) return;
    fseek(f, offset, SEEK_SET);
    escreverRegistroPoPs(f, r);
}

/* Libera as strings alocadas do registro e as deixa como NULL. */

void liberarRegistroPoPs(RegistroPoPs *r) {
    if (!r) return;
    if (r->nomePoPs) { free(r->nomePoPs); r->nomePoPs = NULL; }
    if (r->nomePais) { free(r->nomePais); r->nomePais = NULL; }
}

/* Prepara o registro em memória para a remoção lógica: idPoPs e siglaPais
   recebem '$' e as strings são liberadas, de modo que, ao ser escrito, tudo
   depois dos campos de controle saia como lixo. */

void preencherComLixoRegistroPoPs(RegistroPoPs *r) {
    if (!r) return;
    memset(&r->idPoPs, LIXO, sizeof(int));
    r->siglaPais[0] = LIXO; 
    r->siglaPais[1] = LIXO;
    if(r->nomePoPs) { free(r->nomePoPs); r->nomePoPs = NULL; }
    if(r->nomePais) { free(r->nomePais); r->nomePais = NULL; }
}
