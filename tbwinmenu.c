/*
 * tbwinmenu.c - Implementacao da biblioteca de janelas e menus
 * (port de TBWINDO.INC + TBMENU.INC do Turbo Basic 1.1 para Linux).
 */
#define _DEFAULT_SOURCE
#define _XOPEN_SOURCE 700

#include "tbwinmenu.h"

#include <errno.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

#define ROWS TB_SCREEN_ROWS
#define COLS TB_SCREEN_COLS

/* ================================================================== */
/* Estado global                                                       */
/* ================================================================== */
TBWindow tb_win[TB_MAX_WINDOWS + 1];
int      tb_li = 0;

static TBCell scr[ROWS][COLS];     /* "memoria de video" virtual  */
static TBCell shown[ROWS][COLS];   /* o que esta no terminal     */

static int initialized  = 0;
static int autorefresh  = 1;
static int batch        = 0;       /* >0: adia atualizacao da tela */
static int zoomdelay    = 12;
static int truecolor    = -1;      /* -1 = detectar */
static int blinkmode    = 1;

static volatile sig_atomic_t resized   = 0;
static int                   need_full = 1;

static struct termios orig_tio;
static int raw_on = 0;
static int term_rows = ROWS, term_cols = COLS;
static int off_r = 0, off_c = 0;   /* centraliza 80x25 em terminais maiores */

/* ================================================================== */
/* Tabela CP437 -> Unicode                                             */
/* ================================================================== */
static const uint16_t cp437_low[32] = {
    0x0020, 0x263A, 0x263B, 0x2665, 0x2666, 0x2663, 0x2660, 0x2022,
    0x25D8, 0x25CB, 0x25D9, 0x2642, 0x2640, 0x266A, 0x266B, 0x263C,
    0x25BA, 0x25C4, 0x2195, 0x203C, 0x00B6, 0x00A7, 0x25AC, 0x21A8,
    0x2191, 0x2193, 0x2192, 0x2190, 0x221F, 0x2194, 0x25B2, 0x25BC
};

static const uint16_t cp437_high[128] = {
    0x00C7, 0x00FC, 0x00E9, 0x00E2, 0x00E4, 0x00E0, 0x00E5, 0x00E7,
    0x00EA, 0x00EB, 0x00E8, 0x00EF, 0x00EE, 0x00EC, 0x00C4, 0x00C5,
    0x00C9, 0x00E6, 0x00C6, 0x00F4, 0x00F6, 0x00F2, 0x00FB, 0x00F9,
    0x00FF, 0x00D6, 0x00DC, 0x00A2, 0x00A3, 0x00A5, 0x20A7, 0x0192,
    0x00E1, 0x00ED, 0x00F3, 0x00FA, 0x00F1, 0x00D1, 0x00AA, 0x00BA,
    0x00BF, 0x2310, 0x00AC, 0x00BD, 0x00BC, 0x00A1, 0x00AB, 0x00BB,
    0x2591, 0x2592, 0x2593, 0x2502, 0x2524, 0x2561, 0x2562, 0x2556,
    0x2555, 0x2563, 0x2551, 0x2557, 0x255D, 0x255C, 0x255B, 0x2510,
    0x2514, 0x2534, 0x252C, 0x251C, 0x2500, 0x253C, 0x255E, 0x255F,
    0x255A, 0x2554, 0x2569, 0x2566, 0x2560, 0x2550, 0x256C, 0x2567,
    0x2568, 0x2564, 0x2565, 0x2559, 0x2558, 0x2552, 0x2553, 0x256B,
    0x256A, 0x2518, 0x250C, 0x2588, 0x2584, 0x258C, 0x2590, 0x2580,
    0x03B1, 0x00DF, 0x0393, 0x03C0, 0x03A3, 0x03C3, 0x00B5, 0x03C4,
    0x03A6, 0x0398, 0x03A9, 0x03B4, 0x221E, 0x03C6, 0x03B5, 0x2229,
    0x2261, 0x00B1, 0x2265, 0x2264, 0x2320, 0x2321, 0x00F7, 0x2248,
    0x00B0, 0x2219, 0x00B7, 0x221A, 0x207F, 0x00B2, 0x25A0, 0x00A0
};

