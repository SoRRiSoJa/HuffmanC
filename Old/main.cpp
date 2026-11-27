/* 
 * File:   main.cpp
 * Author: joao
 *
 * Created on 9 de Maio de 2016, 15:21
 */

#include <cstdlib>
#include <stdio.h>
#include <dirent.h>
#include"boxCurses.h"
#include "HuffmanUtil.h"
#include"Forms.h"
using namespace std;

/*
 * 
 */
/*----------------------------------------------------------------------------*/
void menuPrincipal();
char* listArq();

/*----------------------------------------------------------------------------*/
int main(int argc, char** argv) {

    //------------------
    initSetup();
    noecho();
    keypad(stdscr, TRUE);
    //------------------
    menuPrincipal();
    
}

void menuPrincipal() {
    list *listaNos = NULL;
    No *huffmanTree = NULL;
    char op, nomeArq[20], nomeTab[25],codigo[21],aux[21], *nomeAux, flag = 0,hFlag='0',cp=0;
    
    strcpy(codigo,"");
    strcpy(aux,"");

    do {
        telaPrincipal();
        if (flag)
            infoFile(nomeArq,cp);
        flushinp();
        op = getch();
        switch (op) {
            case'e'://Selecionar arquivo
                formArq();
                nomeAux = listArq();
                strcpy(nomeArq, nomeAux);
                strcpy(nomeTab, nomeAux);
                strcat(nomeTab, ".tab");
                flag = 1;
                break;
            case'p'://Comprimir arqiuvo
                fileTolist(nomeArq,&listaNos);
                gravaLista(nomeTab, listaNos);
                montarArvore(listaNos, &huffmanTree);
                compactarArquivo(nomeArq,huffmanTree);
                cp=1;
                break;
            case'r':// restaurar arquivo compactado
                formArq();
                nomeAux = listArq();
                strcpy(nomeArq, nomeAux);
                formArq();
                descompactarArquivo(nomeArq);
                break;
            case'x'://abndona o sistema
                
                exitWin();
                break;
        }
        refresh();
    } while (op != 'x');

}
//------------------------------------------------------------------------------
/*Lista os arquivos do diretorio corrente em tela, e solicita um indice ao usuario 
 * char* listArq()
 * retorna o nome do arquivo selecionado pelo usuario
 */
char* listArq() {
    struct dirent **listaArq;
    char nameFile[20];
    int n = scandir(".", &listaArq, 0, alphasort);
    int cont = 0, nArq = 0, lado = 0;
    attron(A_BOLD);
    attron(COLOR_PAIR((23)));
    move(5, 3);

    while (n--) {
        move(5 + cont++, 3 + lado);
        printw("[%d]-[%s]", n, listaArq[n]->d_name);
        if (cont % 16 == 0) {
            cont = 0;
            lado = lado + 25;
        }
    }

    move(22, 3);
    printw("Type the file number: ");
    scanw("%d", &nArq);
    attroff(A_BOLD);
    return listaArq[nArq]->d_name;
    free(listaArq);
}
