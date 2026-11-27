/* 
 * File:   NodeList.h
 * Author: joao
 *
 * Created on 9 de Maio de 2016, 15:51
 */

#ifndef NODELIST_H
#define	NODELIST_H
#include"Huffman.h"
#include "HuffmanUtil.h"

#ifdef	__cplusplus
extern "C" {
#endif
    //------------------------------------------------------------------------------

    struct ListNo {
        No *info;
        struct ListNo *prox;
    };
    typedef struct ListNo list;
    //-----------------------------------------------------------------------------
    void deEnqueue(list **llist, No **node);
    void enqueue(list **ll, No *info);
    void exibeLista(list *ll);
    void selecaoDireta(list **l);
    void normalizaFi(list **l);
    void gravaLista(char fileName[], list *l);
    char addFi(list **l, char str[]);
    int getLenght(list *l);
    double contaPalavras(list *l);
    list* criaCaixa(No *info);
    void splitLine(char line[], char tokens[], char auxStr[2][TF], int *tl);
    //-----------------------------------------------------------------------------

    list* criaCaixa(No *info) {
        list *nc = (list*) malloc(sizeof (list));
        nc->info = info;
        nc->prox = NULL;
        return nc;
    }
    //-----------------------------------------------------------------------------

    void exibeLista(list *ll) {
        while (ll != NULL) {
            printw("[%s] - Fi[%.2f]\n", ll->info->str, ll->info->Fi);
            ll = ll->prox;
        }
        refresh();
    }
    //-----------------------------------------------------------------------------

    void enqueue(list **ll, No *info) {
        list *aux, *nc;
        if (*ll == NULL) {
            *ll = criaCaixa(info);
        } else {
            aux = *ll;
            nc = criaCaixa(info);
            while (aux->prox != NULL) {
                aux = aux->prox;
            }
            aux->prox = nc;
        }
    }
    //-----------------------------------------------------------------------------

    char addFi(list **l, char str[]) {
        list *aux = *l;
        while (aux != NULL && strcmp(aux->info->str, str) != 0) {
            aux = aux->prox;
        }
        if (aux != NULL && strcmp(aux->info->str, str) == 0) {
            aux->info->Fi += 1;
        }
        return (aux != NULL);
    }
    //-----------------------------------------------------------------------------

    int getLenght(list *l) {
        int cont = 0;
        while (l != NULL) {
            cont++;
            l = l->prox;
        }
        return cont;
    }
    //-----------------------------------------------------------------------------

    void selecaoDireta(list **l) {
        list *i = *l, *j = NULL;
        No *menor = NULL;
        while (i->prox != NULL) {
            menor = i->info;
            j = i->prox;
            while (j != NULL) {
                if (j->info->Fi < menor->Fi) {
                    menor = j->info;
                    j->info = i->info;
                    i->info = menor;
                }
                j = j->prox;
            }
            i = i->prox;
        }
    }
    //-----------------------------------------------------------------------------

    void deEnqueue(list **llist, No **node) {
        list *ant = NULL;
        if ((*llist) != NULL) {
            (*node) = (*llist)->info;
            ant = (*llist);
            (*llist) = (*llist)->prox;
            free(ant);
        } else
            (*node) = NULL;
    }
    //----------------------------------------------------------------------------------------------------------------------------------------------

    void normalizaFi(list **l) {
        list *aux = *l;
        double normFi = 0, nPalavras = contaPalavras(aux);
        while (aux != NULL) {
            aux->info->Fi = ((aux->info->Fi * 100) / nPalavras) / 100;
            aux = aux->prox;
        }
    }
    //----------------------------------------------------------------------------------------------------------------------------------------------

    double contaPalavras(list *l) {
        double nPalavras = 0;
        while (l != NULL) {
            nPalavras += l->info->Fi;
            l = l->prox;
        }
        return nPalavras;
    }
    //----------------------------------------------------------------------------------------------------------------------------------------------

    void gravaLista(char fileName[], list *l) {
        FILE *arquivo = fopen(fileName, "wb+");
        while (l != NULL) {
            fprintf(arquivo, "%s;%.2f\n", l->info->str, l->info->Fi);
            l = l->prox;
        }
        fclose(arquivo);
    }
    //-----------------------------------------------------------------------------

    void recuperaLista(char fileName[], list **l) {
        FILE *arquivo = fopen(fileName, "r");
        char auxStr[2][TF], palavra[TF];
        double Fi;
        int tl = 0;

        fscanf(arquivo, "%s;%f\n", palavra, &Fi);
        splitLine(palavra, ";", auxStr, &tl);
        strcpy(palavra, auxStr[0]);
        Fi = atof(auxStr[1]);
        while (!feof(arquivo)) {
            enqueue(&(*l), criaNo(palavra, Fi));
            fscanf(arquivo, "%s;%f\n", palavra, &Fi);
            splitLine(palavra, ";", auxStr, &tl);
            strcpy(palavra, auxStr[0]);
            Fi = atof(auxStr[1]);
        }
        fclose(arquivo);
    }

    void splitLine(char line[], char tokens[], char auxStr[2][TF], int *tl) {
        char *lineAux, *strBroke;
        int cont = 0;
        lineAux = line;
        strBroke = strtok(lineAux, tokens);
        while (strBroke != NULL) {
            strcpy(auxStr[cont++], strBroke);
            strBroke = strtok(NULL, tokens);
        }
        *tl = cont;
    }


#ifdef	__cplusplus
}
#endif

#endif	/* NODELIST_H */