static uint32_t cp437_to_ucs(unsigned c)
{
    c &= 0xFF;
    if (c < 32)   return cp437_low[c];
    if (c < 127)  return c;
    if (c == 127) return 0x2302;
    return cp437_high[c - 128];
}

static int ucs_to_cp437(uint32_t u)
{
    unsigned i;
    if (u >= 32 && u < 127) return (int)u;
    for (i = 1; i < 32; i++)  if (cp437_low[i] == u)  return (int)i;
    if (u == 0x2302) return 127;
    for (i = 0; i < 128; i++) if (cp437_high[i] == u) return (int)(i + 128);
    return -1;
}

/* Le a proxima celula de uma string: UTF-8 valido vira o codepoint;
 * bytes soltos (invalidos em UTF-8) e controles sao tratados como CP437. */
static int next_cell(const unsigned char **pp, uint32_t *cp)
{
    const unsigned char *p = *pp;
    unsigned c = p[0];
    int n = -1, i;
    uint32_t v = 0;

    if (c == 0) return 0;
    if (c < 0x80) { *cp = cp437_to_ucs(c); *pp = p + 1; return 1; }

    if      ((c & 0xE0) == 0xC0) { n = 1; v = c & 0x1F; }
    else if ((c & 0xF0) == 0xE0) { n = 2; v = c & 0x0F; }
    else if ((c & 0xF8) == 0xF0) { n = 3; v = c & 0x07; }

    if (n > 0) {
        for (i = 1; i <= n; i++) {
            if ((p[i] & 0xC0) != 0x80) break;
            v = (v << 6) | (p[i] & 0x3F);
        }
        if (i > n && v >= 0x80) { *cp = v; *pp = p + n + 1; return 1; }
    }
    *cp = cp437_to_ucs(c);
    *pp = p + 1;
    return 1;
}

int TBStrLen(const char *s)
{
    const unsigned char *p = (const unsigned char *)(s ? s : "");
    uint32_t cp;
    int n = 0;
    while (next_cell(&p, &cp)) n++;
    return n;
}

/* ================================================================== */
/* Buffer de saida                                                     */
/* ================================================================== */
static char  *ob = NULL;
static size_t oblen = 0, obcap = 0;

static void ob_putn(const char *s, size_t n)
{
    if (oblen + n > obcap) {
        size_t nc = obcap ? obcap * 2 : 16384;
        char *nb;
        while (nc < oblen + n) nc *= 2;
        nb = realloc(ob, nc);
        if (!nb) return;
        ob = nb; obcap = nc;
    }
    memcpy(ob + oblen, s, n);
    oblen += n;
}

static void ob_puts(const char *s) { ob_putn(s, strlen(s)); }

static void write_all(const char *s, size_t n)
{
    while (n > 0) {
        ssize_t w = write(STDOUT_FILENO, s, n);
        if (w < 0) { if (errno == EINTR) continue; return; }
        s += w; n -= (size_t)w;
    }
}

static void ob_flush(void)
{
    write_all(ob, oblen);
    oblen = 0;
}

static void ob_utf8(uint32_t u)
{
    char b[4];
    if (u == 0 || u == 0xA0) u = ' ';
    if (u < 0x80)       { b[0] = (char)u; ob_putn(b, 1); }
    else if (u < 0x800) { b[0] = (char)(0xC0 | (u >> 6));
                          b[1] = (char)(0x80 | (u & 0x3F)); ob_putn(b, 2); }
    else if (u < 0x10000) { b[0] = (char)(0xE0 | (u >> 12));
                            b[1] = (char)(0x80 | ((u >> 6) & 0x3F));
                            b[2] = (char)(0x80 | (u & 0x3F)); ob_putn(b, 3); }
    else { b[0] = (char)(0xF0 | (u >> 18));
           b[1] = (char)(0x80 | ((u >> 12) & 0x3F));
           b[2] = (char)(0x80 | ((u >> 6) & 0x3F));
           b[3] = (char)(0x80 | (u & 0x3F)); ob_putn(b, 4); }
}

