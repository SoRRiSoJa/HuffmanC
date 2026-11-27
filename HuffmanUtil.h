/*
 * File:   HuffmanUtil.h
 * Author: joao
 *
 * Utilitarios da codificacao de Huffman: leitura do texto, montagem da
 * arvore a partir da lista de nos, compactacao e descompactacao de
 * arquivos. Somente dados: nenhuma funcao de tela.
 *
 * Simbolos: o texto e dividido em palavras, sinais de pontuacao (. , ; ? ! :)
 * e sequencias de espacos/quebras de linha. Como os espacos tambem viram
 * simbolos, a descompactacao reproduz o arquivo original byte a byte.
 *
 * Formato do arquivo .PAC (inteiros em little-endian):
 *     char[4]  "LSMH"                 assinatura
 *     u32      versao (2)
 *     u64      tamanho do arquivo original, em bytes
 *     u32      CRC-32 do arquivo original
 *     tabela   u32 n; n x (u8 len, len bytes, freq varint)  (ver NodeList.h)
 *     u64      quantidade de bits do codigo de Huffman
 *     u32      quantidade de palavras de 32 bits
 *     u32[]    os bits do codigo, 32 por variavel de 4 bytes, do bit mais
 *              significativo para o menos; a ultima e completada com zeros
 *
 * Created on 9 de Maio de 2016, 19:13
 */
#ifndef HUFFMANUTIL_H
#define HUFFMANUTIL_H

#include <stdint.h>
#include "Huffman.h"
#include "NodeList.h"

#ifdef __cplusplus
extern "C" {
#endif

#define HUFF_EXT_PAC ".PAC"
#define HUFF_EXT_TAB ".tab"
#define HUFF_VERSAO  2
#define HUFF_AMOSTRA 128            /* bits guardados em HuffInfo.amostra */

/* Codigos de retorno */
enum {
    HUFF_OK = 0,
    HUFF_ERR_ABRIR,                 /* nao foi possivel abrir o arquivo de entrada */
    HUFF_ERR_CRIAR,                 /* nao foi possivel criar o arquivo de saida   */
    HUFF_ERR_GRAVACAO,              /* erro ao gravar                              */
    HUFF_ERR_LEITURA,               /* erro ao ler / arquivo mudou durante a leitura */
    HUFF_ERR_MEMORIA,               /* memoria insuficiente                        */
    HUFF_ERR_FORMATO,               /* arquivo nao e um .PAC desta versao          */
    HUFF_ERR_CORROMPIDO,            /* .PAC danificado                             */
    HUFF_ERR_CODIGO                 /* codigo de Huffman maior que HUFF_MAX_BITS   */
};

/* Informacoes do ultimo processamento (para o programa exibir) */
typedef struct {
    uint64_t tamOriginal;           /* bytes do arquivo original              */
    uint64_t tamCompactado;         /* bytes do .PAC                          */
    uint64_t tamRestaurado;         /* bytes gravados na descompactacao       */
    uint64_t nTokens;               /* simbolos lidos do texto                */
    uint64_t nBits;                 /* bits do codigo de Huffman              */
    uint32_t nSimbolos;             /* simbolos distintos (folhas)            */
    uint32_t nWords;                /* variaveis de 4 bytes gravadas          */
    uint32_t crc;                   /* CRC-32 do original                     */
    int      crcOk;                 /* descompactacao: 1 = conferiu           */
    int      altura;                /* altura da arvore                       */
    char     amostra[HUFF_AMOSTRA + 1]; /* inicio do codigo, como "0101..."   */
} HuffInfo;

/* Mensagem de texto para um codigo de retorno */
const char *huffMsgErro(int erro);

/*------------------------------------------------------------------------*/
/* Le o arquivo texto e cria a lista de nos (uma folha por simbolo),
 * com Fi calculada e ordenada por frequencia (heapsort).
 * info pode ser NULL. Retorna HUFF_OK ou um erro. */
int  fileTolist(const char *fileName, list **l, HuffInfo *info);

/* Monta a arvore de Huffman a partir da lista ORDENADA de folhas.
 * A lista nao e destruida: suas folhas passam a fazer parte da arvore.
 * Para liberar tudo: killHuffman(&arvore) e killLista(&l, 0).
 * Retorna 1 = ok, 0 = sem memoria. */
int  montarArvore(const list *l, No **huffmanTree);

/* Compacta nomeArq em nomePac e grava a tabela legivel em nomeTab
 * (nomeTab pode ser NULL). Se arvore != NULL recebe a arvore usada
 * (liberar com killHuffman). info pode ser NULL. */
int  compactarArquivo(const char *nomeArq, const char *nomePac, const char *nomeTab,
                      HuffInfo *info, No **arvore);

/* Restaura nomePac em nomeSaida. Confere tamanho e CRC-32 (info->crcOk).
 * Se arvore != NULL recebe a arvore reconstruida (liberar com killHuffman). */
int  descompactarArquivo(const char *nomePac, const char *nomeSaida,
                         HuffInfo *info, No **arvore);

/* 1 se o arquivo comeca com a assinatura de um .PAC */
int  isArquivoPac(const char *nome);

/* Copia nomeArq sem a extensao .PAC para nomeOriginal (tamanho tam).
 * Retorna 1 se havia a extensao, 0 caso contrario (copia sem mudar). */
int  recuperaNome(const char *nomeArq, char *nomeOriginal, size_t tam);

/* Tamanho do arquivo em bytes, ou -1 se nao existir */
long long getFileLenth(const char *fileName);

/* CRC-32 (o mesmo do zip/gzip). Comece com crc = 0. */
uint32_t huffCrc32(uint32_t crc, const unsigned char *buf, size_t n);

#ifdef __cplusplus
}
#endif

#endif /* HUFFMANUTIL_H */
