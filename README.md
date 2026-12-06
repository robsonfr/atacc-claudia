# ATAC-C (1994)

Jogo de nave para MS-DOS feito por **Robson dos Santos França, Ricardo S. Silva e Roger Alvarenga**, turma 2º O da área de PD, para os 30 anos da **ETE Lauro Gomes**.

O código-fonte original se perdeu. Este repositório guarda os arquivos originais e um **código C reconstruído a partir do executável**.

![Sprites do jogo](docs/sprites.png)

*Nave, inimigo, Power Up (P), vida extra e bônus (B), decodificados de `ATAC-C.BMP`.*

## Conteúdo

| Caminho | O que é |
|---|---|
| `ourgame.zip` | O pacote original, como foi enviado |
| `original/` | O conteúdo do zip: `OURGAME.EXE`, `ATAC-C.BMP`, o driver `CGA.BGI` e as fontes `.CHR` da Borland |
| `src/ourgame.c` | O código C reconstruído |
| `tools/` | Scripts Python usados na análise (`extrai_sprites.py` gera os PNGs de `docs/sprites/`) |
| `docs/sprites.png` | Os 5 sprites ampliados |
| `docs/sprites/` | Os 5 sprites em PNG de 16×16, no tamanho e nas cores do original (fundo preto e, em `transparente/`, fundo transparente) |
| `msx/` | **Port para MSX 1**: cartucho `atacc.rom` e seu código-fonte (ver [`msx/README.md`](msx/README.md)) |
| `coco/` | **Port para TRS-80 Color / CP400**: disquete, fita e binário, com o código-fonte em assembly 6809 (ver [`coco/README.md`](coco/README.md)) |
| `android/` | **Versão para Android**: `atacc.apk` e o código em Java, feito a partir da versão DOS (ver [`android/README.md`](android/README.md)) |
| `zx/` | **Port para ZX Spectrum 128** (com AY): fita `atacc.tap`/`atacc.wav` e o código em C (ver [`zx/README.md`](zx/README.md)) |
| `sms/` | **Port para Master System**: cartucho `atacc.sms` e o código em C, com a documentação de projeto em `sms/docs/` (ver [`sms/README.md`](sms/README.md)) |

## Port para MSX 1

O diretório [`msx/`](msx/README.md) traz uma versão para MSX 1, em cartucho ROM de 32 KB, com as mesmas telas, regras e textos do original.

![Telas do port para MSX](docs/msx-telas.png)

## Port para ZX Spectrum 128

O diretório [`zx/`](zx/README.md) traz o jogo para o ZX Spectrum 128, com som no AY, em fita (`atacc.tap`/`atacc.wav`). Os objetos são desenhados em XOR, como no original, e pintam as células de cor por onde passam.

![Telas do port para ZX Spectrum](docs/zx-telas.png)

## Port para Master System

O diretório [`sms/`](sms/README.md) traz o jogo para o Sega Master System, em cartucho (`atacc.sms`). As cores do CGA existem exatas na paleta do console, os objetos são sprites de hardware, e o laser e a explosão são desenhados pixel a pixel numa reserva de tiles. A abertura começa com uma imitação do prompt do DOS.

![Telas do port para Master System](docs/sms-telas.png)

## Versão para Android

O diretório [`android/`](android/README.md) traz o jogo para Android (4.3 ou mais novo). É o código do DOS traduzido para Java sobre uma emulação do BGI, usando as fontes, o driver e os sprites originais. As telas foram comparadas pixel a pixel com o `OURGAME.EXE` rodando no DOSBox.

![Telas da versão Android](docs/android-telas.png)

## Port para TRS-80 Color Computer

O diretório [`coco/`](coco/README.md) traz uma versão em assembly 6809 para o CoCo 1/2 e os clones CP400 e CD-6809, em PMODE 4, distribuída em disquete (`atacc.dsk`), fita (`atacc.cas`/`atacc.wav`) e binário (`ATACC.BIN`).

![Telas do port para TRS-80 Color](docs/coco-telas.png)

## O executável

