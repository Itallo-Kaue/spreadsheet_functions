/*
    juncao.c
    Implementação da junção por intercalação (merge join) usada pela
    funcionalidade 16. Como os dois arquivos estão ordenados pelo idPoPs, cada
    um é percorrido uma única vez, sem laços aninhados.
*/

#include <stdio.h>
#include <stdlib.h>
#include "juncao.h"
#include "registro.h"
#include "registroPoPs.h"

/* Lê o próximo PoP não removido, a partir do byteOffset guardado em offset,
   e o devolve em r. Os removidos são pulados. Retorna 0 ao chegar no
   proxByteOffset sem encontrar nenhum. */

static int proximoPoPsValido(FILE *f, int64_t *offset, int64_t proxByteOffset, RegistroPoPs *r) {
    while(*offset < proxByteOffset) {
        *r = lerRegistroPoPs(f);
        if(r->removido == '2') return 0;
        *offset += r->tamanhoRegistro;
        if(r->removido == NAO_REMOVIDO) return 1;
        liberarRegistroPoPs(r);
    }
    return 0;
}

/* Lê a próxima conexão não removida, a partir do RRN guardado em rrn, e a
   devolve em r. Retorna 0 ao chegar no proxRRN sem encontrar nenhuma. */

static int proximaConexaoValida(FILE *f, int *rrn, int proxRRN, Registro *r) {
    while(*rrn < proxRRN) {
        if(!lerRegistro(f, r)) return 0;
        (*rrn)++;
        if(r->removido == NAO_REMOVIDO) return 1;
    }
    return 0;
}

/* Faz a junção mantendo um registro corrente em cada arquivo. Enquanto houver
   registros nos dois, compara os idPoPs: o lado com o menor idPoPs avança;
   quando são iguais, imprime o PoP e, na mesma linha, todas as conexões com
   aquele idPoPs. Um PoP sem nenhuma conexão não é impresso. Retorna a
   quantidade de linhas impressas ou -1 se algum arquivo não existir ou
   estiver inconsistente. */

int juncaoPoPsConectaPoPs(const char *arqPoPs, const char *arqConecta) {
    /* Abre os dois arquivos e confere o status de cada um. */
    FILE *fPoPs = fopen(arqPoPs, "rb");
    if(!fPoPs) return -1;

    CabecalhoPoPs cabPoPs = lerCabecalhoPoPs(fPoPs);
    if(cabPoPs.status != '1') {
        fclose(fPoPs);
        return -1;
    }

    Cabecalho cabCon;
    FILE *fCon = abrirArquivoBinarioLeitura(arqConecta, &cabCon);
    if(!fCon) {
        fclose(fPoPs);
        return -1;
    }

    /* Lê o primeiro registro válido de cada arquivo. */
    int64_t offset = TAM_CABECALHO_POPS;  /* byte 25, depois do cabeçalho */
    int rrn = 0;
    RegistroPoPs pop;
    Registro con;

    int temPoP = proximoPoPsValido(fPoPs, &offset, cabPoPs.proxByteOffset, &pop);
    int temCon = proximaConexaoValida(fCon, &rrn, cabCon.proxRRN, &con);
    int cont = 0;

    /* Percorre os dois arquivos uma única vez, comparando os idPoPs. */
    while(temPoP && temCon) {
        if(pop.idPoPs < con.idPoPs) {
            /* PoP sem conexão: passa para o próximo PoP. */
            liberarRegistroPoPs(&pop);
            temPoP = proximoPoPsValido(fPoPs, &offset, cabPoPs.proxByteOffset, &pop);
        } else if(pop.idPoPs > con.idPoPs) {
            /* Conexão de um PoP que não está no arquivo: passa para a
               próxima conexão. */
            temCon = proximaConexaoValida(fCon, &rrn, cabCon.proxRRN, &con);
        } else {
            /* Mesmo idPoPs: imprime os campos do PoP, com NULO nos nulos. */
            printf("%d ", pop.idPoPs);
            if(pop.nomePoPs) printf("%s ", pop.nomePoPs);
            else printf("NULO ");

            if(pop.nomePais) printf("%s ", pop.nomePais);
            else printf("NULO ");

            if(pop.siglaPais[0] != LIXO && pop.siglaPais[1] != LIXO) {
                printf("%c%c", pop.siglaPais[0], pop.siglaPais[1]);
            } else {
                printf("NULO");
            }

            /* Imprime todas as conexões desse PoP, que estão em sequência no
               arquivo por causa da ordenação. */
            while(temCon && con.idPoPs == pop.idPoPs) {
                printf(" %d", con.idPoPsConectado);
                if(con.velocidade != INT_NULO) printf(" %d", con.velocidade);
                else printf(" NULO");

                if(con.unidadeMedida != LIXO) printf(" %c", con.unidadeMedida);
                else printf(" NULO");

                temCon = proximaConexaoValida(fCon, &rrn, cabCon.proxRRN, &con);
            }

            printf("\n");
            cont++;

            liberarRegistroPoPs(&pop);
            temPoP = proximoPoPsValido(fPoPs, &offset, cabPoPs.proxByteOffset, &pop);
        }
    }

    /* Libera o PoP que ficou lido quando as conexões acabaram. */
    if(temPoP) liberarRegistroPoPs(&pop);
    fclose(fPoPs);
    fclose(fCon);
    return cont;
}
