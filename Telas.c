/*
 * File:   Telas.c
 * Author: joao
 *
 * Telas do Huffman File Compressor sobre a tbwinmenu. Toda a parte de
 * tela/teclado fica aqui; Huffman.c, NodeList.c e HuffmanUtil.c so
 * manipulam dados.
 */
#define _DEFAULT_SOURCE         /* realpath, strdup */

#include "Telas.h"
#include "tbwinmenu.h"

#include <dirent.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

#define TITULO   "*** Large Shit Maker Huffman File Compressor v.3.0 ***"
#define COPYLEFT "*** Copyleft  (c) 2016-2026 v3.0 By Joao Andre ***"

/* Geometria do layout original (coordenadas da tbwinmenu, a partir de 1) */
#define PAINEL_COL   4          /* painel cinza: colunas 4..75     */
#define PAINEL_LARG  72
#define PAINEL_BARRA 5          /* barra azul do painel            */
#define PAINEL_LIN0  6          /* area cinza: linhas 6..22        */
#define PAINEL_LIN1  22
#define INFO_COL     37         /* painel de informacoes: 37..72   */
#define INFO_LARG    36
#define INFO_BARRA   9
#define INFO_LIN0    10         /* area preta: linhas 10..19       */

static int A_BARRA, A_FUNDO, A_PAINEL, A_BOTAO, A_BOTAO_SEL, A_ATALHO, A_SOMBRA,
           A_INFO, A_LISTA, A_LISTA_SEL, A_DICA, A_NO, A_FOLHA, A_ERRO, A_JANELA;

/*========================================================================*/
/* Base                                                                    */
/*========================================================================*/
int telaInicia(void)
{
    if (TBInit() != 0) return -1;
    A_BARRA     = FnAttr(TB_WHITE, TB_BLUE);
    A_FUNDO     = FnAttr(TB_BLACK, TB_CYAN);
    A_PAINEL    = FnAttr(TB_BLACK, TB_LIGHTGRAY);
    A_BOTAO     = FnAttr(TB_WHITE, TB_BLUE);
    A_BOTAO_SEL = FnAttr(TB_YELLOW, TB_BLUE);
    A_ATALHO    = FnAttr(TB_LIGHTRED, TB_BLUE);
    A_SOMBRA    = FnAttr(TB_BLACK, TB_BLACK);
    A_INFO      = FnAttr(TB_LIGHTGREEN, TB_BLACK);
    A_LISTA     = FnAttr(TB_RED, TB_LIGHTGRAY);
    A_LISTA_SEL = FnAttr(TB_WHITE, TB_RED);
    A_DICA      = FnAttr(TB_BLACK, TB_CYAN);
    A_NO        = FnAttr(TB_BLUE, TB_LIGHTGRAY);
    A_FOLHA     = FnAttr(TB_RED, TB_LIGHTGRAY);
    A_ERRO      = FnAttr(TB_WHITE, TB_RED);
    A_JANELA    = FnAttr(TB_WHITE, TB_BLUE);
    return 0;
}

void telaFinaliza(void)
{
    TBDone();
}

int telaTecla(void)
{
    return GetKey();
}

/*========================================================================*/
/* Texto                                                                   */
/*========================================================================*/
/* Quantos bytes ocupam as primeiras n celulas de s */
static size_t bytesDeCelulas(const char *s, int n, int *celulas)
{
    const unsigned char *p = (const unsigned char *)s;
    int c = 0;
    while (*p) {
        if ((*p & 0xC0) != 0x80) { if (c == n) break; c++; }
        p++;
    }
    if (celulas) *celulas = c;
    return (size_t)(p - (const unsigned char *)s);
}

void cortaTexto(char *dst, const char *src, int n)
{
    size_t b;
    if (n <= 0) { dst[0] = '\0'; return; }
    if (TBStrLen(src) <= n) {
        b = bytesDeCelulas(src, n, NULL);
    } else {
        b = bytesDeCelulas(src, n - 1, NULL);
        memcpy(dst, src, b);
        dst[b] = '~';
        dst[b + 1] = '\0';
        return;
    }
    memcpy(dst, src, b);
    dst[b] = '\0';
}

