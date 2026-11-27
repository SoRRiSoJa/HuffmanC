/*
 * File:   Huffman.h
 * Author: joao
 *
 * Estrutura de dados da Arvore de Huffman (somente dados, sem tela).
 *
 * Cada folha guarda um simbolo (uma palavra, um sinal de pontuacao ou uma
 * sequencia de espacos/quebras de linha) e sua frequencia. Os nos internos
 * guardam a soma das frequencias dos filhos.
 *
 * Created on 9 de Maio de 2016, 15:22
 */
#ifndef HUFFMAN_H
#define HUFFMAN_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define TF 48                   /* tamanho maximo de um simbolo, em bytes */
#define HUFF_MAX_BITS 64        /* tamanho maximo de um codigo de Huffman */

/* Estrutura de dados ----------------------------------------------------
 * str      - bytes do simbolo (nao e terminado em '\0': use len)
 * len      - quantidade de bytes em str (0 em nos internos)
 * freq     - quantas vezes o simbolo aparece no texto (soma, nos internos)
 * Fi       - frequencia relativa (freq / total de simbolos do texto)
 * code     - codigo de Huffman da folha (bits alinhados a direita)
 * codeLen  - quantidade de bits do codigo (0 = ainda nao gerado)
 * esq, dir - filhos (0 = esquerda, 1 = direita)
 */
struct HuffNode {
    unsigned char str[TF];
    int len;
    uint64_t freq;
    double Fi;
    uint64_t code;
    int codeLen;
    struct HuffNode *esq, *dir;
};
typedef struct HuffNode No;

/* Funcao visitante para percursos (nivel: raiz = 0) */
typedef void (*HuffVisita)(const No *no, int nivel, void *ctx);

/*------------------------------------------------------------------------*/
No  *criaNo(const unsigned char *word, int len, uint64_t freq); /* NULL = sem memoria */
No  *criaNoInterno(No *esq, No *dir);  /* freq = soma dos filhos      */
void init(No **raiz);
void killHuffman(No **raiz);           /* libera a arvore inteira     */
char isLeaf(const No *no);
char isEqual(const No *xNo, const No *yNo);

/* Ordem total entre nos: menor frequencia primeiro; empate decidido pelos
 * bytes do simbolo. Garante que a mesma tabela produz sempre a mesma arvore.
 * Retorna <0, 0 ou >0. */
int  comparaNos(const No *a, const No *b);

int  huffAltura(const No *raiz);       /* 0 = vazia                    */
int  huffContaFolhas(const No *raiz);

/* Gera o codigo de todas as folhas (campos code/codeLen).
 * Uma arvore com uma unica folha recebe o codigo "0".
 * Retorna 1 se ok, 0 se algum codigo passar de HUFF_MAX_BITS. */
int  gerarCodigos(No *raiz);

/* Escreve o codigo da folha como texto "0101..." em dst (codeLen+1 bytes). */
void codigoParaStr(const No *folha, char *dst);

/* Decodificacao bit a bit: avanca *atual pelo bit (0 = esq, 1 = dir).
 * Retorna a folha alcancada (e reinicia *atual na raiz) ou NULL.
 * Numa arvore de uma folha so, todo bit devolve essa folha. */
No  *huffProximoBit(No *raiz, No **atual, int bit);

/* Percurso em pre-ordem chamando visita para cada no. */
void huffPreOrdem(No *raiz, HuffVisita visita, void *ctx);

#ifdef __cplusplus
}
#endif

#endif /* HUFFMAN_H */
