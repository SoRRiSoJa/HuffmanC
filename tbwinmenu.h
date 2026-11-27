/*
 * tbwinmenu.h - Biblioteca de janelas e menus em modo texto para Linux.
 *
 * Port em C das bibliotecas TBWINDO.INC e TBMENU.INC (Borland Turbo Basic 1.1).
 *
 * Mantem as caracteristicas originais:
 *   - coordenadas comecam em 1 (linha 1..25, coluna 1..80), como no BASIC;
 *   - atributos de cor no formato da memoria de video do PC (FnAttr);
 *   - caracteres de borda/fill em codigos CP437 (CHR$/ASC do DOS);
 *   - pilha de janelas (LI) com salvamento/restauracao da area de tela;
 *   - 5 tipos de borda, sombra esquerda/direita, efeito "zoom";
 *   - titulos em 6 posicoes; menu de barra luminosa (MakeMenu).
 *
 * As rotinas em assembly (QPRINT.BIN, QPRINTC.BIN, QFILL.BIN, QATTR.BIN,
 * QSAVE.BIN, QREST.BIN) foram reimplementadas sobre uma tela virtual que e
 * desenhada no terminal com sequencias ANSI e caracteres UTF-8.
 *
 * Strings aceitas por QPrint/QPrintC/PrtWindow etc. podem ser UTF-8
 * (ex.: "Opção") ou bytes CP437 brutos (ex.: "\xC9\xCD\xBB"); bytes de
 * controle (1..31) aparecem como os glifos do PC (ex.: CHR$(17) = '◄').
 */
#ifndef TBWINMENU_H
#define TBWINMENU_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ------------------------------------------------------------------ */
/* Constantes                                                          */
/* ------------------------------------------------------------------ */
#define TB_SCREEN_ROWS 25
#define TB_SCREEN_COLS 80
#define TB_MAX_WINDOWS 30          /* mw% = 30 no original */

/* Cores do PC (CGA/EGA/VGA) para FnAttr(fore, back) */
enum {
    TB_BLACK, TB_BLUE, TB_GREEN, TB_CYAN, TB_RED, TB_MAGENTA, TB_BROWN,
    TB_LIGHTGRAY, TB_DARKGRAY, TB_LIGHTBLUE, TB_LIGHTGREEN, TB_LIGHTCYAN,
    TB_LIGHTRED, TB_LIGHTMAGENTA, TB_YELLOW, TB_WHITE
};
#define TB_BLINK 16                /* some-se a cor de frente: FnAttr(TB_BLINK+TB_WHITE, ...) */

/* BrdrSel% */
enum {
    TB_BORDER_NONE = 0,            /* 0 ou >5: apenas preenche */
    TB_BORDER_SINGLE = 1,
    TB_BORDER_DOUBLE = 2,
    TB_BORDER_MIXED12 = 3,         /* vertical dupla, horizontal simples */
    TB_BORDER_MIXED21 = 4,         /* vertical simples, horizontal dupla */
    TB_BORDER_DOUBLELEFTARROW = 5  /* dupla com seta no canto superior esquerdo */
};

/* Shadow% */
enum { TB_SHADOW_NONE = 0, TB_SHADOW_LEFT = 1, TB_SHADOW_RIGHT = 2 };

/* Zoom% */
enum { TB_ZOOM_OFF = 0, TB_ZOOM_ON = 1 };

/* dir% de TitleWindow */
enum {
    TB_TITLE_UPPERLEFT = 1, TB_TITLE_UPPERCENTER = 2, TB_TITLE_UPPERRIGHT = 3,
    TB_TITLE_LOWERLEFT = 4, TB_TITLE_LOWERCENTER = 5, TB_TITLE_LOWERRIGHT = 6
};

/* Teclado: teclas normais retornam o codigo do caractere (CP437);
 * teclas estendidas retornam TB_KEY_EXT(scan code), equivalente ao
 * INKEY$ de 2 bytes do DOS (CHR$(0)+CHR$(scan)).
 * Caracteres digitados que NAO existem no CP437 (ex.: a com til, o com til)
 * retornam TB_KEY_UCS(codepoint Unicode). Use TBKeyToUcs() para obter o
 * codepoint de qualquer tecla imprimivel. */
