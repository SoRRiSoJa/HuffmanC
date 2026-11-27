/*
 * File:   main.c
 * Author: joao
 *
 * Large Shit Maker Huffman File Compressor - versao 3.0
 * Programa principal: menu e consolidacao dos demais modulos.
 * Independente de ncurses (telas em Telas.c, sobre a tbwinmenu).
 *
 * Teclas do menu (como no original): e = Select File, p = Compress File,
 * r = Restore File, x = Exit. Tambem: setas + ENTER.
 *
 * Created on 9 de Maio de 2016, 15:21
 */
#define _DEFAULT_SOURCE         /* realpath */

#include "Huffman.h"
#include "NodeList.h"
#include "HuffmanUtil.h"
#include "Telas.h"
#include "tbwinmenu.h"

#include <ctype.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

/* Estado do programa */
enum { PAINEL_VAZIO, PAINEL_ARQUIVO, PAINEL_COMPACTADO, PAINEL_RESTAURADO };

static char dirAtual[PATH_MAX];
static char nomeArq[PATH_MAX];          /* arquivo selecionado            */
static char nomePac[PATH_MAX + 8];      /* .PAC gerado / restaurado       */
static char nomeTab[PATH_MAX + 8];      /* tabela legivel                 */
static char nomeRest[PATH_MAX + 16];    /* arquivo restaurado             */
static int  painel = PAINEL_VAZIO;
static HuffInfo info;

static const char *base(const char *caminho)
{
    const char *b = strrchr(caminho, '/');
    return b ? b + 1 : caminho;
}

/* Nome do arquivo (sem diretorio) cortado para caber no painel */
static const char *curto(const char *caminho, int slot)
{
    static char buf[4][30 * 4 + 1];
    cortaTexto(buf[slot & 3], base(caminho), 30);
    return buf[slot & 3];
}

/*----------------------------------------------------------------------------*/
/* Monta o texto do painel de informacoes (antigo infoFile)                  */
static void mostraPainel(void)
{
    static char l[INFO_LINHAS][512];
    const char *linhas[INFO_LINHAS];
    char t1[32], t2[32];
    long long tam;
    int n = 0, i;
    double taxa;

    for (i = 0; i < INFO_LINHAS; i++) linhas[i] = l[i];

    switch (painel) {
    case PAINEL_ARQUIVO:
    case PAINEL_COMPACTADO:
        tam = getFileLenth(nomeArq);
        formataTamanho(tam < 0 ? 0 : (uint64_t)tam, t1, sizeof t1);
        snprintf(l[n++], sizeof l[0], "File:[%s]", curto(nomeArq, 0));
        snprintf(l[n++], sizeof l[0], "File Size:[%s]", t1);
        if (painel == PAINEL_COMPACTADO) {
            formataTamanho(info.tamCompactado, t2, sizeof t2);
            taxa = info.tamOriginal
                 ? 100.0 * (1.0 - (double)info.tamCompactado / (double)info.tamOriginal) : 0.0;
            n++;
            snprintf(l[n++], sizeof l[0], "Compress File:[%s]", curto(nomePac, 1));
            snprintf(l[n++], sizeof l[0], "Compress File Size:[%s]", t2);
            snprintf(l[n++], sizeof l[0], "Compress Rate:[%.1f%%]", taxa);
            snprintf(l[n++], sizeof l[0], "Symbols:[%u] Words:[%llu]",
                     info.nSimbolos, (unsigned long long)info.nTokens);
            snprintf(l[n++], sizeof l[0], "Huffman Bits:[%llu]", (unsigned long long)info.nBits);
            snprintf(l[n++], sizeof l[0], "Stored in:[%u] x 4 bytes", info.nWords);
            snprintf(l[n++], sizeof l[0], "Table:[%s]", curto(nomeTab, 2));
        }
        telaPainelInfo(painel == PAINEL_COMPACTADO ? "Compressed" : "Selected File", linhas, n);
        break;

    case PAINEL_RESTAURADO:
        formataTamanho(info.tamCompactado, t1, sizeof t1);
        formataTamanho(info.tamRestaurado, t2, sizeof t2);
        snprintf(l[n++], sizeof l[0], "Compress File:[%s]", curto(nomePac, 1));
        snprintf(l[n++], sizeof l[0], "Compress File Size:[%s]", t1);
        n++;
        snprintf(l[n++], sizeof l[0], "Restored File:[%s]", curto(nomeRest, 3));
        snprintf(l[n++], sizeof l[0], "Restored Size:[%s]", t2);
        snprintf(l[n++], sizeof l[0], "CRC-32:[%08X] %s", info.crc,
                 info.crcOk ? "OK" : "FAILED");
        snprintf(l[n++], sizeof l[0], "Symbols:[%u] Bits:[%llu]",
                 info.nSimbolos, (unsigned long long)info.nBits);
        telaPainelInfo("Restored", linhas, n);
        break;

    default:
        break;
    }
}

/*----------------------------------------------------------------------------*/
static void selecionar(void)
{
    char escolhido[PATH_MAX];
    if (telaSelecionaArquivo("Select File", dirAtual, sizeof dirAtual,
                             escolhido, sizeof escolhido)) {
        snprintf(nomeArq, sizeof nomeArq, "%s", escolhido);
        painel = PAINEL_ARQUIVO;
    }
}

