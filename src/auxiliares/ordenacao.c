/*
    ordenacao.c
    Implementação da ordenação em memória dos arquivos de dados do Trabalho 1
    (conectaPoPs) e do Trabalho 2 (PoPs) por um ou mais campos, usada pela
    funcionalidade 15. Os registros válidos são carregados num vetor,
    ordenados com o qsort e gravados, campo a campo, num arquivo novo, sem os
    registros removidos.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ordenacao.h"
#include "registro.h"
#include "registroPoPs.h"

/* Registro do arquivo de conexões junto com a posição em que foi lido. A
   posição serve de último critério de desempate, porque o qsort não mantém
   a ordem original de registros iguais. */
typedef struct {
    Registro reg;
    int indice;
} RegConectaOrd;

/* Registro do arquivo de PoPs junto com a posição em que foi lido, com o
   mesmo papel de desempate. */
typedef struct {
    RegistroPoPs reg;
    int indice;
} RegPoPsOrd;

/* Campos de ordenação usados pelos comparadores. A função de comparação do
   qsort só recebe os dois registros, então não há como passar a lista de
   campos como parâmetro. Por isso ela fica nestas variáveis static, visíveis
   só dentro deste arquivo, preenchidas logo antes de chamar o qsort. */
static const CampoOrdenacao *camposOrdenacao = NULL;
static int numCampos = 0;

/* Converte o nome do campo lido da entrada no valor do enum, de acordo com o
   tipo de arquivo (1 para conectaPoPs e 2 para PoPs). Retorna
   CAMPO_INVALIDO se o campo não existir naquele tipo de arquivo. */

CampoOrdenacao converterNomeCampo(const char *nome, int tipoArquivo) {
    if(tipoArquivo == 1) {
        if(strcmp(nome, "idPoPs") == 0) return CAMPO_ID_POPS;
        if(strcmp(nome, "idPoPsConectado") == 0) return CAMPO_ID_POPS_CONECTADO;
        if(strcmp(nome, "velocidade") == 0) return CAMPO_VELOCIDADE;
        if(strcmp(nome, "unidadeMedida") == 0) return CAMPO_UNIDADE;
    } else if(tipoArquivo == 2) {
        if(strcmp(nome, "idPoPs") == 0) return CAMPO_ID_POPS;
        if(strcmp(nome, "nomePoPs") == 0) return CAMPO_NOME_POPS;
        if(strcmp(nome, "nomePais") == 0) return CAMPO_NOME_PAIS;
        if(strcmp(nome, "siglaPais") == 0) return CAMPO_SIGLA_PAIS;
    }
    return CAMPO_INVALIDO;
}

/* Compara dois inteiros e retorna -1, 0 ou 1. A comparação é feita com if, e
   não por subtração, para não haver estouro de inteiro. */

static int comparaInt(int a, int b) {
    if(a < b) return -1;
    if(a > b) return 1;
    return 0;
}

/* Função de comparação do qsort para o arquivo de conexões. Compara os dois
   registros campo a campo, na ordem de camposOrdenacao: o primeiro campo
   diferente decide e, em caso de empate, passa para o próximo. Um valor nulo
   (-1 na velocidade, '$' na unidadeMedida) vem sempre depois de um não nulo.
   Se todos os campos empatarem, vale a posição original no arquivo. */

static int compararConectaPoPs(const void *p1, const void *p2) {
    const RegConectaOrd *a = (const RegConectaOrd *)p1;
    const RegConectaOrd *b = (const RegConectaOrd *)p2;

    for(int i = 0; i < numCampos; i++) {
        int cmp = 0;
        CampoOrdenacao c = camposOrdenacao[i];

        if(c == CAMPO_ID_POPS) {
            cmp = comparaInt(a->reg.idPoPs, b->reg.idPoPs);
        } else if(c == CAMPO_ID_POPS_CONECTADO) {
            cmp = comparaInt(a->reg.idPoPsConectado, b->reg.idPoPsConectado);
        } else if(c == CAMPO_VELOCIDADE) {
            int nuloA = (a->reg.velocidade == INT_NULO);
            int nuloB = (b->reg.velocidade == INT_NULO);
            if(nuloA && nuloB) cmp = 0;
            else if(nuloA) cmp = 1;
            else if(nuloB) cmp = -1;
            else cmp = comparaInt(a->reg.velocidade, b->reg.velocidade);
        } else if(c == CAMPO_UNIDADE) {
            int nuloA = (a->reg.unidadeMedida == LIXO);
            int nuloB = (b->reg.unidadeMedida == LIXO);
            if(nuloA && nuloB) cmp = 0;
            else if(nuloA) cmp = 1;
            else if(nuloB) cmp = -1;
            else if(a->reg.unidadeMedida < b->reg.unidadeMedida) cmp = -1;
            else if(a->reg.unidadeMedida > b->reg.unidadeMedida) cmp = 1;
        }

        if(cmp != 0) return cmp;
    }

    return comparaInt(a->indice, b->indice);
}