/* ================================================================== */
/* Cores                                                               */
/* ================================================================== */
static const int ansi_map[8] = { 0, 4, 2, 6, 1, 5, 3, 7 };
static const unsigned char vga_pal[16][3] = {
    {0x00,0x00,0x00}, {0x00,0x00,0xAA}, {0x00,0xAA,0x00}, {0x00,0xAA,0xAA},
    {0xAA,0x00,0x00}, {0xAA,0x00,0xAA}, {0xAA,0x55,0x00}, {0xAA,0xAA,0xAA},
    {0x55,0x55,0x55}, {0x55,0x55,0xFF}, {0x55,0xFF,0x55}, {0x55,0xFF,0xFF},
    {0xFF,0x55,0x55}, {0xFF,0x55,0xFF}, {0xFF,0xFF,0x55}, {0xFF,0xFF,0xFF}
};

static void ob_sgr(int attr)
{
    char s[80];
    int fg = attr & 15, bg = (attr >> 4) & 7, blink = 0;

    if (attr & 128) { if (blinkmode) blink = 1; else bg |= 8; }

    if (truecolor) {
        snprintf(s, sizeof s, "\x1b[0;%s38;2;%d;%d;%d;48;2;%d;%d;%dm",
                 blink ? "5;" : "",
                 vga_pal[fg][0], vga_pal[fg][1], vga_pal[fg][2],
                 vga_pal[bg][0], vga_pal[bg][1], vga_pal[bg][2]);
    } else {
        snprintf(s, sizeof s, "\x1b[0;%s%d;%dm",
                 blink ? "5;" : "",
                 fg < 8 ? 30 + ansi_map[fg] : 90 + ansi_map[fg & 7],
                 bg < 8 ? 40 + ansi_map[bg] : 100 + ansi_map[bg & 7]);
    }
    ob_puts(s);
}

int FnAttr(int fore, int back)
{
    int temp = (back * 16) + fore;
    if (fore > 15) temp += 112;    /* fore+16 => bit de piscar (128) */
    return temp;
}

/* ================================================================== */
/* Terminal                                                            */
/* ================================================================== */
static const char seq_enter[] = "\x1b[?1049h\x1b[?25l\x1b[?7l\x1b[0m\x1b[2J";
static const char seq_leave[] = "\x1b[0m\x1b[?7h\x1b[?25h\x1b[?1049l";

static void update_size(void)
{
    struct winsize ws;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_row > 0 && ws.ws_col > 0) {
        term_rows = ws.ws_row;
        term_cols = ws.ws_col;
    }
    off_r = term_rows > ROWS ? (term_rows - ROWS) / 2 : 0;
    off_c = term_cols > COLS ? (term_cols - COLS) / 2 : 0;
}

static void on_winch(int sig) { (void)sig; resized = 1; }

static void on_fatal(int sig)
{
    if (raw_on) {
        ssize_t r = write(STDOUT_FILENO, seq_leave, sizeof seq_leave - 1);
        (void)r;
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_tio);
        raw_on = 0;
    }
    signal(sig, SIG_DFL);
    raise(sig);
}

int TBInit(void)
{
    struct termios t;
    struct sigaction sa;
    static int atexit_done = 0;
    int r, c;

    if (initialized) return 0;
    if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO)) {
        fprintf(stderr, "tbwinmenu: e necessario um terminal (tty).\n");
        return -1;
    }
    if (tcgetattr(STDIN_FILENO, &orig_tio) < 0) return -1;

    t = orig_tio;
    t.c_iflag &= ~(tcflag_t)(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
    t.c_oflag &= ~(tcflag_t)(OPOST);
    t.c_cflag |= CS8;
    t.c_lflag &= ~(tcflag_t)(ECHO | ICANON | IEXTEN);   /* ISIG mantido: Ctrl+C encerra */
    t.c_cc[VMIN]  = 1;
    t.c_cc[VTIME] = 0;
    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &t) < 0) return -1;
    raw_on = 1;

    memset(&sa, 0, sizeof sa);
    sa.sa_handler = on_winch;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGWINCH, &sa, NULL);
    sa.sa_handler = on_fatal;
    sigaction(SIGINT,  &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
    sigaction(SIGHUP,  &sa, NULL);
    sigaction(SIGQUIT, &sa, NULL);

    if (!atexit_done) { atexit(TBDone); atexit_done = 1; }

    if (truecolor < 0) {
        const char *ct = getenv("COLORTERM");
        truecolor = (ct && (strstr(ct, "truecolor") || strstr(ct, "24bit"))) ? 1 : 0;
    }

    write_all(seq_enter, sizeof seq_enter - 1);

    for (r = 0; r < ROWS; r++)
        for (c = 0; c < COLS; c++) { scr[r][c].ch = ' '; scr[r][c].attr = 7; }
    tb_li = 0;
    batch = 0;
    need_full = 1;
    update_size();
    initialized = 1;
    TBRefresh();
    return 0;
}