/*----------------------------------------------------------------------------*/
static void compactar(void)
{
    char msg[PATH_MAX + 64];
    int erro;

    if (painel != PAINEL_ARQUIVO && painel != PAINEL_COMPACTADO) {
        telaMensagem(" Compress File ", "Select a file first (press E)", 1);
        return;
    }
    snprintf(nomePac, sizeof nomePac, "%s%s", nomeArq, HUFF_EXT_PAC);
    snprintf(nomeTab, sizeof nomeTab, "%s%s", nomeArq, HUFF_EXT_TAB);

    snprintf(msg, sizeof msg, "Compressing %s ...", base(nomeArq));
    telaAguarde(msg);
    erro = compactarArquivo(nomeArq, nomePac, nomeTab, &info, NULL);
    telaFimAguarde();

    if (erro != HUFF_OK) {
        telaMensagem(" Compress File ", huffMsgErro(erro), 1);
        painel = PAINEL_ARQUIVO;
        return;
    }
    painel = PAINEL_COMPACTADO;
}

/*----------------------------------------------------------------------------*/
static void restaurar(void)
{
    static const char *opcoes[3];
    char escolhido[PATH_MAX], original[PATH_MAX], op1[96], op2[96], msg[PATH_MAX + 64];
    No *arvore = NULL;
    int erro, temExt, r;

    if (!telaSelecionaArquivo("Restore File", dirAtual, sizeof dirAtual,
                              escolhido, sizeof escolhido))
        return;
    if (!isArquivoPac(escolhido)) {
        telaMensagem(" Restore File ", huffMsgErro(HUFF_ERR_FORMATO), 1);
        return;
    }

    /* nome do arquivo restaurado: o original sem .PAC */
    temExt = recuperaNome(escolhido, original, sizeof original);
    if (temExt) snprintf(nomeRest, sizeof nomeRest, "%s", original);
    else snprintf(nomeRest, sizeof nomeRest, "%s.restored", original);

    if (getFileLenth(nomeRest) >= 0) {           /* ja existe: pergunta */
        char curto[60];
        cortaTexto(curto, base(nomeRest), 40);
        snprintf(op1, sizeof op1, "Overwrite %s", curto);
        snprintf(op2, sizeof op2, "Save as %s.restored", curto);
        opcoes[0] = op1; opcoes[1] = op2; opcoes[2] = "Cancel";
        r = telaEscolha(" File already exists ", opcoes, 3);
        if (r == 0 || r == 3) return;
        if (r == 2) {
            size_t l = strlen(nomeRest);
            if (l + 10 < sizeof nomeRest) strcat(nomeRest, ".restored");
        }
    }

    snprintf(nomePac, sizeof nomePac, "%s", escolhido);
    snprintf(msg, sizeof msg, "Restoring %s ...", base(escolhido));
    telaAguarde(msg);
    erro = descompactarArquivo(escolhido, nomeRest, &info, &arvore);
    telaFimAguarde();

    if (erro == HUFF_OK || erro == HUFF_ERR_CORROMPIDO) {
        snprintf(msg, sizeof msg, "Huffman Tree - %s", base(escolhido));
        if (arvore != NULL || erro == HUFF_OK) telaArvore(arvore, &info, msg);
        painel = PAINEL_RESTAURADO;
    }
    killHuffman(&arvore);
    if (erro != HUFF_OK) telaMensagem(" Restore File ", huffMsgErro(erro), 1);
}

/*----------------------------------------------------------------------------*/
static void menuPrincipal(void)
{
    int sel = BOT_SELECT, k, acao;

    for (;;) {
        telaPrincipal(sel);
        mostraPainel();
        k = telaTecla();
        acao = -1;
        if (k < 128 && k > 0) k = tolower(k);
        switch (k) {
        case 'e': acao = BOT_SELECT;   break;
        case 'p': acao = BOT_COMPRESS; break;
        case 'r': acao = BOT_RESTORE;  break;
        case 'x': case TB_KEY_ESC: acao = BOT_EXIT; break;
        case TB_KEY_UP:   sel = (sel + BOT_TOTAL - 1) % BOT_TOTAL; break;
        case TB_KEY_DOWN: case TB_KEY_TAB: sel = (sel + 1) % BOT_TOTAL; break;
        case TB_KEY_ENTER: acao = sel; break;
        default: break;
        }
        if (acao < 0) continue;
        sel = acao;
        switch (acao) {
        case BOT_SELECT:   selecionar(); break;
        case BOT_COMPRESS: compactar();  break;
        case BOT_RESTORE:  restaurar();  break;
        case BOT_EXIT:     return;
        }
    }
}

/*----------------------------------------------------------------------------*/
int main(void)
{
    char *real = realpath(".", NULL);
    snprintf(dirAtual, sizeof dirAtual, "%s", real ? real : ".");
    free(real);

    if (telaInicia() != 0) return 1;
    menuPrincipal();
    telaFinaliza();
    return 0;
}