void formataTamanho(uint64_t bytes, char *dst, size_t n)
{
    if (bytes < 1024)
        snprintf(dst, n, "%llu Bytes", (unsigned long long)bytes);
    else if (bytes < 1024ull * 1024)
        snprintf(dst, n, "%.1f KB", (double)bytes / 1024.0);
    else
        snprintf(dst, n, "%.1f MB", (double)bytes / (1024.0 * 1024.0));
}

/* Linha de dica na linha 24 (fundo ciano) */
static void dica(const char *msg)
{
    QFill(24, 1, 1, 80, ' ', A_FUNDO);
    QPrintC(24, 1, 80, msg, A_DICA);
}

/*========================================================================*/
/* Moldura comum (antigo formArq)                                          */
/*========================================================================*/
static void desenhaMoldura(const char *tituloPainel)
{
    QFill(1, 1, 2, 80, ' ', A_BARRA);
    QPrintC(1, 1, 80, TITULO, A_BARRA);
    QFill(3, 1, 22, 80, ' ', A_FUNDO);
    QFill(PAINEL_BARRA, PAINEL_COL, 1, PAINEL_LARG, ' ', A_BARRA);
    QFill(PAINEL_LIN0, PAINEL_COL, PAINEL_LIN1 - PAINEL_LIN0 + 1, PAINEL_LARG, ' ', A_PAINEL);
    if (tituloPainel)
        QPrintC(PAINEL_BARRA, PAINEL_COL, PAINEL_COL + PAINEL_LARG - 1, tituloPainel, A_BARRA);
    QFill(25, 1, 1, 80, ' ', A_BARRA);
    QPrintC(25, 1, 80, COPYLEFT, A_BARRA);
}

/*========================================================================*/
/* Menu principal (antigo telaPrincipal)                                   */
/*========================================================================*/
static const struct {
    const char *texto;
    int atalho;                 /* posicao da letra de atalho no texto */
} botoes[BOT_TOTAL] = {
    { "Select File",  1 },      /* s[e]lect   -> 'e' */
    { "Compress File", 3 },     /* com[p]ress -> 'p' */
    { "Restore File", 0 },      /* [R]estore  -> 'r' */
    { "Exit",         1 }       /* e[x]it     -> 'x' */
};

void telaPrincipal(int sel)
{
    int i, lin;
    char letra[2];

    TBSetAutoRefresh(0);
    desenhaMoldura("Main Menu");

    for (i = 0; i < BOT_TOTAL; i++) {
        lin = 9 + 3 * i;
        QFill(lin, 6, 1, 25, ' ', A_BOTAO);                 /* botao  */
        QFill(lin, 31, 1, 1, ' ', A_SOMBRA);                /* sombra */
        QFill(lin + 1, 7, 1, 25, ' ', A_SOMBRA);
        QPrint(lin, 7, botoes[i].texto, i == sel ? A_BOTAO_SEL : A_BOTAO);
        letra[0] = botoes[i].texto[botoes[i].atalho];
        letra[1] = '\0';
        QPrint(lin, 7 + botoes[i].atalho, letra, A_ATALHO);
        if (i == sel) QPrint(lin, 29, "\x11", A_BOTAO_SEL); /* ◄ */
    }

    /* painel de informacoes vazio */
    QFill(INFO_BARRA, INFO_COL, 1, INFO_LARG, ' ', A_BARRA);
    QFill(INFO_LIN0, INFO_COL, INFO_LINHAS, INFO_LARG, ' ', A_INFO);

    dica("E / P / R / X  or  \x18\x19 + ENTER");
    TBSetAutoRefresh(1);
}