void TBDone(void)
{
    if (!initialized) return;
    while (tb_li > 0) { free(tb_win[tb_li].save); tb_win[tb_li].save = NULL; tb_li--; }
    write_all(seq_leave, sizeof seq_leave - 1);
    if (raw_on) { tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_tio); raw_on = 0; }
    free(ob); ob = NULL; oblen = obcap = 0;
    initialized = 0;
}

void TBRefresh(void)
{
    int r, c, lastattr = -1, cur_r = -1, cur_c = -1;
    char mv[32];

    if (!initialized) return;
    if (resized) { resized = 0; update_size(); need_full = 1; }

    if (need_full) {
        ob_puts("\x1b[0m\x1b[2J");
        for (r = 0; r < ROWS; r++)
            for (c = 0; c < COLS; c++) { shown[r][c].ch = 0xFFFFFFFFu; shown[r][c].attr = 0; }
        need_full = 0;
    }

    for (r = 0; r < ROWS && r + off_r < term_rows; r++) {
        for (c = 0; c < COLS && c + off_c < term_cols; c++) {
            TBCell *s = &scr[r][c], *d = &shown[r][c];
            if (s->ch == d->ch && s->attr == d->attr) continue;
            if (r != cur_r || c != cur_c) {
                snprintf(mv, sizeof mv, "\x1b[%d;%dH", r + off_r + 1, c + off_c + 1);
                ob_puts(mv);
            }
            if (s->attr != lastattr) { ob_sgr(s->attr); lastattr = s->attr; }
            ob_utf8(s->ch);
            *d = *s;
            cur_r = r;
            /* glifos nao-ASCII podem ter largura ambigua: reposiciona */
            cur_c = (s->ch < 0x80) ? c + 1 : -1;
        }
    }
    if (oblen) ob_flush();
}

static void maybe_refresh(void)
{
    if (autorefresh && batch == 0) TBRefresh();
}

void TBSetAutoRefresh(int on) { autorefresh = on ? 1 : 0; if (on) TBRefresh(); }
void TBSetZoomDelay(int ms)   { zoomdelay = ms < 0 ? 0 : ms; }
void TBSetTrueColor(int on)   { truecolor = on ? 1 : 0; need_full = 1; maybe_refresh(); }
void TBSetBlinkMode(int on)   { blinkmode = on ? 1 : 0; need_full = 1; maybe_refresh(); }

void TBDelay(int ms)
{
    struct timespec ts;
    if (ms <= 0) return;
    ts.tv_sec = ms / 1000;
    ts.tv_nsec = (long)(ms % 1000) * 1000000L;
    while (nanosleep(&ts, &ts) < 0 && errno == EINTR) { }
}

/* ================================================================== */
/* Primitivas de video (QPRINT, QPRINTC, QFILL, QATTR, QSAVE, QREST)   */
/* ================================================================== */
static void put(int row, int col, uint32_t ch, int attr)
{
    if (row < 1 || row > ROWS || col < 1 || col > COLS) return;
    scr[row - 1][col - 1].ch = ch;
    scr[row - 1][col - 1].attr = (uint8_t)attr;
}

static uint32_t fill_char(int ch)
{
    return (ch >= 0 && ch < 256) ? cp437_to_ucs((unsigned)ch) : (uint32_t)ch;
}

void QPrint(int row, int col, const char *str, int attr)
{
    const unsigned char *p = (const unsigned char *)(str ? str : "");
    uint32_t cp;
    while (next_cell(&p, &cp)) put(row, col++, cp, attr);
    maybe_refresh();
}

