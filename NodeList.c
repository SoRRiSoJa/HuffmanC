/*
 * File:   NodeList.c
 * Author: joao
 *
 * Implementacao da Lista de Nos de Huffman. Somente dados, sem tela.
 *
 * Created on 9 de Maio de 2016, 15:51
 */
#include "NodeList.h"

#include <stdlib.h>
#include <string.h>

/*------------------------------------------------------------------------*/
list *criaCaixa(No *info)
{
    list *nc = (list *)malloc(sizeof(list));
    if (nc == NULL) return NULL;
    nc->info = info;
    nc->prox = NULL;
    return nc;
}

int enqueue(list **ll, No *info)
{
    list *aux, *nc = criaCaixa(info);
    if (nc == NULL) return 0;
    if (*ll == NULL) {
        *ll = nc;
    } else {
        aux = *ll;
        while (aux->prox != NULL) aux = aux->prox;
        aux->prox = nc;
    }
    return 1;
}

int enqueueFim(list **ini, list **fim, No *info)
{
    list *nc = criaCaixa(info);
    if (nc == NULL) return 0;
    if (*ini == NULL) *ini = nc;
    else (*fim)->prox = nc;
    *fim = nc;
    return 1;
}

void deEnqueue(list **llist, No **node)
{
    list *ant;
    if (*llist != NULL) {
        *node = (*llist)->info;
        ant = *llist;
        *llist = (*llist)->prox;
        free(ant);
    } else {
        *node = NULL;
    }
}

/*------------------------------------------------------------------------*/
int getLenght(const list *l)
{
    int cont = 0;
    for (; l != NULL; l = l->prox) cont++;
    return cont;
}

uint64_t contaPalavras(const list *l)
{
    uint64_t n = 0;
    for (; l != NULL; l = l->prox) n += l->info->freq;
    return n;
}

void normalizaFi(list *l)
{
    uint64_t total = contaPalavras(l);
    for (; l != NULL; l = l->prox)
        l->info->Fi = total ? (double)l->info->freq / (double)total : 0.0;
}

void percorrerLista(const list *l, ListVisita visita, void *ctx)
{
    int pos = 0;
    if (visita == NULL) return;
    for (; l != NULL; l = l->prox) visita(l->info, pos++, ctx);
}

void killLista(list **l, int liberaNos)
{
    No *no;
    while (*l != NULL) {
        deEnqueue(l, &no);
        if (liberaNos) free(no);
    }
}

/*------------------------------------------------------------------------*/
/* Heapsort                                                                */
/*------------------------------------------------------------------------*/
/* Desce o elemento v[i] ate restaurar o heap maximo em v[0..n-1] */
static void peneira(No **v, int i, int n)
{
    No *x = v[i];
    int filho;
    while ((filho = 2 * i + 1) < n) {
        if (filho + 1 < n && comparaNos(v[filho + 1], v[filho]) > 0) filho++;
        if (comparaNos(v[filho], x) <= 0) break;
        v[i] = v[filho];
        i = filho;
    }
    v[i] = x;
}

int heapSortLista(list **l)
{
    int n = getLenght(*l), i;
    No **v, *t;
    list *p;

    if (n < 2) return 1;
    v = (No **)malloc(sizeof(No *) * (size_t)n);
    if (v == NULL) return 0;

    for (i = 0, p = *l; p != NULL; p = p->prox) v[i++] = p->info;

    for (i = n / 2 - 1; i >= 0; i--) peneira(v, i, n);   /* monta o heap */
    for (i = n - 1; i > 0; i--) {                         /* extrai o maior */
        t = v[0]; v[0] = v[i]; v[i] = t;
        peneira(v, 0, i);
    }

    for (i = 0, p = *l; p != NULL; p = p->prox) p->info = v[i++];
    free(v);
    return 1;
}

/*------------------------------------------------------------------------*/
/* Inteiros little-endian                                                  */
/*------------------------------------------------------------------------*/
int escreveU32(FILE *f, uint32_t v)
{
    unsigned char b[4];
    int i;
    for (i = 0; i < 4; i++) b[i] = (unsigned char)(v >> (8 * i));
    return fwrite(b, 1, 4, f) == 4;
}