void telaPainelInfo(const char *titulo, const char *linhas[], int n)
{
    char tmp[INFO_LARG * 4 + 1];
    int i;

    TBSetAutoRefresh(0);
    QFill(INFO_BARRA, INFO_COL, 1, INFO_LARG, ' ', A_BARRA);
    if (titulo) QPrintC(INFO_BARRA, INFO_COL, INFO_COL + INFO_LARG - 1, titulo, A_BARRA);
    QFill(INFO_LIN0, INFO_COL, INFO_LINHAS, INFO_LARG, ' ', A_INFO);
    for (i = 0; i < n && i < INFO_LINHAS; i++) {
        cortaTexto(tmp, linhas[i] ? linhas[i] : "", INFO_LARG - 2);
        QPrint(INFO_LIN0 + i, INFO_COL + 1, tmp, A_INFO);
    }
    TBSetAutoRefresh(1);
}

/*========================================================================*/
/* Selecao de arquivo (antigo formArq + listArq)                           */
/*========================================================================*/
typedef struct {
    char *nome;
    int dir;
} Entrada;

static int comparaEntrada(const void *a, const void *b)
{
    const Entrada *x = (const Entrada *)a, *y = (const Entrada *)b;
    if (strcmp(x->nome, "..") == 0) return -1;
    if (strcmp(y->nome, "..") == 0) return 1;
    return strcmp(x->nome, y->nome);
}

static void juntaCaminho(char *dst, size_t n, const char *dir, const char *nome)
{
    size_t l = strlen(dir);
    if (l > 0 && dir[l - 1] == '/') snprintf(dst, n, "%s%s", dir, nome);
    else snprintf(dst, n, "%s/%s", dir, nome);
}

static void liberaEntradas(Entrada *v, int n)
{
    int i;
    for (i = 0; i < n; i++) free(v[i].nome);
    free(v);
}

/* Le o diretorio; retorna a quantidade de entradas ou -1 */
static int carregaDir(const char *dir, Entrada **saida)
{
    DIR *d = opendir(dir);
    struct dirent *e;
    struct stat st;
    char caminho[PATH_MAX];
    Entrada *v = NULL, *nv;
    int n = 0, cap = 0;

    *saida = NULL;
    if (d == NULL) return -1;
    while ((e = readdir(d)) != NULL) {
        if (strcmp(e->d_name, ".") == 0) continue;
        if (strcmp(e->d_name, "..") == 0 && strcmp(dir, "/") == 0) continue;
        if (n == cap) {
            cap = cap ? cap * 2 : 64;
            nv = (Entrada *)realloc(v, sizeof(Entrada) * (size_t)cap);
            if (nv == NULL) break;
            v = nv;
        }
        juntaCaminho(caminho, sizeof caminho, dir, e->d_name);
        v[n].nome = strdup(e->d_name);
        if (v[n].nome == NULL) break;
        v[n].dir = stat(caminho, &st) == 0 && S_ISDIR(st.st_mode);
        n++;
    }
    closedir(d);
    qsort(v, (size_t)n, sizeof(Entrada), comparaEntrada);
    *saida = v;
    return n;
}

#define LST_LIN    PAINEL_LIN0  /* 16 linhas x 3 colunas, como no original */
#define LST_NLIN   16
#define LST_NCOL   3
#define LST_LARGC  24
#define LST_PAG    (LST_NLIN * LST_NCOL)