void QPrintC(int row, int colL, int colR, const char *str, int attr)
{
    int len = TBStrLen(str);
    int start = colL + ((colR - colL + 1) - len) / 2;
    if (start < colL) start = colL;
    QPrint(row, start, str, attr);
}

void QFill(int row, int col, int rows, int cols, int ch, int attr)
{
    uint32_t u = fill_char(ch);
    int r, c;
    for (r = 0; r < rows; r++)
        for (c = 0; c < cols; c++) put(row + r, col + c, u, attr);
    maybe_refresh();
}

void QAttr(int row, int col, int rows, int cols, int attr)
{
    int r, c;
    for (r = row; r < row + rows; r++)
        for (c = col; c < col + cols; c++)
            if (r >= 1 && r <= ROWS && c >= 1 && c <= COLS)
                scr[r - 1][c - 1].attr = (uint8_t)attr;
    maybe_refresh();
}

void QSave(int row, int col, int rows, int cols, TBCell *buf)
{
    int r, c;
    if (!buf) return;
    for (r = 0; r < rows; r++)
        for (c = 0; c < cols; c++) {
            int y = row + r, x = col + c;
            TBCell *d = &buf[r * cols + c];
            if (y >= 1 && y <= ROWS && x >= 1 && x <= COLS) *d = scr[y - 1][x - 1];
            else { d->ch = ' '; d->attr = 7; }
        }
}

void QRest(int row, int col, int rows, int cols, const TBCell *buf)
{
    int r, c;
    if (!buf) return;
    for (r = 0; r < rows; r++)
        for (c = 0; c < cols; c++) {
            int y = row + r, x = col + c;
            if (y >= 1 && y <= ROWS && x >= 1 && x <= COLS)
                scr[y - 1][x - 1] = buf[r * cols + c];
        }
    maybe_refresh();
}

/* ================================================================== */
/* Qbox                                                                */
/* ================================================================== */
/* tl, th, tr, lv, rv, bl, bh, br  (codigos CP437, como no original) */
static const unsigned char borders[5][8] = {
    { 218, 196, 191, 179, 179, 192, 196, 217 },   /* Single          */
    { 201, 205, 187, 186, 186, 200, 205, 188 },   /* Double          */
    { 214, 196, 183, 186, 186, 211, 196, 189 },   /* Mixed12         */
    { 213, 205, 184, 179, 179, 212, 205, 190 },   /* Mixed21         */
    {  17, 205, 187, 186, 186, 200, 205, 188 }    /* DoubleLeftArrow */
};

void Qbox(int row, int col, int rows, int cols, int attr, int brdrsel)
{
    if (rows > 2 && cols > 2) {
        batch++;
        if (brdrsel > 0 && brdrsel < 6) {
            const unsigned char *b = borders[brdrsel - 1];
            put  (row,            col,            cp437_to_ucs(b[0]), attr);
            QFill(row,            col + 1,        1,        cols - 2, b[1], attr);
            put  (row,            col + cols - 1, cp437_to_ucs(b[2]), attr);
            QFill(row + 1,        col,            rows - 2, 1,        b[3], attr);
            QFill(row + 1,        col + cols - 1, rows - 2, 1,        b[4], attr);
            put  (row + rows - 1, col,            cp437_to_ucs(b[5]), attr);
            QFill(row + rows - 1, col + 1,        1,        cols - 2, b[6], attr);
            put  (row + rows - 1, col + cols - 1, cp437_to_ucs(b[7]), attr);
            QFill(row + 1,        col + 1,        rows - 2, cols - 2, ' ', attr);
        } else {
            QFill(row, col, rows, cols, ' ', attr);
        }
        batch--;
        maybe_refresh();
    }
}

