# Large Shit Maker Huffman File Compressor 3.0

Programa em C para Linux que compacta arquivos texto com a **codificação de Huffman** e
restaura o arquivo original, com interface em modo texto.

Esta é a versão 3.0 do programa de 2016 (pasta `Old/`). O layout das telas foi mantido,
mas:

- **não depende mais da ncurses**: as telas usam a biblioteca
  [tbwinmenu](../MenuC/README.md);
- as estruturas de dados (`Huffman`, `NodeList`, `HuffmanUtil`) foram separadas em `.h`
  (só declarações) e `.c`, e **não fazem nenhuma operação de tela**;
- o código de Huffman é gravado **em bits**, 32 por variável de 4 bytes (`uint32_t`),
  e não mais como texto de `0` e `1`;
- a restauração devolve o arquivo **idêntico ao original, byte a byte**, e confere o
  resultado com CRC-32;
- a ordenação da lista por seleção direta foi trocada por **heapsort**.

---

## Sumário

1. [Requisitos e compilação](#requisitos-e-compilação)
2. [Usando o programa](#usando-o-programa)
3. [Como a compactação funciona](#como-a-compactação-funciona)
4. [Formato do arquivo .PAC](#formato-do-arquivo-pac)
5. [Estrutura dos arquivos](#estrutura-dos-arquivos)
6. [Funções dos módulos de dados](#funções-dos-módulos-de-dados)
7. [Diferenças em relação à versão original](#diferenças-em-relação-à-versão-original)
8. [Observações](#observações)

---

## Requisitos e compilação

- Linux (ou outro sistema POSIX) com compilador C99 (`gcc` ou `clang`).
- Terminal com UTF-8 e cores ANSI, com pelo menos **80 colunas x 25 linhas**.
- Nenhuma biblioteca externa.

```sh
make            # gera o executável ./lsmhuffman
make run        # compila e executa
make clean      # apaga os arquivos gerados
```

O programa lista os arquivos do diretório em que foi iniciado.

---

## Usando o programa

### Menu principal

| Botão | Tecla | O que faz |
|---|---|---|
| Select File | `e` | Escolhe o arquivo texto a compactar. |
| Compress File | `p` | Compacta o arquivo escolhido: gera `arquivo.PAC` e `arquivo.tab`. |
| Restore File | `r` | Escolhe um `.PAC` e restaura o arquivo original. |
| Exit | `x` ou ESC | Encerra o programa. |

Também dá para usar ↑ ↓ e ENTER. O painel preto à direita mostra o arquivo escolhido e,
depois de compactar, o tamanho do `.PAC`, a taxa de compactação, a quantidade de símbolos,
de bits e de variáveis de 4 bytes gravadas. Depois de restaurar, mostra o arquivo
restaurado e o resultado da conferência do CRC-32.

### Seleção de arquivo

Os arquivos aparecem como no original, `[número]-[nome]`, em até 3 colunas de 16.

- Digite o **número** do arquivo e ENTER, ou mova o destaque com as setas e tecle ENTER.
- ← → pulam de coluna; PgUp/PgDn mudam de página quando há mais de 48 arquivos.
- Diretórios aparecem com `/` no fim: ENTER entra neles (`../` volta um nível).
- ESC cancela.

### Restauração

O arquivo restaurado recebe o nome do `.PAC` sem a extensão (`padre.txt.PAC` →
`padre.txt`). Se esse arquivo já existir, o programa pergunta:

- **Overwrite** — sobrescreve o arquivo;
- **Save as ….restored** — grava como `padre.txt.restored`;
- **Cancel** — não faz nada.

Em seguida aparece a **árvore de Huffman** reconstruída e o início do código lido do
arquivo (`Huffman code:[<0101...>]`), como na versão original.

### Tela da árvore

São desenhados 5 níveis por vez. Nós internos mostram a frequência relativa (Fi) e as
folhas mostram o símbolo: `·` é espaço, `¶` é quebra de linha e `→` é tabulação. Um `+`
embaixo de um nó indica que há mais níveis.

| Tecla | Ação |
|---|---|
| ← / → | Desce para a subárvore do bit 0 / bit 1. |
| ↑ | Volta para o nó pai. |
| Home | Volta para a raiz. |
| F | Alterna entre Fi e a frequência absoluta. |
| ESC / ENTER | Volta ao menu. |

A linha `Node:[...]` mostra o código do nó que está no topo da tela.

---

## Como a compactação funciona

1. **Leitura dos símbolos** (`fileTolist`): o texto é dividido em
   - palavras;
   - sinais de pontuação `. , ; ? ! :` (um por símbolo);
   - sequências de espaços, tabulações e quebras de linha.

   Juntando os símbolos na ordem, obtém-se exatamente o arquivo original. Por isso
   a restauração é perfeita. Cada símbolo tem no máximo 48 bytes (`TF`); palavras
   maiores são divididas.
2. **Lista de nós**: cada símbolo distinto vira uma folha com sua frequência. A lista é
   ordenada por frequência com **heapsort** (`heapSortLista`).
3. **Árvore** (`montarArvore`): os dois nós de menor frequência são unidos num nó interno
   (menor à esquerda = bit 0, maior à direita = bit 1), até sobrar um só. Como as folhas
   já estão ordenadas e os nós internos nascem em ordem crescente, basta comparar o
   início de duas filas: a folha e o nó interno.
4. **Códigos** (`gerarCodigos`): cada folha recebe o caminho da raiz até ela.
5. **Gravação** (`compactarArquivo`): o texto é lido de novo e os bits de cada símbolo
   são empurrados numa variável `uint32_t`. Quando ela completa 32 bits, é gravada no
   arquivo e zerada. A última é completada com zeros.
6. **Restauração** (`descompactarArquivo`): lê a tabela, ordena com o mesmo heapsort,
   monta a mesma árvore e percorre os bits de cada `uint32_t`, do mais significativo
   para o menos: a cada folha alcançada grava o símbolo. No fim confere o tamanho e o
   CRC-32 com os valores guardados no cabeçalho.

Empates de frequência são desempatados pelos bytes do símbolo (`comparaNos`). Assim a
ordenação, e portanto a árvore, é sempre a mesma na compactação e na restauração.

---

## Formato do arquivo .PAC

Inteiros em little-endian:

| Campo | Tipo | Conteúdo |
|---|---|---|
| assinatura | 4 bytes | `LSMH` |
| versão | u32 | `2` |
| tamanho original | u64 | bytes do arquivo original |
| CRC-32 | u32 | CRC-32 do arquivo original (o mesmo do zip/gzip) |
| tabela | — | u32 `n`, e para cada símbolo: u8 tamanho, os bytes, frequência (varint) |
| bits | u64 | quantidade de bits do código de Huffman |
| palavras | u32 | quantidade de variáveis de 4 bytes que seguem |
| código | u32 × palavras | os bits, 32 por variável, do mais significativo para o menos |

*Varint*: 7 bits por byte, com o bit 7 indicando que há mais bytes. Frequências menores
que 128 ocupam 1 byte.

O arquivo `.tab` é só um relatório legível (`simbolo;freq;Fi;codigo`, com `\s`, `\n`,
`\t`, `\;` e `\\` escapados). A restauração **não precisa** dele: tudo está no `.PAC`.

Exemplo de `padre.txt.tab`:

```
# simbolo;freq;Fi;codigo
,;1;0.045455;11110
.;1;0.045455;11111
O;1;0.045455;1000
...
pouca;2;0.090909;1110
\s;11;0.500000;0
```

---

## Estrutura dos arquivos

| Arquivo | Conteúdo |
|---|---|
| `Huffman.h` / `Huffman.c` | Nó e árvore de Huffman: criação, códigos, decodificação bit a bit, percurso. |
| `NodeList.h` / `NodeList.c` | Lista de nós: fila, heapsort, tabela de frequências em arquivo (binária e `.tab`). |
| `HuffmanUtil.h` / `HuffmanUtil.c` | Leitura dos símbolos, montagem da árvore, compactação e restauração, CRC-32. |
| `Telas.h` / `Telas.c` | Todas as telas sobre a tbwinmenu (substituem `boxCurses.h` e `Forms.h`). |
| `main.c` | Menu principal e uso dos demais módulos (substitui `main.cpp`). |
| `tbwinmenu.h` / `tbwinmenu.c` | Cópia da biblioteca de telas (`../MenuC`). |
| `Makefile` | Compilação. |
| `Old/` | Versão original de 2016, com ncurses (apenas referência). |

```
main.c ──> Telas.c ──> tbwinmenu.c
   │          │
   └──────────┴──> HuffmanUtil.c ──> NodeList.c ──> Huffman.c
                   (nenhum destes faz saída em tela)
```

---

## Funções dos módulos de dados

### Huffman.h

| Função | O que faz |
|---|---|
| `criaNo(bytes, len, freq)` / `criaNoInterno(esq, dir)` | Criam folhas e nós internos. |
| `init`, `killHuffman`, `isLeaf`, `isEqual` | Básicas. |
| `comparaNos(a, b)` | Ordem total: frequência e, no empate, os bytes do símbolo. |
| `huffAltura`, `huffContaFolhas` | Consultas. |
| `gerarCodigos(raiz)` | Preenche `code`/`codeLen` de cada folha. |
| `codigoParaStr(folha, dst)` | Código como texto `"0101"`. |
| `huffProximoBit(raiz, &atual, bit)` | Decodificação: devolve a folha quando chega a uma. |
| `huffPreOrdem(raiz, visita, ctx)` | Percurso com callback. |

### NodeList.h

| Função | O que faz |
|---|---|
| `criaCaixa`, `enqueue`, `enqueueFim`, `deEnqueue` | Fila de nós. |
| `getLenght`, `contaPalavras`, `normalizaFi` | Tamanho, soma das frequências, cálculo de Fi. |
| `heapSortLista(&l)` | Ordena a lista por frequência (heapsort). |
| `percorrerLista(l, visita, ctx)` | Percurso com callback. |
| `killLista(&l, liberaNos)` | Libera a lista (e os nós, se pedido). |
| `gravaLista(nome, l)` | Grava o `.tab` legível. |
| `gravaTabela(f, l)` / `recuperaTabela(f, &l)` | Tabela binária dentro do `.PAC`. |
| `escreveU32`, `leU32`, `escreveU64`, `leU64`, `escreveVarint`, `leVarint` | Inteiros em arquivo, independentes da máquina. |

### HuffmanUtil.h

| Função | O que faz |
|---|---|
| `fileTolist(nome, &l, &info)` | Lê o texto e cria a lista ordenada de folhas. |
| `montarArvore(l, &arvore)` | Monta a árvore a partir da lista ordenada. |
| `compactarArquivo(arq, pac, tab, &info, &arvore)` | Gera o `.PAC` (e o `.tab`, se `tab` não for `NULL`). |
| `descompactarArquivo(pac, saida, &info, &arvore)` | Restaura e confere o CRC-32. |
| `isArquivoPac`, `recuperaNome`, `getFileLenth`, `huffCrc32` | Utilitários. |
| `huffMsgErro(erro)` | Texto do código de erro (`HUFF_OK`, `HUFF_ERR_*`). |

As funções retornam códigos de erro e preenchem um `HuffInfo` com tamanhos, quantidade de
símbolos e bits, CRC e o início do código, para que o programa decida como exibir.

Exemplo sem tela:

```c
#include <stdio.h>
#include "HuffmanUtil.h"

int main(void)
{
    HuffInfo info;
    int erro = compactarArquivo("padre.txt", "padre.txt.PAC", NULL, &info, NULL);
    if (erro) { printf("%s\n", huffMsgErro(erro)); return 1; }
    printf("%llu bits em %u variaveis de 4 bytes\n",
           (unsigned long long)info.nBits, info.nWords);

    erro = descompactarArquivo("padre.txt.PAC", "copia.txt", &info, NULL);
    printf("%s, CRC %s\n", huffMsgErro(erro), info.crcOk ? "OK" : "falhou");
    return 0;
}
```

```sh
cc -std=c99 exemplo.c Huffman.c NodeList.c HuffmanUtil.c -o exemplo
```

---

## Diferenças em relação à versão original

| Original (`Old/`) | Versão 3.0 |
|---|---|
| ncurses (`boxCurses.h`, `Forms.h`) | tbwinmenu (`Telas.c`), mesmo layout |
| Código inteiro em `.h`, com `printw`/`move` misturados | `.h` só com declarações, `.c` sem nenhuma saída em tela |
| `.PAC` em texto (`"11101111000..."`, 1 byte por bit) | Bits gravados em variáveis `uint32_t` (32 bits cada) |
| Espaços e quebras de linha descartados: o arquivo voltava numa linha só | Espaços também são símbolos: o arquivo volta idêntico |
| Tabela no `.tab` com Fi arredondado (`0.09`); a árvore remontada podia mudar | Frequências inteiras dentro do `.PAC`; `.tab` apenas informativo |
| Ordenação por seleção direta, refeita a cada nó criado | Heapsort uma vez + montagem com duas filas |
| Busca linear de cada palavra (lista e árvore) | Tabela hash na contagem e na codificação |
| Restauração sobrescrevia o original sem perguntar | Pergunta: sobrescrever, salvar como `.restored` ou cancelar |
| Sem conferência | Tamanho e CRC-32 conferidos |
| Nomes limitados a 20 caracteres, só o diretório atual | Caminhos completos, navegação por diretórios, várias páginas |

---

## Observações

- Em textos muito pequenos o `.PAC` pode ficar **maior** que o original, porque precisa
  guardar a tabela de palavras (o `padre.txt` de 52 bytes vira 97). Em textos maiores a
  compactação aparece: `cancao_exilio.txt` 713 → 634 bytes (11%); um texto de 2,8 MB vira
  739 KB (74%).
- O programa aceita qualquer arquivo, inclusive binário, e a restauração é exata, mas a
  compactação por palavras só funciona bem em texto.
- **Biblioteca:** `tbwinmenu.c`/`.h` são cópias de `../MenuC`. Se a biblioteca mudar lá,
  copie os dois arquivos de novo para cá.
- Ctrl+C encerra o programa e restaura o terminal.
