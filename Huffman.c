/*
 * File:   Huffman.c
 * Author: joao
 *
 * Implementacao da Arvore de Huffman. Somente dados: nenhuma saida em tela.
 *
 * Created on 9 de Maio de 2016, 15:22
 */
#include "Huffman.h"

#include <stdlib.h>
#include <string.h>

/*------------------------------------------------------------------------*/
/* Retorna um novo no (folha) para a arvore de Huffman
 * word - bytes do simbolo (no maximo TF; o excedente e ignorado)
 * len  - quantidade de bytes
 * freq - frequencia do simbolo no texto
 */
No *criaNo(const unsigned char *word, int len, uint64_t freq)
{
    No *novo = (No *)malloc(sizeof(No));
    if (novo == NULL) return NULL;
    if (len < 0) len = 0;
    if (len > TF) len = TF;
    if (len > 0) memcpy(novo->str, word, (size_t)len);
    novo->len = len;
    novo->freq = freq;
    novo->Fi = 0.0;
    novo->code = 0;
    novo->codeLen = 0;
    novo->dir = novo->esq = NULL;
    return novo;
}

/*------------------------------------------------------------------------*/
No *criaNoInterno(No *esq, No *dir)
{
    No *novo = criaNo(NULL, 0, esq->freq + dir->freq);
    if (novo == NULL) return NULL;
    novo->Fi = esq->Fi + dir->Fi;
    novo->esq = esq;
    novo->dir = dir;
    return novo;
}

/*------------------------------------------------------------------------*/
void init(No **raiz)
{
    *raiz = NULL;
}

void killHuffman(No **raiz)
{
    if (*raiz != NULL) {
        killHuffman(&(*raiz)->esq);
        killHuffman(&(*raiz)->dir);
        free(*raiz);
        *raiz = NULL;
    }
}

/*------------------------------------------------------------------------*/
char isLeaf(const No *no)
{
    return no->dir == NULL && no->esq == NULL;
}

char isEqual(const No *xNo, const No *yNo)
{
    return xNo->len == yNo->len && xNo->freq == yNo->freq &&
           memcmp(xNo->str, yNo->str, (size_t)xNo->len) == 0;
}

/*------------------------------------------------------------------------*/
int comparaNos(const No *a, const No *b)
{
    int n, r;
    if (a->freq != b->freq) return a->freq < b->freq ? -1 : 1;
    n = a->len < b->len ? a->len : b->len;
    r = n ? memcmp(a->str, b->str, (size_t)n) : 0;
    if (r != 0) return r;
    return a->len - b->len;
}

/*------------------------------------------------------------------------*/
int huffAltura(const No *raiz)
{
    int he, hd;
    if (raiz == NULL) return 0;
    he = huffAltura(raiz->esq);
    hd = huffAltura(raiz->dir);
    return 1 + (he > hd ? he : hd);
}

int huffContaFolhas(const No *raiz)
{
    if (raiz == NULL) return 0;
    if (isLeaf(raiz)) return 1;
    return huffContaFolhas(raiz->esq) + huffContaFolhas(raiz->dir);
}

/*------------------------------------------------------------------------*/
static int gerarRec(No *no, uint64_t code, int len)
{
    if (no == NULL) return 1;
    if (isLeaf(no)) {
        no->code = code;
        no->codeLen = len;
        return 1;
    }
    if (len >= HUFF_MAX_BITS) return 0;
    return gerarRec(no->esq, code << 1, len + 1) &&
           gerarRec(no->dir, (code << 1) | 1u, len + 1);
}

int gerarCodigos(No *raiz)
{
    if (raiz == NULL) return 1;
    if (isLeaf(raiz)) {                 /* texto com um unico simbolo */
        raiz->code = 0;
        raiz->codeLen = 1;
        return 1;
    }
    return gerarRec(raiz, 0, 0);
}

void codigoParaStr(const No *folha, char *dst)
{
    int i;
    for (i = 0; i < folha->codeLen; i++)
        dst[i] = ((folha->code >> (folha->codeLen - 1 - i)) & 1u) ? '1' : '0';
    dst[folha->codeLen] = '\0';
}

/*------------------------------------------------------------------------*/
No *huffProximoBit(No *raiz, No **atual, int bit)
{
    No *p;
    if (raiz == NULL) return NULL;
    if (isLeaf(raiz)) return raiz;      /* arvore de uma folha so */
    if (*atual == NULL) *atual = raiz;
    p = bit ? (*atual)->dir : (*atual)->esq;
    if (p == NULL) { *atual = raiz; return NULL; }   /* codigo invalido */
    if (isLeaf(p)) { *atual = raiz; return p; }
    *atual = p;
    return NULL;
}

/*------------------------------------------------------------------------*/
static void preOrdemRec(No *raiz, int nivel, HuffVisita visita, void *ctx)
{
    if (raiz == NULL) return;
    visita(raiz, nivel, ctx);
    preOrdemRec(raiz->esq, nivel + 1, visita, ctx);
    preOrdemRec(raiz->dir, nivel + 1, visita, ctx);
}

void huffPreOrdem(No *raiz, HuffVisita visita, void *ctx)
{
    if (visita != NULL) preOrdemRec(raiz, 0, visita, ctx);
}
