/*
    indicePrimario.c
    Implementação do índice primário sobre o campo idPoPs. O índice é mantido
    inteiro em memória como um vetor de pares (idPoPs, byteOffset) ordenado
    pelo idPoPs, o que permite a busca binária. Em disco, ele é gravado como
    um byte de status seguido dos pares, cada um com 12 bytes.
*/

#include <stdlib.h>
#include "indicePrimario.h"
#include "registroPoPs.h"

/* Função de comparação usada pelo qsort: ordena as entradas pelo idPoPs em
   ordem crescente. A comparação é feita com if, e não por subtração, para não
   haver estouro de inteiro com valores muito distantes. */

static int compararIndice(const void *a, const void *b) {
    int idA = ((IndiceEntry*)a)->idPoPs;
    int idB = ((IndiceEntry*)b)->idPoPs;
    if (idA < idB) return -1;
    if (idA > idB) return 1;
    return 0;
}

/* Percorre o arquivo de dados do fim do cabeçalho até limite (o
   proxByteOffset) e monta o vetor com um par (idPoPs, byteOffset) para cada
   registro não removido. O byteOffset de cada registro é obtido somando os
   tamanhoRegistro dos anteriores, sem usar o ftell. O vetor começa com
   capacidade para 1000 entradas, dobra sempre que enche e é devolvido ainda
   sem ordenação. */

IndiceArray* criarIndiceDeDados(FILE *f, int64_t limite) {
    IndiceArray *idx = malloc(sizeof(IndiceArray));
    if (!idx) return NULL;
    idx->capacidade = 1000;
    idx->tamanho = 0;
    idx->entradas = malloc(idx->capacidade * sizeof(IndiceEntry));
    if (!idx->entradas) { free(idx); return NULL; }

    int64_t offsetAtual = 25;   /* byteOffset do registro que será lido */
    fseek(f, offsetAtual, SEEK_SET);
    while (offsetAtual < limite) {
        RegistroPoPs r = lerRegistroPoPs(f);
        if (r.removido == '2') break;

        /* Só os registros válidos entram no índice. */
        if (r.removido == NAO_REMOVIDO) {
            if (idx->tamanho == idx->capacidade) {
                idx->capacidade *= 2;
                IndiceEntry *temp = realloc(idx->entradas, idx->capacidade * sizeof(IndiceEntry));
                if (!temp) { liberarRegistroPoPs(&r); break; }
                idx->entradas = temp;
            }
            idx->entradas[idx->tamanho].idPoPs = r.idPoPs;
            idx->entradas[idx->tamanho].byteOffset = offsetAtual;
            idx->tamanho++;
        }

        /* O próximo registro começa logo depois deste. */
        offsetAtual += r.tamanhoRegistro;
        liberarRegistroPoPs(&r);
    }
    return idx;
}

/* Ordena as entradas do índice pelo idPoPs. */

void ordenarIndice(IndiceArray *idx) {
    if (!idx || idx->tamanho <= 1) return;
    qsort(idx->entradas, idx->tamanho, sizeof(IndiceEntry), compararIndice);
}

/* Cria (ou recria do zero) o arquivo de índice e grava apenas o status '0'.
   É chamada no início da funcionalidade, antes de qualquer entrada ser
   inserida, para que o índice fique marcado como inconsistente durante todo
   o processamento. Retorna NULL se o arquivo não puder ser criado. */

FILE *iniciarGravacaoIndice(const char *arqIdx) {
    FILE *f = fopen(arqIdx, "wb");
    if (!f) return NULL;
    char status = '0';
    fwrite(&status, 1, 1, f);
    return f;
}

/* Chamada ao final da funcionalidade: grava, logo depois do status, todas as
   entradas (idPoPs em 4 bytes e byteOffset em 8 bytes), volta ao início para
   trocar o status para '1' e fecha o arquivo. */

void finalizarGravacaoIndice(FILE *f, IndiceArray *idx) {
    if (!f) return;
    if (idx) {
        fseek(f, 1, SEEK_SET);
        for (int i = 0; i < idx->tamanho; i++) {
            fwrite(&idx->entradas[i].idPoPs, 4, 1, f);
            fwrite(&idx->entradas[i].byteOffset, 8, 1, f);
        }
    }
    char status = '1';
    fseek(f, 0, SEEK_SET);
    fwrite(&status, 1, 1, f);
    fclose(f);
}