/* ================================================================== */
/* Janelas                                                             */
/* ================================================================== */
int MakeWindow(int Row, int Col, int Rows, int Cols,
               int Attr, int BrdrSel, int Shadow, int Zoom)
{
    int r1, r2, c1, c2, colratio;
    TBWindow *w;
    TBCell *buf;

    if (tb_li >= TB_MAX_WINDOWS || Rows < 1 || Cols < 1) return -1;

    switch (Shadow) {
    case TB_SHADOW_LEFT:  c1 = Col - 2; c2 = Cols + 2; r2 = Rows + 1; break;
    case TB_SHADOW_RIGHT: c1 = Col;     c2 = Cols + 2; r2 = Rows + 1; break;
    default:              c1 = Col;     c2 = Cols;     r2 = Rows;     break;
    }

    buf = malloc(sizeof(TBCell) * (size_t)r2 * (size_t)c2);
    if (!buf) return -1;

    batch++;
    tb_li++;
    w = &tb_win[tb_li];
    w->row = Row;  w->col = Col;  w->rows = Rows;  w->cols = Cols;
    w->attr = Attr; w->brdr = BrdrSel; w->shdw = Shadow;
    w->srow = Row; w->scol = c1;  w->srows = r2;   w->scols = c2;
    w->save = buf;
    QSave(Row, c1, r2, c2, buf);

    if (Zoom == TB_ZOOM_ON) {
        r1 = Row + (Rows / 2);
        r2 = Row + Rows - (Rows / 2);
        c1 = Col + (Cols / 2);
        c2 = Col + Cols - (Cols / 2);
        colratio = (Cols / Rows) + 1;
        if (colratio > 4) colratio = 4;
        do {
            if (r1 > Row)          r1 = r1 - 1;
            if (r2 < (Row + Rows)) r2 = r2 + 1;
            if (c1 > Col)          c1 = c1 - colratio;
            if (c1 < Col)          c1 = Col;
            if (c2 < (Col + Cols)) c2 = c2 + colratio;
            if (c2 > (Col + Cols)) c2 = Col + Cols;
            Qbox(r1, c1, r2 - r1, c2 - c1, Attr, BrdrSel);
            if (autorefresh) { TBRefresh(); TBDelay(zoomdelay); }
        } while (!(c1 == Col && c2 == Col + Cols && r1 == Row && r2 == Row + Rows));
    } else {
        Qbox(Row, Col, Rows, Cols, Attr, BrdrSel);
    }

    switch (Shadow) {
    case TB_SHADOW_LEFT:
        QFill(Row + 1,    Col - 2,    Rows - 1, 2,    ' ', 0);
        QFill(Row + Rows, Col - 2,    1,        Cols, ' ', 0);
        break;
    case TB_SHADOW_RIGHT:
        QFill(Row + 1,    Col + Cols, Rows - 1, 2,    ' ', 0);
        QFill(Row + Rows, Col + 2,    1,        Cols, ' ', 0);
        break;
    default:
        break;
    }
    batch--;
    maybe_refresh();
    return tb_li;
}

void TitleWindow(int dir, const char *title)
{
    TBWindow *w;
    int len;
    if (tb_li == 0) return;
    w = &tb_win[tb_li];
    len = TBStrLen(title);
    switch (dir) {
    case TB_TITLE_UPPERLEFT:
        QPrint(w->row, w->col + 2, title, w->attr); break;
    case TB_TITLE_UPPERCENTER:
        QPrintC(w->row, w->col, w->col + w->cols - 1, title, w->attr); break;
    case TB_TITLE_UPPERRIGHT:
        QPrint(w->row, w->col + w->cols - len - 2, title, w->attr); break;
    case TB_TITLE_LOWERLEFT:
        QPrint(w->row + w->rows - 1, w->col + 2, title, w->attr); break;
    case TB_TITLE_LOWERCENTER:
        QPrintC(w->row + w->rows - 1, w->col, w->col + w->cols - 1, title, w->attr); break;
    case TB_TITLE_LOWERRIGHT:
        QPrint(w->row + w->rows - 1, w->col + w->cols - len - 2, title, w->attr); break;
    default:
        break;
    }
}

int RemoveWindow(void)
{
    TBWindow *w;
    if (tb_li == 0) {
        QPrint(ROWS, 1, "NO WINDOW TO REMOVE", 7);
        return -1;
    }
    w = &tb_win[tb_li];
    QRest(w->srow, w->scol, w->srows, w->scols, w->save);
    free(w->save);
    w->save = NULL;
    tb_li--;
    return 0;
}

void ClearWindow(void)
{
    TBWindow *w;
    if (tb_li == 0) return;
    w = &tb_win[tb_li];
    QFill(w->row + 1, w->col + 1, w->rows - 2, w->cols - 2, ' ', w->attr);
}