- MS-DOS, 16 bits, compilado com **Turbo C 2.0** no modelo **medium** (código far, dados near).
- Os gráficos usam a BGI em **CGA 320×200 com 4 cores** (`initgraph` com `CGA`/`CGAC0`).
- Usa ponto flutuante pela emulação do Turbo C, então não precisa de coprocessador. Deve rodar num PC XT com CGA.
- O código do jogo ocupa cerca de 7,9 KB, divididos em 15 funções. O resto do EXE é biblioteca (BGI, stdio, emulador de ponto flutuante).
- `ATAC-C.BMP` não é um BMP. São 5 blocos de `getimage()` de 16×16 pixels, cada um com 70 bytes.

## Como o jogo funciona

1. Carrega os desenhos, inicia o modo gráfico e mostra a abertura animada. A nave "escreve" ETE LAURO GOMES com o laser, depois vêm os créditos e o título.
2. Mostra a tela de personagens, a escolha de velocidade (atraso de 60, 30 ou 10 ms) e de dificuldade, e as instruções.
3. Laço principal:
   - Um inimigo por vez desce oscilando em cosseno.
   - Às vezes cai um item: **P** (+50 pontos e tiro duplo), **B** (+1000) ou **vida extra** (+500 e +3 vidas, máximo de 5).
   - **SHIFT esquerdo/direito** move a nave e **ALT** atira. O teclado é lido direto da BIOS, em `0040:0017`.
   - No modo difícil o inimigo também atira.
   - O jogo acaba quando o indicador de vidas zera (Game Over) ou com 50 inimigos destruídos (Parabéns).
4. O recorde começa em 5000, com as iniciais "ROB". Ele fica só na memória e não é gravado em disco.

## Mapa das funções

Os nomes de funções e variáveis seguem a engenharia reversa feita pelo Robson no IDA Pro Free.

| EXE (seg. 0456h) | Nome no código | Função |
|---|---|---|
| 0006 | `main` | Carga, menus e laço do jogo |
| 0BB9 | `instructions` | Tela "Personagens e valores" |
| 0CDA | `puttextcentered` | Escreve texto centralizado |
| 0D28 | `intro` | Desenha e guarda os pixels dos textos da abertura |
| 0E36 | `outro` | Animação de abertura e créditos |
| 12FF | `wait_key` | Espera uma tecla (Ctrl-C sai) |
| 132B | `hud` | Moldura da área de jogo |
| 1415 | `check_collision` | Altura até onde o tiro sobe |
| 153D | `draw_laser` | Raio laser com detecção de colisão por `getpixel` |
| 16EF | `comp_cond` | Condição de parada do laser |
| 171C | `circ_explosion` | Explosão circular |
| 1A34 | `shoot` | Disparo do jogador e o que ele acertou |
| 1B84 | `story` | Tela de instruções |
| 1D96 | `speed` | Menu de velocidade |
| 1E41 | `level` | Menu de dificuldade |

## Peculiaridades encontradas no binário

Todas foram mantidas e comentadas no código.

- **`ATAC-C.BMP` é lido em modo texto, mas sem efeito visível.** O jogo chama `open()` sem `O_BINARY`, e o byte 91 do arquivo vale `1Ah` (Ctrl-Z). Por isso o `read()` do Turbo C devolve 91 em vez de 350. Só que a leitura do DOS já colocou os 350 bytes no buffer e o jogo não usa o valor devolvido, então os cinco desenhos aparecem completos. Isso foi confirmado rodando o EXE no DOSBox; antes deste teste, o README dizia, por engano, que os sprites ficavam incompletos.
- **Cor errada no fim de `circ_explosion()`.** A mesma variável guarda a cor atual e serve de contador, então no fim `setcolor()` recebe 16 em vez da cor salva.
- **O jogo não recomeça.** Ele mostra "Aperte qualquer tecla p/ recomecar...", mas o EXE apenas termina, sem `closegraph()`.
- **O nome do recordista é lido com `printf("\x1b[18;20f")` e `gets()`.** A sequência ANSI só posiciona o cursor se o `ANSI.SYS` estiver carregado.

## Compilar

No Turbo C 2.0, rodando em DOS ou no DOSBox:

```
tcc -mm ourgame.c graphics.lib
```

Copie `CGA.BGI`, os arquivos `.CHR` e `ATAC-C.BMP` para o mesmo diretório do executável.

O código reconstruído é **equivalente em lógica** ao original, mas ainda não foi recompilado no Turbo C para comparar byte a byte.