int telaSelecionaArquivo(const char *titulo, char *dir, size_t tamDir,
                         char *escolhido, size_t tam)
{
    Entrada *v;
    char s[PATH_MAX + 64], nome[LST_LARGC * 4 + 1], num[8] = "", caminho[PATH_MAX];
    char *real;
    int n, sel = 0, k, i, idx, pag, npag, nlen;

    for (;;) {                                  /* um ciclo por diretorio */
        n = carregaDir(dir, &v);
        if (n < 0) {
            telaMensagem(" Error ", "Cannot read the directory", 1);
            return 0;
        }
        sel = 0;
        num[0] = '\0';

        for (;;) {
            if (sel >= n) sel = n - 1;
            if (sel < 0) sel = 0;
            pag = n ? sel / LST_PAG : 0;
            npag = n ? (n + LST_PAG - 1) / LST_PAG : 1;

            TBSetAutoRefresh(0);
            {   /* mostra o final do caminho quando ele nao cabe */
                const char *p = dir;
                int espaco = PAINEL_LARG - 2 - TBStrLen(titulo) - 3;
                if (TBStrLen(dir) > espaco) {
                    while (*p && TBStrLen(p) > espaco - 3) p++;
                    while ((*p & 0xC0) == 0x80) p++;
                    snprintf(s, sizeof s, "%s - ...%s", titulo, p);
                } else {
                    snprintf(s, sizeof s, "%s - %s", titulo, dir);
                }
                desenhaMoldura(s);
            }

            for (i = 0; i < LST_PAG; i++) {
                int row = LST_LIN + i % LST_NLIN;
                int col = PAINEL_COL + (i / LST_NLIN) * (LST_LARGC + 1);
                char rot[LST_LARGC * 4 + 32];
                idx = pag * LST_PAG + i;
                if (idx >= n) break;
                snprintf(s, sizeof s, "%s%s", v[idx].nome, v[idx].dir ? "/" : "");
                nlen = LST_LARGC - (int)snprintf(rot, sizeof rot, "[%d]-[]", idx);
                cortaTexto(nome, s, nlen);
                snprintf(rot, sizeof rot, "[%d]-[%s]", idx, nome);
                QPrint(row, col, rot, idx == sel ? A_LISTA_SEL : A_LISTA);
            }
            if (npag > 1) {
                snprintf(s, sizeof s, "Page %d/%d", pag + 1, npag);
                QPrint(PAINEL_LIN1, PAINEL_COL + PAINEL_LARG - 1 - (int)strlen(s), s, A_LISTA);
            }

            snprintf(s, sizeof s, "Type the file number: %s", num);
            QFill(23, PAINEL_COL, 1, 32, ' ', A_PAINEL);
            QPrint(23, PAINEL_COL, s, A_LISTA);
            QFill(23, PAINEL_COL + (int)strlen(s), 1, 1, ' ', A_LISTA_SEL);   /* cursor */
            dica("\x18\x19\x1B\x1A PgUp PgDn: move   ENTER: select / open dir   ESC: cancel");
            TBSetAutoRefresh(1);

            k = telaTecla();
            if (k >= '0' && k <= '9') {
                nlen = (int)strlen(num);
                if (nlen < 6) { num[nlen] = (char)k; num[nlen + 1] = '\0'; }
                if (atoi(num) < n) sel = atoi(num);
                continue;
            }
            switch (k) {
            case TB_KEY_BACKSPACE: nlen = (int)strlen(num); if (nlen) num[nlen - 1] = '\0'; break;
            case TB_KEY_UP:    sel--; break;
            case TB_KEY_DOWN:  sel++; break;
            case TB_KEY_LEFT:  sel -= LST_NLIN; break;
            case TB_KEY_RIGHT: sel += LST_NLIN; break;
            case TB_KEY_PGUP:  sel -= LST_PAG; break;
            case TB_KEY_PGDN:  sel += LST_PAG; break;
            case TB_KEY_HOME:  sel = 0; break;
            case TB_KEY_END:   sel = n - 1; break;
            case TB_KEY_ESC:
                liberaEntradas(v, n);
                return 0;
            case TB_KEY_ENTER:
                idx = num[0] ? atoi(num) : sel;
                num[0] = '\0';
                if (idx < 0 || idx >= n) break;
                juntaCaminho(caminho, sizeof caminho, dir, v[idx].nome);
                if (v[idx].dir) {               /* abre o diretorio */
                    real = realpath(caminho, NULL);
                    if (real != NULL) {
                        snprintf(dir, tamDir, "%s", real);
                        free(real);
                    }
                    liberaEntradas(v, n);
                    goto proximoDir;
                }
                snprintf(escolhido, tam, "%s", caminho);
                liberaEntradas(v, n);
                return 1;
            default:
                break;
            }
            if (k != TB_KEY_BACKSPACE) num[0] = '\0';
        }
proximoDir:
        ;
    }
}