#define TB_KEY_EXT(scan)  (0x100 | (scan))
#define TB_IS_EXT(k)      (((k) & ~0xFF) == 0x100)
#define TB_SCAN(k)        ((k) & 0xFF)

#define TB_KEY_UCS_FLAG   0x200000            /* acima do maior codepoint */
#define TB_KEY_UCS(u)     (TB_KEY_UCS_FLAG | (int)(u))
#define TB_IS_UCS(k)      (((k) & TB_KEY_UCS_FLAG) != 0)
#define TB_UCS(k)         ((uint32_t)((k) & 0x1FFFFF))

#define TB_KEY_BACKSPACE  8
#define TB_KEY_TAB        9
#define TB_KEY_ENTER      13
#define TB_KEY_ESC        27
#define TB_KEY_HOME   TB_KEY_EXT(71)
#define TB_KEY_UP     TB_KEY_EXT(72)
#define TB_KEY_PGUP   TB_KEY_EXT(73)
#define TB_KEY_LEFT   TB_KEY_EXT(75)
#define TB_KEY_RIGHT  TB_KEY_EXT(77)
#define TB_KEY_END    TB_KEY_EXT(79)
#define TB_KEY_DOWN   TB_KEY_EXT(80)
#define TB_KEY_PGDN   TB_KEY_EXT(81)
#define TB_KEY_INS    TB_KEY_EXT(82)
#define TB_KEY_DEL    TB_KEY_EXT(83)
#define TB_KEY_F1     TB_KEY_EXT(59)
#define TB_KEY_F2     TB_KEY_EXT(60)
#define TB_KEY_F3     TB_KEY_EXT(61)
#define TB_KEY_F4     TB_KEY_EXT(62)
#define TB_KEY_F5     TB_KEY_EXT(63)
#define TB_KEY_F6     TB_KEY_EXT(64)
#define TB_KEY_F7     TB_KEY_EXT(65)
#define TB_KEY_F8     TB_KEY_EXT(66)
#define TB_KEY_F9     TB_KEY_EXT(67)
#define TB_KEY_F10    TB_KEY_EXT(68)
#define TB_KEY_F11    TB_KEY_EXT(133)
#define TB_KEY_F12    TB_KEY_EXT(134)
#define TB_KEY_SHIFTTAB TB_KEY_EXT(15)

/* ------------------------------------------------------------------ */
/* Tipos                                                               */
/* ------------------------------------------------------------------ */

/* Uma celula da tela: caractere (Unicode) + atributo de cor do PC. */
typedef struct {
    uint32_t ch;
    uint8_t  attr;
} TBCell;

/* Registro de janela: equivale aos arrays shared do original
 * wrow%(), wrows%(), wcol%(), wcols%(), wattr%(), wbrdr%(), wshdw%()
 * e ao trecho de scrn%() apontado por wptr(). */
typedef struct {
    int row, col, rows, cols;      /* WRow%, WCol%, WRows%, WCols% */
    int attr;                      /* WAttr% */
    int brdr;                      /* WBrdr% */
    int shdw;                      /* WShdw% */
    int srow, scol, srows, scols;  /* area salva (inclui sombra) */
    TBCell *save;                  /* conteudo salvo (scrn%(wptr(LI))) */
} TBWindow;

/* Pilha de janelas: tb_win[1..tb_li]; tb_li = LI do original
 * (0 = nenhuma janela aberta). A janela ativa e tb_win[tb_li]. */
extern TBWindow tb_win[TB_MAX_WINDOWS + 1];
extern int      tb_li;

/* Parametros do menu: equivale aos shared do TBMENU.INC
 * mrow%, mcol%, mwidth%, mattr%, mhiattr%, mbrdrsel%, mshadow%, mzoom%,
 * mtitle$, item$(), itemcount%, startpos%, curntpos%. */
