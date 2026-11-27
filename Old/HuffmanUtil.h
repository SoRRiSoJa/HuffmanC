/* 
 * File:   HuffmanUtil.h
 * Author: joao
 *
 * Created on 9 de Maio de 2016, 19:13
 */

#ifndef HUFFMANUTIL_H
#define	HUFFMANUTIL_H

#include "Huffman.h"
#include "NodeList.h"

#ifdef	__cplusplus
extern "C" {
#endif
    void fileTolist(char fileName[], list **l);
    char extrairPontuacao(char linha[], char palavra[], char ponto[]);
    void montarArvore(list *l, No **huffmanTree);
    void splitLine(char line[], char tokens[], char auxStr[10][TF], int *tl);
    void compactarArquivo(char nomeArq[], No *raiz);
    void recuperaNome(char nomeArq[], char nomeTabela[]);
    int getFileLenth(char fileName[]);
    /*------------------------------------------------------------------------*/

    /*Cria uma lista de Nos de huffman com as palavras do arquivo ordenadas pela sua Fi
      fileTolist(char[],list **)
     * @param fileName - nome do arquivo texto a ser lido
     * @param l - ponteiro para lista de nos 
     */
    void fileTolist(char fileName[], list **l) {
        char auxStr[TF], palavra[TF], ponto[2]; //auxiliar para palavra lida
        FILE *arquivo = fopen(fileName, "r"); //abrindo arquivo

        while (fscanf(arquivo, "%s", &auxStr) == 1) {//le o arquivo palavra a palavra
            if (extrairPontuacao(auxStr, palavra, ponto)) {
                if (!addFi(&(*l), palavra)) {
                    enqueue(&(*l), criaNo(palavra, 1));
                }
                if (!addFi(&(*l), ponto)) {
                    enqueue(&(*l), criaNo(ponto, 1));
                }
            } else {
                if (!addFi(&(*l), auxStr)) {
                    enqueue(&(*l), criaNo(auxStr, 1));
                }

            }
        }
        fclose(arquivo);
        normalizaFi(&(*l));
        selecaoDireta(&(*l)); //Ordena a fila por Fi
    }

    /*------------------------------------------------------------------------*/
    void compactarArquivo(char nomeArq[], No *raiz) {
        char linha[TF], palavra[TF], ponto[2], codigo[21], aux[21], nnome[21], flag = '0';
        strcpy(nnome, nomeArq);
        strcat(nnome, ".PAC");
        FILE *arquivo = fopen(nnome, "wb+");
        FILE *fonte = fopen(nomeArq, "r");

        strcpy(codigo, "");
        strcpy(ponto, "");

        while (fscanf(fonte, "%s", &linha) == 1) {//le o arquivo palavra a palavra
            if (extrairPontuacao(linha, palavra, ponto)) {
                strToHuffman(raiz, palavra, codigo, aux, &flag);
                fputs(codigo, arquivo);
                /*----------------*/
                flag = '0';
                strcpy(codigo, "");
                strcpy(aux, "");
                /*----------------*/
                strToHuffman(raiz, ponto, codigo, aux, &flag);
                fputs(codigo, arquivo);

            } else {
                strToHuffman(raiz, linha, codigo, aux, &flag);
                fputs(codigo, arquivo);

            }
            /*----------------*/
            flag = '0';
            strcpy(codigo, "");
            strcpy(aux, "");
            /*----------------*/
        }
        fclose(fonte);
        fclose(arquivo);
    }

    /*------------------------------------------------------------------------*/
    void descompactarArquivo(char nomeArq[]) {
        int cont = 0, pos = 0, fileLen = getFileLenth(nomeArq);
        char nomeTabela[strlen(nomeArq) + 5], codigo[fileLen + 1], auxCod[16], palavra[TF], fl = '0', pte[TF], auxpte[TF];
        recuperaNome(nomeArq, nomeTabela);
        FILE *arquivoCom = fopen(nomeArq, "r");
        FILE *arquivoOri = fopen(nomeTabela, "wb");
        No *raiz = NULL;
        list *lista = NULL;

        strcpy(auxCod, "");
        strcpy(palavra, "");
        /*Recuperando tabela de Frequencias do arquivo*/
        strcat(nomeTabela, ".tab");
        recuperaLista(nomeTabela, &lista);
        selecaoDireta(&lista);
        /*Montando arvore de Huffman*/
        montarArvore(lista, &raiz);

        showTree(raiz, 5, 36, 19);

        /*Obtendo codificação de huffman do arquivo compactado*/
        fread(codigo, fileLen, 1, arquivoCom);
        codigo[fileLen] = '\0';
        move(20, 3);
        printw("Codigo de huffman:[<%s>]", codigo);
        fclose(arquivoCom);
        /*Decodificando sequencia binaria e restaurando arquivo Original*/
        while (pos < fileLen) {
            auxCod[cont++] = codigo[pos];
            auxCod[cont] = '\0';
            if (codigoEfolha(raiz, auxCod, cont, palavra)) {
                strcat(palavra, " ");
                fputs(palavra, arquivoOri);
                strcpy(auxCod, "");
                strcpy(palavra, "");
                cont = 0;
            }
            pos++;
        }
        fclose(arquivoOri);
        pos = getch();
    }
    /*------------------------------------------------------------------------*/

    /*Monta a arvore de Huffman a partir da fila de frequencias ordenadas
      fileTolist(char[],list **)
     * @param fileName - nome do arquivo texto a ser lido
     * @param l - ponteiro para fila de nos ordenados
     */

    void montarArvore(list *l, No **huffmanTree) {
        list *tempList = l; //Lista temporaria
        No *newRoot = NULL; // no auxiliar
        while (tempList->prox != NULL) {
            newRoot = criaNo("*", tempList->info->Fi + tempList->prox->info->Fi); //soma das duas menores Fi
            deEnqueue(&tempList, &newRoot->esq); //Menor a esq
            deEnqueue(&tempList, &newRoot->dir); //Maior a dir
            enqueue(&tempList, newRoot); //insere o novo no na fila
            selecaoDireta(&tempList); //reordena a fila por Fi
        }
        deEnqueue(&tempList, &(*huffmanTree)); //Ultimo nó da fila resultante é a prorpia arvore de huffman
    }

    /*------------------------------------------------------------------------*/

    char extrairPontuacao(char linha[], char palavra[], char ponto[]) {
        int tam = strlen(linha), i = 0, k = 0;
        char auxStr[tam], auxP[2], pont[7], flag = 0;
        strcpy(pont, ".,;?!:");
        while (!flag && k < 6) {
            if (linha[tam - 1] == pont[k]) {
                flag = 1;
            }
            k++;
        }
        if (flag) {
            while (i < tam - 1) {
                auxStr[i] = linha[i];
                i++;
            }
            auxStr[i] = '\0';
            auxP[0] = pont[k - 1];
            auxP[1] = '\0';
            strcpy(palavra, auxStr);
            strcpy(ponto, auxP);
        }
        return flag;
    }

    /*------------------------------------------------------------------------*/
    void recuperaNome(char nomeArq[], char nomeTabela[]) {
        int len = strlen(nomeArq), i = 0;
        while (i < len - 4) {
            nomeTabela[i] = nomeArq[i];
            i++;
        }
        nomeTabela[i] = '\0';
    }

    /*------------------------------------------------------------------------*/
    int getFileLenth(char fileName[]) {
        FILE *arquivo = fopen(fileName, "rb");
        int tam;
        fseek(arquivo, 0, 2);
        tam = ftell(arquivo);
        fclose(arquivo);
        return tam;
    }
    /*------------------------------------------------------------------------*/

#ifdef	__cplusplus
}
#endif

#endif	/* HUFFMANUTIL_H */