/* Lê o arquivo de índice inteiro para a memória, entrada por entrada (4 bytes
   do idPoPs e 8 do byteOffset). As entradas já estão ordenadas no arquivo,
   então não é preciso ordenar de novo. Retorna NULL se o arquivo não existir
   ou se o status for '0' (índice inconsistente). */

IndiceArray* carregarIndice(const char *arqIdx) {
    FILE *f = fopen(arqIdx, "rb");
    if(!f) return NULL;
    char status;
    if (fread(&status, 1, 1, f) != 1 || status == '0') { 
        fclose(f); 
        return NULL; 
    }
    
    IndiceArray *idx = malloc(sizeof(IndiceArray));
    idx->capacidade = 1000;
    idx->tamanho = 0;
    idx->entradas = malloc(idx->capacidade * sizeof(IndiceEntry));
    if (!idx->entradas) { free(idx); fclose(f); return NULL; }

    IndiceEntry e;
    while(fread(&e.idPoPs, 4, 1, f) == 1) {
        if (fread(&e.byteOffset, 8, 1, f) != 1) break;
        if(idx->tamanho == idx->capacidade) {
            idx->capacidade *= 2;
            IndiceEntry *temp = realloc(idx->entradas, idx->capacidade * sizeof(IndiceEntry));
            if (!temp) break;
            idx->entradas = temp;
        }
        idx->entradas[idx->tamanho++] = e;
    }
    fclose(f);
    return idx;
}

/* Libera a memória ocupada pelo índice. */

void liberarIndice(IndiceArray *idx) {
    if(idx) { 
        if(idx->entradas) free(idx->entradas); 
        free(idx); 
    }
}

/* Busca binária pelo idPoPs no vetor ordenado: a cada passo compara com a
   entrada do meio e descarta a metade em que a chave não pode estar.
   Retorna 1 e o byteOffset em outOffset quando encontra, ou 0. */

int buscarNoIndice(IndiceArray *idx, int idBusca, int64_t *outOffset) {
    if (!idx) return 0;
    int ini = 0, fim = idx->tamanho - 1;
    while(ini <= fim) {
        int meio = (ini + fim) / 2;
        if(idx->entradas[meio].idPoPs == idBusca) {
            *outOffset = idx->entradas[meio].byteOffset;
            return 1;
        } else if(idx->entradas[meio].idPoPs < idBusca) {
            ini = meio + 1;
        } else {
            fim = meio - 1;
        }
    }
    return 0;
}

/* Insere o par (idPoPs, offset) mantendo o vetor ordenado, sem reordenar
   tudo: a busca binária acha a primeira posição com idPoPs maior ou igual ao
   novo, as entradas dali em diante andam uma casa para a frente e o par é
   escrito na posição liberada. Se o vetor estiver cheio, a capacidade
   dobra antes. */

void inserirNoIndice(IndiceArray *idx, int idPoPs, int64_t offset) {
    if(!idx) return;
    if(idx->tamanho == idx->capacidade) {
        idx->capacidade *= 2;
        IndiceEntry *temp = realloc(idx->entradas, idx->capacidade * sizeof(IndiceEntry));
        if (!temp) return;
        idx->entradas = temp;
    }
    
    int pos = idx->tamanho;
    int ini = 0, fim = idx->tamanho - 1;
    while (ini <= fim) {
        int meio = (ini + fim) / 2;
        if (idx->entradas[meio].idPoPs >= idPoPs) {
            pos = meio;
            fim = meio - 1;
        } else {
            ini = meio + 1;
        }
    }
    
    for (int i = idx->tamanho; i > pos; i--) {
        idx->entradas[i] = idx->entradas[i - 1];
    }

    idx->entradas[pos].idPoPs = idPoPs;
    idx->entradas[pos].byteOffset = offset;
    idx->tamanho++;
}

/* Remove a entrada do idPoPs informado e puxa as seguintes uma posição para
   trás, o que mantém o vetor ordenado. Se a chave não existir, nada muda. */

void removerDoIndice(IndiceArray *idx, int idPoPs) {
    if(!idx) return;
    int pos = -1;
    for(int i=0; i<idx->tamanho; i++) {
        if(idx->entradas[i].idPoPs == idPoPs) { pos = i; break; }
    }
    if(pos != -1) {
        for(int i=pos; i<idx->tamanho-1; i++) {
            idx->entradas[i] = idx->entradas[i+1];
        }
        idx->tamanho--;
    }
}