/*========================================================================*/
/* Arvore (antigo showTree)                                                */
/*========================================================================*/
#define ARV_LIN0  7
#define ARV_COL0  (PAINEL_COL)
#define ARV_COL1  (PAINEL_COL + PAINEL_LARG - 1)

/* Rotulo visivel de um simbolo: espaco = ·, \n = ¶, \t = → */
static void rotuloSimbolo(const No *no, char *dst, int maxCel)
{
    char tmp[TF * 3 + 1];
    int i, j = 0;
    for (i = 0; i < no->len; i++) {
        unsigned char c = no->str[i];
        const char *rep = NULL;
        switch (c) {
        case ' ':  rep = "\xC2\xB7"; break;          /* · */
        case '\n': rep = "\xC2\xB6"; break;          /* ¶ */
        case '\t': rep = "\xE2\x86\x92"; break;      /* → */
        case '\r': rep = "\xE2\x86\x90"; break;      /* ← */
        default:   if (c < 32 || c == 127) rep = "?";
        }
        if (rep) { size_t l = strlen(rep); memcpy(tmp + j, rep, l); j += (int)l; }
        else tmp[j++] = (char)c;
    }
    tmp[j] = '\0';
    cortaTexto(dst, tmp, maxCel);
}

#define ARV_NIVEIS 5           /* niveis desenhados de cada vez */

static void desenhaNo(const No *raiz, int nivel, int x, int dist, int modo, int *omitidos)
{
    char rot[TF * 4 + 8];
    int maxTxt, len, ini, y = ARV_LIN0 + 3 * nivel;

    if (raiz == NULL) return;

    /* espaco entre irmaos: 36, 18, 8 e 4 colunas nos niveis 1 a 4 */
    maxTxt = nivel <= 1 ? 12 : nivel == 2 ? 8 : nivel == 3 ? 6 : 3;
    if (isLeaf(raiz)) {
        rotuloSimbolo(raiz, rot, maxTxt);
    } else {
        char num[32];
        if (modo == 0) snprintf(num, sizeof num, "%.2f", raiz->Fi);
        else snprintf(num, sizeof num, "%llu", (unsigned long long)raiz->freq);
        /* "0.04" -> ".04" no ultimo nivel */
        cortaTexto(rot, (nivel == ARV_NIVEIS - 1 && num[0] == '0' && num[1] == '.') ? num + 1 : num,
                   maxTxt);
    }

    len = TBStrLen(rot);
    ini = x - (len - 1) / 2;
    if (ini < ARV_COL0) ini = ARV_COL0;
    if (ini + len - 1 > ARV_COL1) ini = ARV_COL1 - len + 1;
    QPrint(y, ini, rot, isLeaf(raiz) ? A_FOLHA : A_NO);

    if (isLeaf(raiz)) return;
    if (nivel == ARV_NIVEIS - 1) {           /* ha mais niveis abaixo */
        QPrint(y + 1, x, "+", A_FOLHA);
        *omitidos += huffContaFolhas(raiz);
        return;
    }
    QPrint(y + 1, x - dist / 2, "/",  A_NO);
    QPrint(y + 1, x + dist / 2, "\\", A_NO);
    desenhaNo(raiz->esq, nivel + 1, x - dist, dist / 2, modo, omitidos);
    desenhaNo(raiz->dir, nivel + 1, x + dist, dist / 2, modo, omitidos);
}