/* Função de comparação do qsort para o arquivo de PoPs. Funciona como a do
   arquivo de conexões: campo a campo na ordem de camposOrdenacao, com os
   nulos (string NULL e sigla '$$') no fim e a posição original como último
   desempate. */

static int compararPoPs(const void *p1, const void *p2) {
    const RegPoPsOrd *a = (const RegPoPsOrd *)p1;
    const RegPoPsOrd *b = (const RegPoPsOrd *)p2;

    for(int i = 0; i < numCampos; i++) {
        int cmp = 0;
        CampoOrdenacao c = camposOrdenacao[i];

        if(c == CAMPO_ID_POPS) {
            cmp = comparaInt(a->reg.idPoPs, b->reg.idPoPs);
        } else if(c == CAMPO_NOME_POPS) {
            int nuloA = (a->reg.nomePoPs == NULL);
            int nuloB = (b->reg.nomePoPs == NULL);
            if(nuloA && nuloB) cmp = 0;
            else if(nuloA) cmp = 1;
            else if(nuloB) cmp = -1;
            else cmp = strcmp(a->reg.nomePoPs, b->reg.nomePoPs);
        } else if(c == CAMPO_NOME_PAIS) {
            int nuloA = (a->reg.nomePais == NULL);
            int nuloB = (b->reg.nomePais == NULL);
            if(nuloA && nuloB) cmp = 0;
            else if(nuloA) cmp = 1;
            else if(nuloB) cmp = -1;
            else cmp = strcmp(a->reg.nomePais, b->reg.nomePais);
        } else if(c == CAMPO_SIGLA_PAIS) {
            int nuloA = (a->reg.siglaPais[0] == LIXO && a->reg.siglaPais[1] == LIXO);
            int nuloB = (b->reg.siglaPais[0] == LIXO && b->reg.siglaPais[1] == LIXO);
            if(nuloA && nuloB) cmp = 0;
            else if(nuloA) cmp = 1;
            else if(nuloB) cmp = -1;
            else cmp = strncmp(a->reg.siglaPais, b->reg.siglaPais, 2);
        }

        if(cmp != 0) return cmp;
    }

    return comparaInt(a->indice, b->indice);
}

/* Ordena o arquivo de conexões (tipo 1). Lê os registros válidos para um
   vetor, ordena com o qsort e grava cada um, em sequência, no arquivo de
   saída. Como o arquivo novo não tem removidos, o cabeçalho fica com a pilha
   vazia e proxRRN igual à quantidade de registros. Retorna 1 em caso de
   sucesso e 0 em caso de falha. */

int ordenarArquivoConectaPoPs(const char *entrada, const char *saida, const CampoOrdenacao *campos, int n) {
    Cabecalho cabIn;
    FILE *fin = abrirArquivoBinarioLeitura(entrada, &cabIn);
    if(!fin) return 0;

    /* O vetor tem espaço para todos os RRNs, o máximo possível de registros
       válidos. Só os não removidos são guardados, com a ordem de leitura. */
    RegConectaOrd *vet = malloc(sizeof(RegConectaOrd) * (cabIn.proxRRN > 0 ? cabIn.proxRRN : 1));
    int qtd = 0;

    for(int i = 0; i < cabIn.proxRRN; i++) {
        Registro r;
        if(!lerRegistro(fin, &r)) break;
        if(r.removido == NAO_REMOVIDO) {
            r.encadeamentoPilha = -1;
            vet[qtd].reg = r;
            vet[qtd].indice = qtd;
            qtd++;
        }
    }
    fclose(fin);

    /* Informa aos comparadores os campos de ordenação e ordena. */
    camposOrdenacao = campos;
    numCampos = n;
    if(qtd > 1) {
        qsort(vet, qtd, sizeof(RegConectaOrd), compararConectaPoPs);
    }

    /* Cria o arquivo de saída, já com status '0', e grava os registros na
       nova ordem. */
    Cabecalho cabOut;
    FILE *fout = criarArquivoBinario(saida, &cabOut);
    if(!fout) {
        free(vet);
        return 0;
    }

    for(int i = 0; i < qtd; i++) {
        escreverRegistro(fout, &vet[i].reg);
    }

    /* Cabeçalho final: sem removidos, e fecharArquivoBinario grava o status
       '1'. */
    cabOut.topoPilha = -1;
    cabOut.nroRegRem = 0;
    cabOut.proxRRN = qtd;
    cabOut.nroPares = qtd;
    fecharArquivoBinario(fout, &cabOut);

    free(vet);
    return 1;
}