void PrtWindow(int row, int col, const char *str)
{
    TBWindow *w;
    if (tb_li == 0) return;
    w = &tb_win[tb_li];
    QPrint(w->row + row, w->col + col, str, w->attr);
}

void PrtCWindow(int row, const char *str)
{
    TBWindow *w;
    if (tb_li == 0) return;
    w = &tb_win[tb_li];
    QPrintC(w->row + row, w->col, w->col + w->cols, str, w->attr);
}

/* ================================================================== */
/* Teclado                                                             */
/* ================================================================== */
#define KQ_SIZE 128
static int kq[KQ_SIZE];
static int kq_head = 0, kq_tail = 0;

static void kq_push(int k)
{
    int n = (kq_tail + 1) % KQ_SIZE;
    if (n == kq_head) return;          /* fila cheia: descarta */
    kq[kq_tail] = k;
    kq_tail = n;
}

static int kq_empty(void) { return kq_head == kq_tail; }

static int kq_pop(void)
{
    int k = kq[kq_head];
    kq_head = (kq_head + 1) % KQ_SIZE;
    return k;
}

static int tilde_scan(int p)
{
    switch (p) {
    case 1: case 7:  return 71;   /* Home */
    case 2:          return 82;   /* Ins  */
    case 3:          return 83;   /* Del  */
    case 4: case 8:  return 79;   /* End  */
    case 5:          return 73;   /* PgUp */
    case 6:          return 81;   /* PgDn */
    case 11: return 59; case 12: return 60; case 13: return 61; case 14: return 62;
    case 15: return 63; case 17: return 64; case 18: return 65; case 19: return 66;
    case 20: return 67; case 21: return 68; case 23: return 133; case 24: return 134;
    default: return 0;
    }
}

static void parse_input(unsigned char *b, int n)
{
    int i = 0;
    b[n] = 0;
    while (i < n) {
        unsigned c = b[i];
        if (c == 27) {
            if (i + 1 < n && (b[i + 1] == '[' || b[i + 1] == 'O')) {
                int j = i + 2, num = 0, first = -1, p1, scan = 0;
                while (j < n && ((b[j] >= '0' && b[j] <= '9') || b[j] == ';')) {
                    if (b[j] == ';') { if (first < 0) first = num; num = 0; }
                    else num = num * 10 + (b[j] - '0');
                    j++;
                }
                if (j >= n) return;             /* sequencia incompleta */
                p1 = first >= 0 ? first : num;
                switch (b[j]) {
                case 'A': scan = 72; break;
                case 'B': scan = 80; break;
                case 'C': scan = 77; break;
                case 'D': scan = 75; break;
                case 'H': scan = 71; break;
                case 'F': scan = 79; break;
                case 'P': scan = 59; break;
                case 'Q': scan = 60; break;
                case 'R': scan = 61; break;
                case 'S': scan = 62; break;
                case 'Z': scan = 15; break;
                case '~': scan = tilde_scan(p1); break;
                default: break;
                }
                if (scan) kq_push(TB_KEY_EXT(scan));
                i = j + 1;
                continue;
            }
            kq_push(27);
            i++;
            continue;
        }
        if (c < 0x80) {
            if (c == 127) c = 8;
            else if (c == 10) c = 13;
            kq_push((int)c);
            i++;
            continue;
        }
        {
            const unsigned char *p = b + i;
            uint32_t cp;
            int k;
            next_cell(&p, &cp);
            i = (int)(p - b);
            k = ucs_to_cp437(cp);
            if (k >= 0) kq_push(k);
            else if (cp >= 0x80) kq_push(TB_KEY_UCS(cp));   /* fora do CP437 */
        }
    }
}

