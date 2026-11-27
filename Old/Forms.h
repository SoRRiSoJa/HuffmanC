/* 
 * File:   Forms.h
 * Author: joao
 *
 * Created on 13 de Maio de 2016, 14:43
 */

#ifndef FORMS_H
#define	FORMS_H
#include"boxCurses.h"
#ifdef	__cplusplus
extern "C" {
#endif
    void telaPrincipal();
    void formArq();
    void infoFile(char fileName[],char cpFlag);

    /*------------------------------------------------------------------------*/
    void telaPrincipal() {
        char menu[8][56];
        int cont = 2;
        strcpy(menu[0], "*** Large Shit Maker Huffman File Compressor v.2.0 ***");
        strcpy(menu[1], "Main Menu");
        strcpy(menu[2], "Select File      ");
        strcpy(menu[3], "Compress File    ");
        strcpy(menu[4], "Restore File File");
        strcpy(menu[5], "Exit");
        strcpy(menu[6], "*** Copyleft  (c) 2016 v2.0 By Joao Andre ***");
        int linha, coluna;
        getmaxyx(stdscr, linha, coluna);
        attron(COLOR_PAIR((1)));
        spc(coluna, 1);
        spc(coluna, 1);


        attron(COLOR_PAIR((7)));
        for (int i = 3; i < linha; i++) {
            spc(coluna, 1);
        }
        attron(COLOR_PAIR((1)));
        move(4, 3);
        spc(coluna - 8, 1);

        attron(COLOR_PAIR((9)));
        for (int i = 5; i < linha - 3; i++) {
            move(i, 3);
            spc(coluna - 8, 2);
        }
        attroff(A_BOLD);
        move(8, 36);
        attron(COLOR_PAIR((1)));
        spc(36, 2);
        attron(COLOR_PAIR((3)));
        for (int i = 9; i < 19; i++) {
            move(i, 36);
            spc(36, 2);
        }
        attron(COLOR_PAIR((1)));
        attron(A_BOLD);
        displayMsgCenter(0, menu[0]);
        displayMsgCenter(4, menu[1]);
        attroff(A_BOLD);
        for (int i = 8; i < 20; i += 3) {
            attron(COLOR_PAIR((1)));
            move(i, 5);
            spc(25, 1);
            move(i, 6);
            attron(A_BOLD);
            printw("%s", menu[cont++]);
            attroff(A_BOLD);
            attron(COLOR_PAIR((17)));
            move(i + 1, 6);
            spc(25, 1);
            move(i, 30);
            spc(1, 0);
        }

        attron(COLOR_PAIR((12)));
        move(8, 7);
        attron(A_BOLD);
        printw("%c", 'e');
        move(11, 9);
        printw("%c", 'p');
        move(14, 6);
        printw("%c", 'R');
        move(17, 7);
        printw("%c", 'x');

        attroff(A_BOLD);

        move(linha - 1, 0);
        attron(COLOR_PAIR((1)));
        spc(coluna, 1);
        attron(A_BOLD);
        displayMsgCenter(linha - 1, menu[6]);
        refresh();
    }

    void formArq() {
        char menu[8][56];
        int cont = 2;
        strcpy(menu[0], "*** Large Shit Maker Huffman File Compressor v.2.0 ***");
        strcpy(menu[1], "*** Copyleft  (c) 2016 v2.0 By Joao Andre ***");
        int linha, coluna;
        getmaxyx(stdscr, linha, coluna);
        attron(COLOR_PAIR((1)));
        spc(coluna, 1);
        spc(coluna, 1);


        attron(COLOR_PAIR((7)));
        for (int i = 3; i < linha; i++) {
            spc(coluna, 1);
        }
        attron(COLOR_PAIR((1)));
        move(4, 3);
        spc(coluna - 8, 1);

        attron(COLOR_PAIR((9)));
        for (int i = 5; i < linha - 3; i++) {
            move(i, 3);
            spc(coluna - 8, 2);
        }
        attron(COLOR_PAIR((1)));
        move(linha - 1, 0);
        spc(coluna, 1);

        attroff(A_BOLD);
        attron(A_BOLD);
        displayMsgCenter(0, menu[0]);
        displayMsgCenter(linha - 1, menu[1]);
        attroff(A_BOLD);
        refresh();
    }

    void infoFile(char fileName[], char cpFlag) {
        FILE *arquivo = fopen(fileName, "rb");
        FILE *cpFile;
        char unidade[3],fileAux[25];
        int len = 0, lenCp = 0;
        strcpy(unidade, "Bytes");
        strcpy(fileAux,fileName);
        fseek(arquivo, 0, 2);
        len = ftell(arquivo);
        if (len > 1024) {
            len = len / 1024;
            strcpy(unidade, "KB");
        }
        if (cpFlag) {
            strcpy(unidade, "Bytes");
            strcat(fileName, ".PAC");
            cpFile = fopen(fileName, "rb");
            fseek(cpFile, 0, 2);
            lenCp = ftell(cpFile);
            if (lenCp > 1024) {
                lenCp = lenCp / 1024;
                strcpy(unidade, "KB");
                fclose(cpFile);
            }
        }
        fclose(arquivo);
        move(10, 36);
        attron(COLOR_PAIR((14)));
        attron(A_BOLD);
        printw("File:[%s]", fileAux);
        move(11, 36);
        printw("File Size:[%d] %s", len, unidade);
        if (cpFlag) {
            move(12, 36);
            printw("Compress File:[%s]", fileName);
            move(13, 36);
            printw("Compress File Size:[%d] %s", lenCp, unidade);
            move(14, 36);
            printw("Compress Rate:[%d] %s", len-lenCp, unidade);
            
        }
        attroff(A_BOLD);
    }






#ifdef	__cplusplus
}
#endif

#endif	/* FORMS_H */