typedef struct {
    int row, col;          /* mrow%, mcol%   */
    int width;             /* mwidth%        */
    int attr;              /* mattr%         */
    int hiattr;            /* mhiattr%       */
    int brdrsel;           /* mbrdrsel%      */
    int shadow;            /* mshadow%       */
    int zoom;              /* mzoom%         */
    const char *title;     /* mtitle$        */
    const char **items;    /* item$() (indice 0 = item 1) */
    int itemcount;         /* itemcount%     */
    int startpos;          /* startpos%      */
    int curntpos;          /* curntpos% (preservado entre chamadas; 0 = ESC) */
} TBMenu;

/* ------------------------------------------------------------------ */
/* Inicializacao / terminal                                            */
/* ------------------------------------------------------------------ */
int  TBInit(void);             /* entra no modo tela cheia; 0 = ok, -1 = erro */
void TBDone(void);             /* restaura o terminal (tambem via atexit)    */
void TBRefresh(void);          /* forca o desenho da tela virtual            */
void TBSetAutoRefresh(int on); /* 1 (padrao): cada chamada atualiza a tela   */
void TBSetZoomDelay(int ms);   /* atraso por quadro do zoom (padrao 12 ms)   */
void TBSetTrueColor(int on);   /* 1 = paleta VGA exata (24 bits), 0 = 16 cores ANSI */
void TBSetBlinkMode(int on);   /* 1 = bit 7 pisca (padrao), 0 = fundo intenso */
void TBCls(int attr);          /* limpa a tela inteira com o atributo        */
void TBDelay(int ms);          /* pausa em milissegundos                     */
int  TBStrLen(const char *s);  /* LEN() em celulas de tela (entende UTF-8)   */

/* ------------------------------------------------------------------ */
/* Rotinas de video (equivalentes aos .BIN em assembly)                */
/* ------------------------------------------------------------------ */
void QPrint (int row, int col, const char *str, int attr);
void QPrintC(int row, int colL, int colR, const char *str, int attr);
void QFill  (int row, int col, int rows, int cols, int ch, int attr); /* ch = codigo CP437 (ASC) */
void QAttr  (int row, int col, int rows, int cols, int attr);
void QSave  (int row, int col, int rows, int cols, TBCell *buf);      /* buf: rows*cols celulas */
void QRest  (int row, int col, int rows, int cols, const TBCell *buf);
void Qbox   (int row, int col, int rows, int cols, int attr, int brdrsel);

/* ------------------------------------------------------------------ */
/* Janelas (TBWINDO.INC)                                               */
/* ------------------------------------------------------------------ */
/* Retorna o novo LI (1..30) ou -1 em caso de erro. */
int  MakeWindow(int row, int col, int rows, int cols,
                int attr, int brdrsel, int shadow, int zoom);
void TitleWindow(int dir, const char *title);
int  RemoveWindow(void);       /* 0 = ok, -1 = "NO WINDOW TO REMOVE" */
void ClearWindow(void);
void PrtWindow(int row, int col, const char *str);
void PrtCWindow(int row, const char *str);
int  FnAttr(int fore, int back);

/* ------------------------------------------------------------------ */
/* Teclado (INSTAT / INKEY$)                                           */
/* ------------------------------------------------------------------ */
int  InStat(void);             /* 1 se ha tecla disponivel (nao bloqueia)   */
int  InKey(char out[3]);       /* como INKEY$: retorna 0, 1 ou 2 bytes      */
                               /* (TB_KEY_UCS: UTF-8 de 2 bytes, ou '?')    */
int  GetKey(void);             /* espera uma tecla; ver TB_KEY_*            */
/* Codepoint Unicode de uma tecla imprimivel (CP437 32..255 ou TB_KEY_UCS);
 * 0 para teclas de controle e estendidas. */
uint32_t TBKeyToUcs(int k);

/* ------------------------------------------------------------------ */
/* Menu (TBMENU.INC)                                                   */
/* ------------------------------------------------------------------ */
/* Mostra o menu e retorna o item escolhido (1..itemcount) ou 0 se ESC.
 * O resultado tambem fica em m->curntpos. */
int  MakeMenu(TBMenu *m);

#ifdef __cplusplus
}
#endif

#endif /* TBWINMENU_H */
