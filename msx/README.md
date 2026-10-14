# ATAC-C para MSX 1

Port do ATAC-C (1994) para MSX 1, feito a partir do código reconstruído em `../src/ourgame.c`. O jogo vem como um **cartucho ROM de 32 KB** (`atacc.rom`).

![Telas do port](../docs/msx-telas.png)

## Como jogar

Abra o `atacc.rom` num emulador (openMSX, blueMSX, WebMSX…) como cartucho, ou grave-o num cartucho flash. Serve qualquer MSX 1 com 16 KB de RAM ou mais.

| Ação | Teclado | Joystick (porta 1) |
|---|---|---|
| Mover a nave | ← → | esquerda / direita |
| Atirar | ESPAÇO | botão |
| Escolher nos menus | 1, 2, 3 | — |
| Avançar telas | qualquer tecla | botão |

As regras são as do original:
- Cada inimigo vale 100 pontos.
- O **P** vale 50 pontos e dá tiro duplo.
- O **B** vale 1000 pontos.
- A **vida extra** vale 500 pontos e devolve 3 vidas (máximo de 5).
- O jogo acaba quando o indicador de vidas zera, ou com 50 inimigos destruídos.
- No modo difícil, o inimigo também atira.

## Compilar

São necessários o **SDCC 4.x** (`sdcc` e `sdasz80`) e o **Python 3**.

```
cd msx
make
```

O `gera_tabelas.py` lê os sprites originais em `../original/ATAC-C.BMP` e gera o `tabelas.h`.

## O que muda em relação ao DOS

| Original (DOS, CGA) | MSX 1 |
|---|---|
| 320×200, 4 cores (paleta CGA 0) | SCREEN 2, 256×192. A área de jogo mantém as coordenadas originais (10,10)-(240,160). As cores CGA viram verde, vermelho e amarelo do MSX. |
| Nave, inimigo e itens desenhados com `putimage` em XOR | Sprites de hardware de 16×16. Como cada sprite do MSX 1 tem uma cor só, a nave usa 3 sprites e o inimigo e os itens usam 2 cada (limite de 4 por linha). |
| Colisão do laser por `getpixel` | Continua sendo "pixel aceso no caminho", só que olhando o bitmap e as máscaras dos sprites. |
| SHIFT esquerdo/direito move, ALT atira | Setas ou joystick movem, ESPAÇO ou botão atira. |
| Fontes vetoriais do BGI (Triplex, Gothic…) | Fonte 8×8 da BIOS, com avanço de 6 pixels e ampliada nos títulos. |
| Bipes no PC speaker de 300 a 800 Hz | Mesmos bipes aleatórios no canal A do PSG. |
| Ponto flutuante (posições, score, seno/cosseno) | Inteiros e tabelas pré-calculadas. |
| Atrasos de 60/30/10 ms | 4/2/1 quadros de vídeo. |
| Lê `ATAC-C.BMP` do disco (em modo texto, o que cortava o arquivo) | Os sprites vão dentro da ROM, completos. |
| Termina depois de "Aperte qualquer tecla p/ recomecar..." | Volta para a escolha de velocidade, mantendo o recorde. |
| Nome do recorde lido com `gets()` e ANSI | Até 3 letras digitadas na própria tela gráfica. |
| `setcolor(16)` por engano no fim da explosão | Corrigido. |

Outras adaptações:
- **Cores no bitmap.** No SCREEN 2 cada grupo de 8 pixels de uma linha tem uma cor só. Por isso o ruído das revelações da abertura usa a cor do próprio texto, e o nome do recordista tem fundo preto.
- **Textos re-quebrados.** As instruções foram re-quebradas para caber em 256 pixels. As linhas sobre os controles agora falam em ESPAÇO e SETAS.

## Arquivos

| Arquivo | O que é |
|---|---|
| `atacc.c` | O jogo |
| `pixel.s` | Rotinas de pixel e de linha em assembly Z80 |
| `crt0.s` | Cabeçalho do cartucho e inicialização (liga a página 2 no slot da ROM) |
| `gera_tabelas.py` | Converte os sprites originais e gera as tabelas de seno/cosseno |
| `ihx2rom.py` | Converte a saída do SDCC no arquivo `.rom` |
| `atacc.rom` | O cartucho pronto |

## Testes

Testado no **openMSX 19.1** com a máquina **C-BIOS MSX1**. Os testes foram por script, com capturas de tela e um "piloto automático" que lê as posições da nave e do inimigo na RAM. Foram cobertos:
- a abertura;
- os menus;
- acertos no inimigo e no Power Up;
- o tiro duplo;
- o tiro do inimigo;
- a perda de vidas;
- o game over;
- a entrada de nome no recorde;
- o recomeço.

Ainda não foi testado em hardware real. O código procura respeitar os intervalos de acesso à VRAM do TMS9918, mas vale conferir num MSX de verdade. O joystick também não foi testado; só o teclado.