/* Le o que houver na entrada (espera ate timeout_ms; -1 = indefinido). */
static void read_input(int timeout_ms)
{
    unsigned char buf[256];
    struct pollfd pfd;
    int n, r;

    pfd.fd = STDIN_FILENO;
    pfd.events = POLLIN;
    r = poll(&pfd, 1, timeout_ms);
    if (r <= 0) return;

    n = (int)read(STDIN_FILENO, buf, sizeof buf - 1);
    if (n <= 0) return;

    /* ESC isolado no fim: aguarda um pouco o resto da sequencia */
    while (n < (int)sizeof buf - 1 && buf[n - 1] == 27 && poll(&pfd, 1, 30) > 0) {
        int m = (int)read(STDIN_FILENO, buf + n, sizeof buf - 1 - (size_t)n);
        if (m <= 0) break;
        n += m;
    }
    /* sequencia "ESC [" sem terminador ainda: idem */
    if (n >= 2 && n < (int)sizeof buf - 1) {
        int k = n - 1;
        while (k > 0 && ((buf[k] >= '0' && buf[k] <= '9') || buf[k] == ';')) k--;
        if ((buf[k] == '[' || buf[k] == 'O') && k > 0 && buf[k - 1] == 27 &&
            poll(&pfd, 1, 30) > 0) {
            int m = (int)read(STDIN_FILENO, buf + n, sizeof buf - 1 - (size_t)n);
            if (m > 0) n += m;
        }
    }
    parse_input(buf, n);
}

int InStat(void)
{
    if (resized) TBRefresh();
    if (kq_empty()) read_input(0);
    return !kq_empty();
}

int InKey(char out[3])
{
    int k;
    out[0] = out[1] = out[2] = 0;
    if (!InStat()) return 0;
    k = kq_pop();
    if (TB_IS_EXT(k)) { out[0] = 0; out[1] = (char)TB_SCAN(k); return 2; }
    if (TB_IS_UCS(k)) {
        uint32_t u = TB_UCS(k);
        if (u < 0x800) {                /* UTF-8 de 2 bytes; out[0] != 0 */
            out[0] = (char)(0xC0 | (u >> 6));
            out[1] = (char)(0x80 | (u & 0x3F));
            return 2;
        }
        out[0] = '?';
        return 1;
    }
    out[0] = (char)k;
    return 1;
}

uint32_t TBKeyToUcs(int k)
{
    if (TB_IS_UCS(k)) return TB_UCS(k);
    if (k >= 32 && k < 256) return cp437_to_ucs((unsigned)k);
    return 0;
}

int GetKey(void)
{
    TBRefresh();
    while (kq_empty()) {
        if (resized) TBRefresh();
        read_input(100);
    }
    return kq_pop();
}

/* ================================================================== */
/* Menu (TBMENU.INC)                                                   */
/* ================================================================== */
int MakeMenu(TBMenu *m)
{
    TBWindow *w;
    int i, k;

    if (!m || m->itemcount < 1) return 0;
    if (MakeWindow(m->row, m->col, m->itemcount + 2, m->width, m->attr,
                   m->brdrsel, m->shadow, m->zoom) < 0)
        return 0;

    batch++;
    TitleWindow(TB_TITLE_UPPERCENTER, m->title ? m->title : "");
    w = &tb_win[tb_li];
    for (i = 1; i <= m->itemcount; i++)
        QPrintC(w->row + i, w->col, w->col + w->cols, m->items[i - 1], w->attr);
    if (m->curntpos == 0) m->curntpos = (m->startpos == 0) ? 1 : m->startpos;
    if (m->curntpos > m->itemcount || m->curntpos < 1) m->curntpos = 1;
    batch--;

    for (;;) {
        QAttr(w->row + m->curntpos, w->col + 1, 1, w->cols - 2, m->hiattr);
        k = GetKey();
        QAttr(w->row + m->curntpos, w->col + 1, 1, w->cols - 2, w->attr);
        switch (k) {
        case TB_KEY_UP: case TB_KEY_LEFT: case '-': case '8': case '4':
            m->curntpos--;
            break;
        case TB_KEY_DOWN: case TB_KEY_RIGHT: case '+': case '2': case '6':
            m->curntpos++;
            break;
        case TB_KEY_ENTER:
            RemoveWindow();
            return m->curntpos;
        case TB_KEY_ESC:
            m->curntpos = 0;
            RemoveWindow();
            return 0;
        default:
            break;
        }
        if (m->curntpos > m->itemcount) m->curntpos = 1;
        if (m->curntpos < 1) m->curntpos = m->itemcount;
    }
}
