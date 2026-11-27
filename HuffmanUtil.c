/*
 * File:   HuffmanUtil.c
 * Author: joao
 *
 * Implementacao dos utilitarios de Huffman. Somente dados, sem tela.
 *
 * Created on 9 de Maio de 2016, 19:13
 */
#include "HuffmanUtil.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static const char ASSINATURA[4] = { 'L', 'S', 'M', 'H' };

/*========================================================================*/
/* Mensagens                                                               */
/*========================================================================*/
const char *huffMsgErro(int erro)
{
    switch (erro) {
    case HUFF_OK:             return "OK";
    case HUFF_ERR_ABRIR:      return "Cannot open the input file";
    case HUFF_ERR_CRIAR:      return "Cannot create the output file";
    case HUFF_ERR_GRAVACAO:   return "Error writing the output file";
    case HUFF_ERR_LEITURA:    return "Error reading the input file";
    case HUFF_ERR_MEMORIA:    return "Not enough memory";
    case HUFF_ERR_FORMATO:    return "Not a compressed (.PAC) file";
    case HUFF_ERR_CORROMPIDO: return "Compressed file is damaged";
    case HUFF_ERR_CODIGO:     return "Huffman code too long";
    default:                  return "Unknown error";
    }
}

/*========================================================================*/
/* CRC-32                                                                  */
/*========================================================================*/
uint32_t huffCrc32(uint32_t crc, const unsigned char *buf, size_t n)
{
    static uint32_t tabela[256];
    static int pronta = 0;
    size_t i;

    if (!pronta) {
        uint32_t c, k;
        int j;
        for (k = 0; k < 256; k++) {
            c = k;
            for (j = 0; j < 8; j++) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            tabela[k] = c;
        }
        pronta = 1;
    }
    crc = ~crc;
    for (i = 0; i < n; i++) crc = tabela[(crc ^ buf[i]) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

/*========================================================================*/
/* Arquivos                                                                */
/*========================================================================*/
long long getFileLenth(const char *fileName)
{
    struct stat st;
    if (stat(fileName, &st) != 0) return -1;
    return (long long)st.st_size;
}

int recuperaNome(const char *nomeArq, char *nomeOriginal, size_t tam)
{
    size_t len = strlen(nomeArq), le = strlen(HUFF_EXT_PAC);
    int tem = len > le && strcmp(nomeArq + len - le, HUFF_EXT_PAC) == 0;
    size_t n = tem ? len - le : len;
    if (tam == 0) return tem;
    if (n >= tam) n = tam - 1;
    memcpy(nomeOriginal, nomeArq, n);
    nomeOriginal[n] = '\0';
    return tem;
}

int isArquivoPac(const char *nome)
{
    char b[4];
    FILE *f = fopen(nome, "rb");
    int ok;
    if (f == NULL) return 0;
    ok = fread(b, 1, 4, f) == 4 && memcmp(b, ASSINATURA, 4) == 0;
    fclose(f);
    return ok;
}

/*========================================================================*/
/* Divisao do texto em simbolos                                            */
/*========================================================================*/
enum { CL_ESPACO, CL_PONTO, CL_PALAVRA };

static int classe(int c)
{
    switch (c) {
    case ' ': case '\t': case '\n': case '\r': case '\v': case '\f':
        return CL_ESPACO;
    case '.': case ',': case ';': case '?': case '!': case ':':
        return CL_PONTO;
    default:
        return CL_PALAVRA;
    }
}

/* Le o proximo simbolo: uma palavra, um sinal de pontuacao ou uma
 * sequencia de espacos (no maximo TF bytes). Retorna o tamanho (0 = fim).
 * *crc e *bytes acumulam o que foi lido. */
static int proximoToken(FILE *f, unsigned char *buf, uint32_t *crc, uint64_t *bytes)
{
    int c, cl, n;

    if ((c = getc(f)) == EOF) return 0;
    buf[0] = (unsigned char)c;
    n = 1;
    cl = classe(c);
    if (cl != CL_PONTO) {
        while (n < TF && (c = getc(f)) != EOF) {
            if (classe(c) != cl) { ungetc(c, f); break; }
            buf[n++] = (unsigned char)c;
        }
    }
    if (crc) *crc = huffCrc32(*crc, buf, (size_t)n);
    if (bytes) *bytes += (uint64_t)n;
    return n;
}

/*========================================================================*/
/* Tabela hash simbolo -> folha (para contar e codificar rapido)           */
/*========================================================================*/
#define HASH_BITS 16
#define HASH_TAM  (1u << HASH_BITS)

typedef struct HEnt {
    No *no;
    struct HEnt *prox;
} HEnt;

typedef struct {
    HEnt **b;
} Hash;

static uint32_t hashBytes(const unsigned char *s, int n)
{
    uint32_t h = 2166136261u;           /* FNV-1a */
    int i;
    for (i = 0; i < n; i++) { h ^= s[i]; h *= 16777619u; }
    return h & (HASH_TAM - 1);
}

static int hashInit(Hash *h)
{
    h->b = (HEnt **)calloc(HASH_TAM, sizeof(HEnt *));
    return h->b != NULL;
}

static void hashFree(Hash *h)
{
    uint32_t i;
    HEnt *e, *p;
    if (h->b == NULL) return;
    for (i = 0; i < HASH_TAM; i++)
        for (e = h->b[i]; e != NULL; e = p) { p = e->prox; free(e); }
    free(h->b);
    h->b = NULL;
}

static No *hashBusca(const Hash *h, const unsigned char *s, int n)
{
    HEnt *e;
    for (e = h->b[hashBytes(s, n)]; e != NULL; e = e->prox)
        if (e->no->len == n && memcmp(e->no->str, s, (size_t)n) == 0) return e->no;
    return NULL;
}

static int hashInsere(Hash *h, No *no)
{
    uint32_t k = hashBytes(no->str, no->len);
    HEnt *e = (HEnt *)malloc(sizeof(HEnt));
    if (e == NULL) return 0;
    e->no = no;
    e->prox = h->b[k];
    h->b[k] = e;
    return 1;
}

/*========================================================================*/
/* Lista de frequencias                                                    */
/*========================================================================*/
static void limpaInfo(HuffInfo *info)
{
    memset(info, 0, sizeof *info);
}

/* Conta os simbolos do arquivo, preenchendo a lista e o hash. */
static int contarSimbolos(const char *fileName, list **l, Hash *h, HuffInfo *info)
{
    unsigned char buf[TF];
    list *fim = NULL;
    FILE *f;
    No *no;
    int n, erro = HUFF_OK;

    *l = NULL;
    f = fopen(fileName, "rb");
    if (f == NULL) return HUFF_ERR_ABRIR;

    while ((n = proximoToken(f, buf, &info->crc, &info->tamOriginal)) > 0) {
        info->nTokens++;
        no = hashBusca(h, buf, n);
        if (no != NULL) { no->freq++; continue; }
        no = criaNo(buf, n, 1);
        if (no == NULL || !hashInsere(h, no) || !enqueueFim(l, &fim, no)) {
            free(no);                    /* nao entrou na lista */
            erro = HUFF_ERR_MEMORIA;
            break;
        }
    }
    if (erro == HUFF_OK && ferror(f)) erro = HUFF_ERR_LEITURA;
    fclose(f);

    if (erro == HUFF_OK) {
        normalizaFi(*l);
        if (!heapSortLista(l)) erro = HUFF_ERR_MEMORIA;      /* ordena por Fi */
        info->nSimbolos = (uint32_t)getLenght(*l);
    }
    return erro;
}

int fileTolist(const char *fileName, list **l, HuffInfo *info)
{
    HuffInfo local;
    Hash h;
    int erro;

    if (info == NULL) info = &local;
    limpaInfo(info);
    if (!hashInit(&h)) return HUFF_ERR_MEMORIA;
    erro = contarSimbolos(fileName, l, &h, info);
    hashFree(&h);
    if (erro != HUFF_OK) killLista(l, 1);
    return erro;
}

/*========================================================================*/
/* Montagem da arvore (metodo das duas filas)                              */
/*========================================================================*/
/* Libera somente os nos internos (as folhas pertencem a lista) */
static void liberaInternos(No *no)
{
    if (no == NULL || isLeaf(no)) return;
    liberaInternos(no->esq);
    liberaInternos(no->dir);
    free(no);
}

/* Retira o no de menor frequencia entre a lista de folhas (cursor *f) e
 * a fila de nos internos. Em empate a folha tem preferencia. */
static No *retiraMenor(const list **f, list **ini)
{
    No *no;
    if (*f != NULL && (*ini == NULL || (*f)->info->freq <= (*ini)->info->freq)) {
        no = (*f)->info;
        *f = (*f)->prox;
        return no;
    }
    deEnqueue(ini, &no);
    return no;
}

/* As folhas ja estao em ordem crescente e os nos internos sao criados em
 * ordem crescente de frequencia; assim basta comparar o inicio das duas
 * filas a cada passo (sem reordenar nada). */
int montarArvore(const list *l, No **huffmanTree)
{
    const list *f = l;
    list *ini = NULL, *fim = NULL;
    No *a, *b, *novo;

    *huffmanTree = NULL;
    if (l == NULL) return 1;

    for (;;) {
        a = retiraMenor(&f, &ini);
        if (f == NULL && ini == NULL) { *huffmanTree = a; return 1; }
        b = retiraMenor(&f, &ini);
        novo = criaNoInterno(a, b);                 /* menor a esq, maior a dir */
        if (novo == NULL || !enqueueFim(&ini, &fim, novo)) {
            if (novo) free(novo);
            liberaInternos(a);
            liberaInternos(b);
            while (ini != NULL) { deEnqueue(&ini, &a); liberaInternos(a); }
            return 0;
        }
    }
}

/*========================================================================*/
/* Gravacao de bits em variaveis de 4 bytes                                */
/*========================================================================*/
typedef struct {
    FILE *f;
    uint32_t buf;                   /* a variavel de 4 bytes */
    int nb;                         /* bits ja colocados em buf */
    uint64_t total;
    uint32_t words;
    int erro;
    char *amostra;
} BitWriter;

static void bwPoeBit(BitWriter *w, int bit)
{
    w->buf = (w->buf << 1) | (uint32_t)(bit & 1);
    if (w->total < HUFF_AMOSTRA) w->amostra[w->total] = bit ? '1' : '0';
    w->total++;
    if (++w->nb == 32) {
        if (!escreveU32(w->f, w->buf)) w->erro = 1;
        w->words++;
        w->buf = 0;
        w->nb = 0;
    }
}

static void bwPoeCodigo(BitWriter *w, const No *folha)
{
    int i;
    for (i = folha->codeLen - 1; i >= 0; i--)
        bwPoeBit(w, (int)((folha->code >> i) & 1u));
}

static void bwFinaliza(BitWriter *w)
{
    if (w->nb > 0) {                /* completa a ultima variavel com zeros */
        w->buf <<= (32 - w->nb);
        if (!escreveU32(w->f, w->buf)) w->erro = 1;
        w->words++;
        w->buf = 0;
        w->nb = 0;
    }
}

/*========================================================================*/
/* Compactacao                                                             */
/*========================================================================*/
int compactarArquivo(const char *nomeArq, const char *nomePac, const char *nomeTab,
                     HuffInfo *info, No **arvore)
{
    HuffInfo local;
    Hash h;
    list *l = NULL, *p;
    No *raiz = NULL, *no;
    FILE *fonte = NULL, *saida = NULL;
    BitWriter w;
    unsigned char buf[TF];
    uint64_t nBits = 0;
    long long tam;
    int n, erro;

    if (info == NULL) info = &local;
    limpaInfo(info);
    if (arvore) *arvore = NULL;
    if (!hashInit(&h)) return HUFF_ERR_MEMORIA;

    /* 1) lista de frequencias ordenada */
    erro = contarSimbolos(nomeArq, &l, &h, info);
    if (erro != HUFF_OK) goto fim;

    /* 2) arvore e codigos */
    if (!montarArvore(l, &raiz)) { erro = HUFF_ERR_MEMORIA; goto fim; }
    if (!gerarCodigos(raiz)) { erro = HUFF_ERR_CODIGO; goto fim; }
    info->altura = huffAltura(raiz);
    for (p = l; p != NULL; p = p->prox) nBits += p->info->freq * (uint64_t)p->info->codeLen;
    info->nBits = nBits;

    /* 3) cabecalho + tabela */
    saida = fopen(nomePac, "wb");
    if (saida == NULL) { erro = HUFF_ERR_CRIAR; goto fim; }
    if (fwrite(ASSINATURA, 1, 4, saida) != 4 ||
        !escreveU32(saida, HUFF_VERSAO) ||
        !escreveU64(saida, info->tamOriginal) ||
        !escreveU32(saida, info->crc) ||
        !gravaTabela(saida, l) ||
        !escreveU64(saida, nBits) ||
        !escreveU32(saida, (uint32_t)((nBits + 31) / 32))) {
        erro = HUFF_ERR_GRAVACAO;
        goto fim;
    }

    /* 4) segunda leitura: grava o codigo de cada simbolo */
    fonte = fopen(nomeArq, "rb");
    if (fonte == NULL) { erro = HUFF_ERR_ABRIR; goto fim; }
    memset(&w, 0, sizeof w);
    w.f = saida;
    w.amostra = info->amostra;
    while ((n = proximoToken(fonte, buf, NULL, NULL)) > 0) {
        no = hashBusca(&h, buf, n);
        if (no == NULL) { erro = HUFF_ERR_LEITURA; goto fim; }   /* arquivo mudou */
        bwPoeCodigo(&w, no);
    }
    bwFinaliza(&w);
    if (w.erro) { erro = HUFF_ERR_GRAVACAO; goto fim; }
    if (w.total != nBits || ferror(fonte)) { erro = HUFF_ERR_LEITURA; goto fim; }
    info->nWords = w.words;
    info->amostra[w.total < HUFF_AMOSTRA ? w.total : HUFF_AMOSTRA] = '\0';

    if (fclose(saida) != 0) { saida = NULL; erro = HUFF_ERR_GRAVACAO; goto fim; }
    saida = NULL;
    tam = getFileLenth(nomePac);
    info->tamCompactado = tam > 0 ? (uint64_t)tam : 0;

    /* 5) tabela legivel */
    if (nomeTab != NULL && !gravaLista(nomeTab, l)) erro = HUFF_ERR_GRAVACAO;

fim:
    if (fonte) fclose(fonte);
    if (saida) fclose(saida);
    hashFree(&h);
    if (raiz != NULL) {
        killLista(&l, 0);           /* as folhas pertencem a arvore */
        if (arvore && erro == HUFF_OK) *arvore = raiz;
        else killHuffman(&raiz);
    } else {
        killLista(&l, 1);
    }
    return erro;
}

/*========================================================================*/
/* Descompactacao                                                          */
/*========================================================================*/
int descompactarArquivo(const char *nomePac, const char *nomeSaida,
                        HuffInfo *info, No **arvore)
{
    HuffInfo local;
    FILE *ent = NULL, *saida = NULL;
    list *l = NULL;
    No *raiz = NULL, *atual = NULL, *folha;
    char sig[4];
    uint32_t versao, nWords, word, crc = 0, i;
    uint64_t nBits, lidos = 0;
    long n;
    int b, erro = HUFF_OK;
    long long tam;

    if (info == NULL) info = &local;
    limpaInfo(info);
    if (arvore) *arvore = NULL;

    ent = fopen(nomePac, "rb");
    if (ent == NULL) return HUFF_ERR_ABRIR;
    tam = getFileLenth(nomePac);
    info->tamCompactado = tam > 0 ? (uint64_t)tam : 0;

    /* 1) cabecalho */
    if (fread(sig, 1, 4, ent) != 4 || memcmp(sig, ASSINATURA, 4) != 0 ||
        !leU32(ent, &versao) || versao != HUFF_VERSAO) {
        erro = HUFF_ERR_FORMATO;
        goto fim;
    }
    if (!leU64(ent, &info->tamOriginal) || !leU32(ent, &info->crc)) {
        erro = HUFF_ERR_CORROMPIDO;
        goto fim;
    }

    /* 2) tabela -> lista ordenada -> arvore (a mesma da compactacao) */
    n = recuperaTabela(ent, &l);
    if (n < 0) { erro = HUFF_ERR_CORROMPIDO; goto fim; }
    info->nSimbolos = (uint32_t)n;
    info->nTokens = contaPalavras(l);
    if (!heapSortLista(&l) || !montarArvore(l, &raiz)) { erro = HUFF_ERR_MEMORIA; goto fim; }
    if (!gerarCodigos(raiz)) { erro = HUFF_ERR_CODIGO; goto fim; }
    info->altura = huffAltura(raiz);

    if (!leU64(ent, &nBits) || !leU32(ent, &nWords) ||
        (uint64_t)nWords != (nBits + 31) / 32 || (raiz == NULL && nBits != 0)) {
        erro = HUFF_ERR_CORROMPIDO;
        goto fim;
    }
    info->nBits = nBits;
    info->nWords = nWords;

    /* 3) le as variaveis de 4 bytes e percorre a arvore bit a bit */
    saida = fopen(nomeSaida, "wb");
    if (saida == NULL) { erro = HUFF_ERR_CRIAR; goto fim; }
    for (i = 0; i < nWords; i++) {
        if (!leU32(ent, &word)) { erro = HUFF_ERR_CORROMPIDO; goto fim; }
        for (b = 31; b >= 0 && lidos < nBits; b--, lidos++) {
            int bit = (int)((word >> b) & 1u);
            if (lidos < HUFF_AMOSTRA) info->amostra[lidos] = bit ? '1' : '0';
            folha = huffProximoBit(raiz, &atual, bit);
            if (folha != NULL) {
                if (fwrite(folha->str, 1, (size_t)folha->len, saida) != (size_t)folha->len) {
                    erro = HUFF_ERR_GRAVACAO;
                    goto fim;
                }
                crc = huffCrc32(crc, folha->str, (size_t)folha->len);
                info->tamRestaurado += (uint64_t)folha->len;
            }
        }
    }
    info->amostra[lidos < HUFF_AMOSTRA ? lidos : HUFF_AMOSTRA] = '\0';
    if (fclose(saida) != 0) { saida = NULL; erro = HUFF_ERR_GRAVACAO; goto fim; }
    saida = NULL;

    info->crcOk = (crc == info->crc && info->tamRestaurado == info->tamOriginal);
    if (!info->crcOk) erro = HUFF_ERR_CORROMPIDO;

fim:
    if (ent) fclose(ent);
    if (saida) fclose(saida);
    if (raiz != NULL) {
        killLista(&l, 0);
        if (arvore) *arvore = raiz;
        else killHuffman(&raiz);
    } else {
        killLista(&l, 1);
    }
    return erro;
}
