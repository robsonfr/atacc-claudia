# ATAC-C para ZX Spectrum 128

Port do ATAC-C (1994) para o **ZX Spectrum 128** com o chip de som **AY-3-8912**, feito a partir do código reconstruído em `../src/ourgame.c` e do port de MSX. Deve rodar também num Spectrum 48K, mas sem som (o 48K não tem o AY); isso não foi testado.

![Telas do port](../docs/zx-telas.png)

## Como carregar

| Arquivo | Uso |
|---|---|
| `atacc.tap` | Emuladores (Fuse, ZEsarUX, Spectaculator…) ou carregadores como o DivMMC |
| `atacc.wav` | Tocar na entrada EAR de um Spectrum de verdade |

No 128, escolha **Tape Loader** no menu, ou digite `LOAD ""`. A fita tem um carregador em BASIC que roda o jogo sozinho: `CLEAR 32767: LOAD "" CODE: RANDOMIZE USR 32768`.

## Como jogar

| PC (original) | Spectrum |
|---|---|
| SHIFT esquerdo | **CAPS SHIFT**, ou O, 5, 6 (Sinclair) e joystick Kempston |
| SHIFT direito | **SYMBOL SHIFT**, ou P, 8, 7 (Sinclair) e joystick Kempston |
| ALT (atirar) | **ESPAÇO**, ou M, 0 e botão do Kempston |
| 1, 2, 3 nos menus | 1, 2, 3 |
| Nome do recorde | letras; CAPS SHIFT + 0 apaga; ENTER confirma |

O CAPS SHIFT e o SYMBOL SHIFT ficam nos dois cantos de baixo do teclado, como os SHIFTs do PC. Para as setas, use 5 e 8 sem CAPS: com CAPS, o jogo entende "os dois SHIFTs" e a nave para, como no original.

As regras são as do original:
- Cada inimigo vale 100 pontos.
- O **P** vale 50 pontos e dá tiro duplo.
- O **B** vale 1000 pontos.
- A **vida extra** vale 500 pontos e devolve 3 vidas (máximo de 5).
- O jogo acaba quando o indicador de vidas zera, ou com 50 inimigos destruídos.
- No modo difícil, o inimigo também atira.

## O que muda em relação ao DOS

| Original (DOS, CGA) | Spectrum |
|---|---|
| 320×200, 4 cores | 256×192. A cor vale por célula de 8×8 (atributos). |
| Área de jogo (10,10)-(240,160) | (8,8)-(239,159): alinhada às células, para a moldura vermelha não "manchar" a área de jogo |
| Sprites de 3 cores desenhados com `putimage` em XOR | Também em XOR no bitmap, mas monocromáticos (como no CoCo). A nave pinta de **verde** as células por onde passa, o inimigo de **vermelho** e os itens de **amarelo**. |
| Laser com cores aleatórias; acerto por `getpixel` | Pixels acesos ao acaso; o acerto continua sendo "pixel aceso no caminho". |
| Explosão em cores aleatórias | Pixels aleatórios, com as células piscando em branco, verde, vermelho e amarelo. |
| Fontes vetoriais do BGI | Fonte 6×8 do C-BIOS (a mesma dos ports de MSX e CoCo), ampliada nos títulos |
| PC speaker de 300 a 800 Hz | Canal A do AY, com as mesmas frequências aleatórias |
| Ponto flutuante | Inteiros e tabelas pré-calculadas |
| Atrasos de 60/30/10 ms | 3/2/1 quadros de 50 Hz |
| Termina depois de "Aperte qualquer tecla p/ recomecar..." | Volta para a escolha de velocidade, mantendo o recorde |
| Nome lido com `gets()` e ANSI | Até 3 letras digitadas na tela |

## Detalhes técnicos

- **Memória:** o código fica em 32768 (fora da memória com contenção), com 14,4 KB. As variáveis ficam a partir de 0xC000 e a pilha em 0xFDF0.
- **Interrupções:** o jogo usa o modo 2 com uma rotina própria, que só conta os quadros. Assim não depende da ROM nem do registrador IY.
- **Teclado:** é lido direto pela porta FEh. O Kempston, pela porta 1Fh, só é considerado quando a leitura é válida (bits 5 a 7 em zero), porque sem a interface a porta devolve lixo.

## Compilar

São necessários o **SDCC 4.x** e o **Python 3**; para o `atacc.wav`, também o `tape2wav` (pacote `fuse-emulator-utils`):

```
cd zx
make
```

## Testes

- **Fuse 1.6, Spectrum 128 com as ROMs originais:**
  - a fita carrega pelo Tape Loader;
  - o `atacc.wav` também carrega, pela rotina normal da ROM, sem atalhos;
  - percorri por script a abertura, os créditos, o título, os personagens, os menus, as instruções e o jogo, com o tiro do inimigo no modo difícil e a nave andando com o CAPS SHIFT.
- **`testes/zx_emu.py`:** um emulador mínimo com o núcleo Z80 do pacote Python `z80`, que roda o jogo sem tela.
  - Um piloto automático, que lê as posições na RAM, testou pontuação, recorde ("HI"), game over, entrada de nome e recomeço.
  - Também conferi que o som chega aos registradores do AY.
- **Ainda não testado:** num Spectrum de verdade. Também não ouvi o som, porque o ambiente não tem saída de áudio.