int escreveU64(FILE *f, uint64_t v)
{
    return escreveU32(f, (uint32_t)v) && escreveU32(f, (uint32_t)(v >> 32));
}

int leU32(FILE *f, uint32_t *v)
{
    unsigned char b[4];
    if (fread(b, 1, 4, f) != 4) return 0;
    *v = (uint32_t)b[0] | ((uint32_t)b[1] << 8) | ((uint32_t)b[2] << 16) | ((uint32_t)b[3] << 24);
    return 1;
}

/* Inteiro de tamanho variavel: 7 bits por byte, bit 7 = "continua" */
int escreveVarint(FILE *f, uint64_t v)
{
    unsigned char b;
    do {
        b = (unsigned char)(v & 0x7F);
        v >>= 7;
        if (v) b |= 0x80;
        if (fputc(b, f) == EOF) return 0;
    } while (v);
    return 1;
}

int leVarint(FILE *f, uint64_t *v)
{
    int c, desloc = 0;
    *v = 0;
    do {
        if ((c = getc(f)) == EOF || desloc > 63) return 0;
        *v |= (uint64_t)(c & 0x7F) << desloc;
        desloc += 7;
    } while (c & 0x80);
    return 1;
}

int leU64(FILE *f, uint64_t *v)
{
    uint32_t lo, hi;
    if (!leU32(f, &lo) || !leU32(f, &hi)) return 0;
    *v = (uint64_t)lo | ((uint64_t)hi << 32);
    return 1;
}

/*------------------------------------------------------------------------*/
/* Tabela binaria                                                          */
/*------------------------------------------------------------------------*/
int gravaTabela(FILE *f, const list *l)
{
    if (!escreveU32(f, (uint32_t)getLenght(l))) return 0;
    for (; l != NULL; l = l->prox) {
        unsigned char len = (unsigned char)l->info->len;
        if (fwrite(&len, 1, 1, f) != 1) return 0;
        if (fwrite(l->info->str, 1, len, f) != len) return 0;
        if (!escreveVarint(f, l->info->freq)) return 0;
    }
    return 1;
}

long recuperaTabela(FILE *f, list **l)
{
    uint32_t n, i;
    unsigned char len, buf[TF];
    uint64_t freq;
    list *fim = NULL;
    No *no;

    *l = NULL;
    if (!leU32(f, &n)) return -1;
    for (i = 0; i < n; i++) {
        if (fread(&len, 1, 1, f) != 1 || len == 0 || len > TF) goto erro;
        if (fread(buf, 1, len, f) != len) goto erro;
        if (!leVarint(f, &freq) || freq == 0) goto erro;
        no = criaNo(buf, len, freq);
        if (no == NULL) goto erro;
        if (!enqueueFim(l, &fim, no)) { free(no); goto erro; }
    }
    normalizaFi(*l);
    return (long)n;

erro:
    killLista(l, 1);
    return -1;
}

/*------------------------------------------------------------------------*/
/* Tabela texto (.tab)                                                     */
/*------------------------------------------------------------------------*/
static void escreveEscapado(FILE *f, const No *no)
{
    int i;
    for (i = 0; i < no->len; i++) {
        unsigned char c = no->str[i];
        switch (c) {
        case '\n': fputs("\\n", f); break;
        case '\r': fputs("\\r", f); break;
        case '\t': fputs("\\t", f); break;
        case ' ':  fputs("\\s", f); break;
        case ';':  fputs("\\;", f); break;
        case '\\': fputs("\\\\", f); break;
        default:
            if (c < 32 || c == 127) fprintf(f, "\\x%02X", c);
            else fputc(c, f);
        }
    }
}

int gravaLista(const char *fileName, const list *l)
{
    char codigo[HUFF_MAX_BITS + 1];
    FILE *arquivo = fopen(fileName, "wb");
    int ok;

    if (arquivo == NULL) return 0;
    fputs("# simbolo;freq;Fi;codigo\n", arquivo);
    for (; l != NULL; l = l->prox) {
        escreveEscapado(arquivo, l->info);
        codigoParaStr(l->info, codigo);
        fprintf(arquivo, ";%llu;%.6f;%s\n",
                (unsigned long long)l->info->freq, l->info->Fi, codigo);
    }
    ok = !ferror(arquivo);
    if (fclose(arquivo) != 0) ok = 0;
    return ok;
}
