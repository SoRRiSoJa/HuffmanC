# Large Shit Maker Huffman File Compressor 3.0 - sem ncurses (usa tbwinmenu)
CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -pedantic -O2
LDLIBS   =

PROG = lsmhuffman
OBJS = main.o Telas.o HuffmanUtil.o NodeList.o Huffman.o tbwinmenu.o

all: $(PROG)

$(PROG): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $@ $(LDLIBS)

main.o:        main.c Huffman.h NodeList.h HuffmanUtil.h Telas.h tbwinmenu.h
Telas.o:       Telas.c Telas.h Huffman.h HuffmanUtil.h NodeList.h tbwinmenu.h
HuffmanUtil.o: HuffmanUtil.c HuffmanUtil.h Huffman.h NodeList.h
NodeList.o:    NodeList.c NodeList.h Huffman.h
Huffman.o:     Huffman.c Huffman.h
tbwinmenu.o:   tbwinmenu.c tbwinmenu.h

run: $(PROG)
	./$(PROG)

clean:
	rm -f $(OBJS) $(PROG)

.PHONY: all run clean
