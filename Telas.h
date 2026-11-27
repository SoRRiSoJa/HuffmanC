/*
 * File:   Telas.h
 * Author: joao
 *
 * Telas do Large Shit Maker Huffman File Compressor, construidas sobre a
 * biblioteca tbwinmenu (sem ncurses). Substitui os antigos boxCurses.h e
 * Forms.h, mantendo o layout original:
 *
 *   linhas 1-2   barra azul com o titulo
 *   linhas 3-24  fundo ciano; painel cinza nas linhas 5-22
 *   linha 25     barra azul com o copyleft
 */
#ifndef TELAS_H
#define TELAS_H

#include <stddef.h>
#include <stdint.h>
#include "Huffman.h"
#include "HuffmanUtil.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Botoes do menu principal (telaPrincipal) */
enum { BOT_SELECT = 0, BOT_COMPRESS, BOT_RESTORE, BOT_EXIT, BOT_TOTAL };

#define INFO_LINHAS 10          /* linhas do painel de informacoes */

/*------------------------------------------------------------------------*/
int  telaInicia(void);          /* TBInit + cores; 0 = ok */
void telaFinaliza(void);
int  telaTecla(void);           /* espera uma tecla (GetKey) */

/* Menu principal (antigo telaPrincipal) com o botao 'sel' destacado */
void telaPrincipal(int sel);

/* Painel de informacoes a direita (antigo infoFile): titulo + ate
 * INFO_LINHAS linhas de texto. */
void telaPainelInfo(const char *titulo, const char *linhas[], int n);

/* Lista os arquivos de *dir e deixa o usuario escolher um (antigo
 * formArq + listArq). Diretorios podem ser abertos; dir e atualizado.
 * Retorna 1 e o caminho completo em escolhido, ou 0 se ESC. */
int  telaSelecionaArquivo(const char *titulo, char *dir, size_t tamDir,
                          char *escolhido, size_t tam);

/* Desenha a arvore de Huffman e o inicio do codigo (antigo showTree). */
void telaArvore(No *raiz, const HuffInfo *info, const char *titulo);

/* Janelas auxiliares */
void telaMensagem(const char *titulo, const char *msg, int erro);
void telaAguarde(const char *msg);       /* abre janela "aguarde"   */
void telaFimAguarde(void);               /* fecha a janela          */
int  telaEscolha(const char *titulo, const char **itens, int n); /* 1..n, 0 = ESC */

/* Formata um tamanho: "52 Bytes", "2.2 KB", "1.4 MB" */
void formataTamanho(uint64_t bytes, char *dst, size_t n);

/* Copia src para dst limitando em n celulas de tela (UTF-8), com "~" no
 * fim quando cortar. dst precisa de pelo menos 4*n+1 bytes. */
void cortaTexto(char *dst, const char *src, int n);

#ifdef __cplusplus
}
#endif

#endif /* TELAS_H */