/* Ordena o arquivo de PoPs (tipo 2). Lê os registros válidos do byte 25 até
   o proxByteOffset, ordena com o qsort e grava no arquivo de saída. O
   tamanhoRegistro de cada um é recalculado, de modo que o arquivo novo não
   tem lixo ('$') no fim dos registros. Retorna 1 em caso de sucesso e 0 em
   caso de falha. */

int ordenarArquivoPoPs(const char *entrada, const char *saida, const CampoOrdenacao *campos, int n) {
    FILE *fin = fopen(entrada, "rb");
    if(!fin) return 0;

    CabecalhoPoPs cabIn = lerCabecalhoPoPs(fin);
    if(cabIn.status != '1') {
        fclose(fin);
        return 0;
    }

    RegPoPsOrd *vet = malloc(sizeof(RegPoPsOrd) * (cabIn.nroPoPs > 0 ? cabIn.nroPoPs : 1));
    int qtd = 0;
    int64_t offset = TAM_CABECALHO_POPS;  /* byte 25, depois do cabeçalho */

    /* Lê os registros não removidos. A posição de cada registro é controlada
       somando os tamanhoRegistro, sem usar o ftell. */
    while(offset < cabIn.proxByteOffset && qtd < cabIn.nroPoPs) {
        RegistroPoPs r = lerRegistroPoPs(fin);
        if(r.removido == '2') break;
        offset += r.tamanhoRegistro;

        if(r.removido == NAO_REMOVIDO) {
            r.encadeamentoLista = -1;
            /* O arquivo novo não tem removidos nem espaço reaproveitado, então
               o registro passa a ocupar só o necessário, sem lixo no fim. */
            r.tamanhoRegistro = tamanhoDoRegistroPoPs(&r);
            vet[qtd].reg = r;
            vet[qtd].indice = qtd;
            qtd++;
        } else {
            liberarRegistroPoPs(&r);
        }
    }
    fclose(fin);

    /* Informa aos comparadores os campos de ordenação e ordena. */
    camposOrdenacao = campos;
    numCampos = n;
    if(qtd > 1) {
        qsort(vet, qtd, sizeof(RegPoPsOrd), compararPoPs);
    }

    FILE *fout = fopen(saida, "wb");
    if(!fout) {
        for(int i = 0; i < qtd; i++) liberarRegistroPoPs(&vet[i].reg);
        free(vet);
        return 0;
    }

    /* O cabeçalho é gravado com status '0' antes dos registros. */
    CabecalhoPoPs cabOut;
    cabOut.status = '0';
    cabOut.topoLista = -1;
    cabOut.proxByteOffset = TAM_CABECALHO_POPS;
    cabOut.nroRegRem = 0;
    cabOut.nroPoPs = 0;
    escreverCabecalhoPoPs(fout, &cabOut);

    /* Grava os registros na nova ordem, somando os tamanhos para saber onde
       termina o arquivo. */
    int64_t somaTam = 0;
    for(int i = 0; i < qtd; i++) {
        escreverRegistroPoPs(fout, &vet[i].reg);
        somaTam += vet[i].reg.tamanhoRegistro;
    }

    /* Cabeçalho final, regravado com status '1'. */
    cabOut.status = '1';
    cabOut.topoLista = -1;
    cabOut.proxByteOffset = TAM_CABECALHO_POPS + somaTam;
    cabOut.nroRegRem = 0;
    cabOut.nroPoPs = qtd;
    escreverCabecalhoPoPs(fout, &cabOut);
    fclose(fout);

    for(int i = 0; i < qtd; i++) {
        liberarRegistroPoPs(&vet[i].reg);
    }
    free(vet);
    return 1;
}
