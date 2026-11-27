/* 
 * File:   Huffman.h
 * Author: joao
 *
 * Created on 9 de Maio de 2016, 15:22
 */

#ifndef HUFFMAN_H
#define	HUFFMAN_H
#define TF 47
#include<string.h>
#ifdef	__cplusplus
extern "C" {
#endif

    /*Estrutura de dados------------------------------------------------------------
     * char[] - Palavra para a ser codificada
     * int - Frequencia da palavra no texto a ser codificado
     * *HuffNode - ponteiros para os nós filhos
     */
    struct HuffNode {
        char str[TF];
        double Fi;
        struct HuffNode *dir, *esq;
    };
    typedef struct HuffNode No;
    //------------------------------------------------------------------------------
    No* criaNo(char word[], double Fi);
    char isLeaf(No *no);
    char isEqual(No *xNo, No *yNo);
    void showTree(No *raiz, int y, int x, int dist);
    void init(No **raiz);

    //------------------------------------------------------------------------------

    /*retorna um novo no para arvore de huffman
      No* criaNo(char[],int)
     * @param word - string a ser codificada
     * @param Fi - Frequencia da string no texto a ser codificado
     * Retorna um ponteiro para um novo no contendo a strin e sua frequencia.
     */

    No* criaNo(char word[], double Fi) {
        No *novo = (No*) malloc(sizeof (No));
        strcpy(novo->str, word);
        novo->Fi = Fi;
        novo->dir = novo->esq = NULL;
        return novo;
    }
    //------------------------------------------------------------------------------

    /*Retorna true (1) se o parametro for uma folha
      char isLeaf(No*)
     * @param no - ponteiro para o no a ser comparado
     * Retorna true (1) se o parametro no for um no do tipo folha.
     */
    char isLeaf(No *no) {
        return (no->dir == NULL && no->esq == NULL);
    }
    //------------------------------------------------------------------------------

    /*Inicializa a raiz da arvore de huffman
      void init(No**)
     * @param raiz - ponteiro para raiz da arvore a ser inicializada
     */
    void init(No **raiz) {
        (*raiz) = NULL;
    }
    //------------------------------------------------------------------------------

    /*Compara dois ponteiros do tipo No* e reo=torna true se x==y
      char isEqual(No*, No*)
     * @param xNo - ponteiro para o no x a ser comparado
     * @param yNo - ponteiro para o no y a ser comparado
     * Retorna true (1) se o parametro x == y .
     */

    char isEqual(No *xNo, No *yNo) {
        return (strcmp(xNo->str, yNo->str) == 0 && xNo->Fi == yNo->Fi);
    }
    //------------------------------------------------------------------------------

    void showTree(No *raiz, int y, int x, int dist) {
        if (raiz != NULL) {
            move(y, x);
            attron(COLOR_PAIR((23)));
            (raiz->str[0] == '*') ? printw("%.2f", raiz->Fi) : printw("%s", raiz->str);
            if (raiz->esq != NULL) {
                move(y + 1, x - dist / 2);
                printw("/");
            }
            if (raiz->dir != NULL) {
                move(y + 1, x + dist / 2);
                printw("\\");
            }
            showTree(raiz->esq, y + 2, x - dist, dist / 2);
            showTree(raiz->dir, y + 2, x + dist, dist / 2);
        }
        refresh();
    }

    /*------------------------------------------------------------------------*/
    /* DTMV (Dont move The Fucking Tuttle) 
     * void simbol(char [])
     * @param codigo - str a ser copiada para ela mesma
     */

    void simbol(char codigo[]) {
        char aux[21];
        int cont = 0;
        while (codigo[cont + 1] != '\0') {
            aux[cont] = codigo[cont];
            cont++;
        }
        aux[cont] = '\0';
        strcpy(codigo, aux);
    }

    /*------------------------------------------------------------------------*/
    /* Confirma se uma codigo contido em um str é uma folha 
     * na arvore de Huffman e caso positivo retorna a palavra contida na folha
     * void strToHuffman(No *, char [], char [], char [], char *)
     * @param raiz - raiz da arvore de huffman
     * @param chave - str com a chave a ser codificada
     * @param codigo str com o codigo de huffman equivalente a chave
     * @param vetor auxiliar para funcao (tf deve ser igual a codigo)
     * @param flag -flag interno da funcao inicialmente deve ser atribuido '0'
     */

    void strToHuffman(No *raiz, char chave[], char codigo[], char aux[], char *flag) {
        if (raiz != NULL) {
            if (isLeaf(raiz) && strcmp(chave, raiz->str) != 0) {
            } else if (!isLeaf(raiz)) {
                strcat(aux, "0");
                strToHuffman(raiz->esq, chave, codigo, aux, *&flag);
                simbol(aux);//DTMV
                strcat(aux, "1");
                strToHuffman(raiz->dir, chave, codigo, aux, *&flag);
                simbol(aux);//DTMV
            } else {
                if (*flag == '0') {
                    strcpy(codigo, aux);
                    *flag = '1';
                }
            }
        }
    }

    /*------------------------------------------------------------------------*/
    char huffmanTostr(No *raiz, char chave[], char str[]) {
        int i = 0;
        char flag = 0;
        while (raiz != NULL && chave[i] != '\0') {
            if (chave[i] == '0')
                raiz = raiz->esq;
            else
                raiz = raiz->dir;
            i++;
        }
    }
    /*------------------------------------------------------------------------*/

    /* Confirma se uma codigo contido em um str é uma folha 
     * na arvore de Huffman e caso positivo retorna a palavra contida na folha
     * char codigoEfolha(No*, char[], int, char[TF])
     * @param aux - raiz da arvore de huffman
     * @param code - str com o codigo binario
     * @param tl tamamnho logico do vetor code
     * @param palavra vetor para a palava contida na folha
     * retorna 0 ou 1 caso o codigo seja uma folha
     */

    int codigoEfolha(No *aux, char code[], int tl, char palavra[TF]) {
        char flag = 0;
        int cont = 0, st = 0;
        while (!flag&& cont<=tl) {
            if (aux->dir == NULL && aux->esq == NULL) {
                strcpy(palavra, aux->str);
                flag = 1;
            } else {
                if (code[cont] == '0')
                    aux = aux->esq;
                else
                    aux = aux->dir;
            }
            cont++;
        }

        return flag;
    }
    /*------------------------------------------------------------------------*/

#ifdef	__cplusplus
}
#endif

#endif	/* HUFFMAN_H */

