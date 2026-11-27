/*
 * File:   NodeList.h
 * Author: joao
 *
 * Lista de Nos da Arvore de Huffman: estrutura auxiliar para a construcao
 * da arvore, ordenacao (heapsort) e leitura/gravacao da tabela de
 * frequencias em arquivo. Somente dados, sem tela.
 *
 * Created on 9 de Maio de 2016, 15:51
 */
#ifndef NODELIST_H
#define NODELIST_H

#include <stdio.h>
#include <stdint.h>
#include "Huffman.h"

#ifdef __cplusplus
extern "C" {
#endif

struct ListNo {
    No *info;
    struct ListNo *prox;
};
typedef struct ListNo list;

/* Funcao visitante para percorrerLista (pos: 0, 1, 2...) */
typedef void (*ListVisita)(const No *no, int pos, void *ctx);

/*------------------------------------------------------------------------*/
/* Operacoes basicas                                                       */
/*------------------------------------------------------------------------*/
list *criaCaixa(No *info);                     /* NULL = sem memoria          */
int   enqueue(list **ll, No *info);            /* insere no fim; 1 = ok       */
int   enqueueFim(list **ini, list **fim, No *info); /* idem em O(1)           */
void  deEnqueue(list **llist, No **node);      /* remove do inicio (NULL se vazia) */
int   getLenght(const list *l);
uint64_t contaPalavras(const list *l);         /* soma das frequencias        */
void  normalizaFi(list *l);                    /* Fi = freq / total           */
void  percorrerLista(const list *l, ListVisita visita, void *ctx);

/* Libera as caixas da lista. Com liberaNos = 1 libera tambem os nos
 * (use 0 quando os nos ja pertencem a uma arvore). */
void  killLista(list **l, int liberaNos);

/* Ordena a lista em ordem crescente (comparaNos) usando heapsort.
 * Substitui a antiga selecaoDireta. Retorna 1 = ok, 0 = sem memoria. */
int   heapSortLista(list **l);

/*------------------------------------------------------------------------*/
/* Arquivos                                                                */
/*------------------------------------------------------------------------*/
/* Grava a tabela em texto legivel (arquivo .tab), uma linha por simbolo:
 *     simbolo;freq;Fi;codigo
 * Caracteres especiais do simbolo sao escapados: \n \r \t \s (espaco)
 * \; e \\. Retorna 1 = ok, 0 = erro de gravacao. */
int   gravaLista(const char *fileName, const list *l);

/* Tabela binaria (usada dentro do .PAC):
 *     u32 quantidade; para cada simbolo: u8 len, len bytes, freq (varint)
 * gravaTabela retorna 1 = ok; recuperaTabela retorna a quantidade lida
 * ou -1 em caso de arquivo invalido / sem memoria. */
int   gravaTabela(FILE *f, const list *l);
long  recuperaTabela(FILE *f, list **l);

/* Inteiros em little-endian (formato independente da maquina) */
int   escreveU32(FILE *f, uint32_t v);
int   escreveU64(FILE *f, uint64_t v);
int   leU32(FILE *f, uint32_t *v);
int   leU64(FILE *f, uint64_t *v);
/* Inteiro de tamanho variavel (7 bits por byte; valores < 128 = 1 byte) */
int   escreveVarint(FILE *f, uint64_t v);
int   leVarint(FILE *f, uint64_t *v);

#ifdef __cplusplus
}
#endif

#endif /* NODELIST_H */