void telaArvore(No *raiz, const HuffInfo *info, const char *titulo)
{
    No *pilha[HUFF_MAX_BITS + 1], *atual = raiz;
    char s[256], amostra[80], prefixo[HUFF_MAX_BITS + 1];
    int modo = 0, k, omitidos, topo = 0;

    prefixo[0] = '\0';
    for (;;) {
        TBSetAutoRefresh(0);
        desenhaMoldura(titulo);
        omitidos = 0;
        if (atual == NULL) QPrintC(12, PAINEL_COL, ARV_COL1, "(empty tree)", A_FOLHA);
        else desenhaNo(atual, 0, 40, 18, modo, &omitidos);

        snprintf(s, sizeof s, "Node:[%s%s] Symbols:%u Height:%d Bits:%llu",
                 topo ? "" : "root", prefixo, info->nSimbolos, info->altura,
                 (unsigned long long)info->nBits);
        QPrint(PAINEL_LIN1, PAINEL_COL + 1, s, A_NO);

        snprintf(amostra, sizeof amostra, "%.*s", PAINEL_LARG - 23, info->amostra);
        snprintf(s, sizeof s, "Huffman code:[<%s%s>]", amostra,
                 info->nBits > (uint64_t)strlen(amostra) ? "..." : "");
        QFill(23, PAINEL_COL, 1, PAINEL_LARG, ' ', A_PAINEL);
        QPrint(23, PAINEL_COL, s, A_LISTA);
        dica(modo == 0 ? "\x1B 0-branch  \x1A 1-branch  \x18 up   F: frequencies   ESC: return"
                       : "\x1B 0-branch  \x1A 1-branch  \x18 up   F: Fi            ESC: return");
        TBSetAutoRefresh(1);

        k = telaTecla();
        if (k == 'f' || k == 'F') {
            modo = !modo;
        } else if ((k == TB_KEY_LEFT || k == TB_KEY_RIGHT) && atual && !isLeaf(atual) &&
                   topo < HUFF_MAX_BITS) {
            pilha[topo] = atual;
            prefixo[topo++] = k == TB_KEY_LEFT ? '0' : '1';
            prefixo[topo] = '\0';
            atual = k == TB_KEY_LEFT ? atual->esq : atual->dir;
        } else if (k == TB_KEY_UP) {
            if (topo > 0) { atual = pilha[--topo]; prefixo[topo] = '\0'; }
        } else if (k == TB_KEY_HOME) {
            atual = raiz; topo = 0; prefixo[0] = '\0';
        } else if (k == TB_KEY_ESC || k == TB_KEY_ENTER) {
            break;
        }
    }
}

/*========================================================================*/
/* Janelas auxiliares                                                      */
/*========================================================================*/
void telaMensagem(const char *titulo, const char *msg, int erro)
{
    int lm = TBStrLen(msg), lt = TBStrLen(titulo), w, col;
    w = (lm > lt ? lm : lt) + 6;
    if (w < 30) w = 30;
    if (w > 78) w = 78;
    col = (80 - w) / 2 + 1;
    MakeWindow(10, col, 6, w, erro ? A_ERRO : A_JANELA,
               TB_BORDER_DOUBLE, TB_SHADOW_RIGHT, TB_ZOOM_ON);
    TitleWindow(TB_TITLE_UPPERCENTER, titulo);
    PrtCWindow(2, msg);
    PrtCWindow(4, "< OK >");
    telaTecla();
    RemoveWindow();
}

void telaAguarde(const char *msg)
{
    int w = TBStrLen(msg) + 8, col;
    if (w < 30) w = 30;
    col = (80 - w) / 2 + 1;
    MakeWindow(11, col, 5, w, A_JANELA, TB_BORDER_SINGLE, TB_SHADOW_RIGHT, TB_ZOOM_OFF);
    PrtCWindow(2, msg);
    TBRefresh();
}

void telaFimAguarde(void)
{
    RemoveWindow();
}

int telaEscolha(const char *titulo, const char **itens, int n)
{
    TBMenu m;
    int i, w = TBStrLen(titulo) + 6;
    for (i = 0; i < n; i++)
        if (TBStrLen(itens[i]) + 6 > w) w = TBStrLen(itens[i]) + 6;
    if (w > 76) w = 76;
    memset(&m, 0, sizeof m);
    m.row = 9; m.col = (80 - w) / 2 + 1; m.width = w;
    m.attr = A_JANELA; m.hiattr = FnAttr(TB_BLUE, TB_LIGHTGRAY);
    m.brdrsel = TB_BORDER_DOUBLE; m.shadow = TB_SHADOW_RIGHT; m.zoom = TB_ZOOM_ON;
    m.title = titulo; m.items = itens; m.itemcount = n; m.startpos = 1;
    return MakeMenu(&m);
}
