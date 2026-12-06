# ATAC-C para Master System

Port do ATAC-C (1994) para o **Sega Master System**, feito a partir do código reconstruído em `../src/ourgame.c` e da documentação de projeto em [`docs/`](docs/README.md), que traz as decisões tomadas antes do código ([`docs/15-decisoes.md`](docs/15-decisoes.md)).

![Telas do port](../docs/sms-telas.png)

## Como rodar

| Arquivo | Uso |
|---|---|
| `atacc.sms` | ROM de 80 KB com o mapper Sega e o cabeçalho "TMR SEGA" (roda nos Master System americano, europeu e brasileiro, e no Mark III japonês) |

Testado no **Mednafen** e no **MAME** (driver `sg1000m3`, o Mark III, que não precisa de BIOS). Deve rodar em qualquer emulador de Master System e em cartuchos flash como o Everdrive.

O jogo foi feito para **60 Hz** (Master System americano, japonês e o da Tec Toy). Num console europeu, de 50 Hz, ele fica uns 17% mais lento (decisão TEMPO2).

## Como jogar

| PC (original) | Master System |
|---|---|
| SHIFT esquerdo / direito | **direcional** para a esquerda / direita |
| ALT (atirar) | **botão 1** |
| "Aperte qualquer tecla" | botão 1 ou 2 (o direcional não conta) |
| 1, 2, 3 nos menus | cima/baixo move a seta, botão 1 escolhe |
| — | **botão 2** pula a abertura e vai para o título |
| — | **Pause** do console pausa o jogo |
| Nome do recorde | cima/baixo troca a letra (A–Z, espaço, 0–9, ".", "!" e "@"), direita ou botão 1 avança, esquerda ou botão 2 volta; botão 1 na última letra confirma |

As regras são as do original:
- Cada inimigo vale 100 pontos.
- O **P** vale 50 pontos e dá tiro duplo.
- O **B** vale 1000 pontos.
- A **vida extra** vale 500 pontos e devolve 3 vidas (máximo de 5).
- O jogo acaba quando o indicador de vidas zera, ou com 50 inimigos destruídos.
- No modo difícil, o inimigo também atira.

Depois do fim de jogo, o jogo volta para a escolha de velocidade, mantendo o recorde.

## O que muda em relação ao DOS

| Original (DOS, CGA) | Master System |
|---|---|
| Começa com o prompt do DOS | Uma tela imita o modo texto, com `C:\>OURGAME.EXE` digitado. O tempo até o jogador apertar o botão semeia o acaso. |
| 320×200 | 256×192. A área de jogo e o HUD ficam **1:1** com o original; as outras telas foram reduzidas para 256 colunas. |
| Cores da paleta 0 do CGA (alta intensidade) | **As mesmas**: verde, vermelho e amarelo claros existem exatos na paleta do Master System. |
| Objetos desenhados com `putimage` em XOR | **Sprites de hardware**, com as 3 cores do `ATAC-C.BMP` e sem os restos do XOR |
| Laser e explosão com `putpixel` | Desenhados pixel a pixel numa reserva de 64 tiles, alocados conforme o efeito passa (o VDP não tem modo bitmap) |
| Acerto por `getpixel` | A mesma regra ("há pixel aceso no caminho?"): o `getpixel` consulta a reserva e as máscaras dos sprites |
| Explosão em cores aleatórias | Igual, com os quadrados piscando por troca de paleta, e agora **com som** de ruído (o PC não tinha) |
| Fontes vetoriais do BGI | As fontes **originais** (`TRIP.CHR`, `GOTH.CHR`...), pré-desenhadas em tiles. Os textos corridos usam a fonte 6×8 dos outros ports, e o HUD a 8×8 do BGI. |
| Textos verticais do HUD | "ETE LAURO GOMES" embaixo e "30 anos" em cima (decisão H1-A) |
| Cortina com 100 linhas pretas | Interrupção de linha do VDP, fechando a tela de 4 em 4 linhas |
| PC speaker de 300 a 800 Hz | Canal 0 do PSG, com as mesmas frequências aleatórias e o mesmo ritmo de 1 ms por bipe |
| `rand()` do Turbo C | O mesmo gerador, exato, para as regras. As cores e os bipes usam um gerador rápido à parte. |
| `srand(time(NULL))` a cada inimigo | Segundos contados pela interrupção de quadro, mais a semente da tela do DOS |
| Ponto flutuante | Inteiros e tabelas, inclusive a parte fracionária do x do inimigo, que influi nos acertos |
| Atrasos de 60/30/10 ms | 4/2/1 quadros de 60 Hz |
| Nome lido com `gets()` | Até 3 caracteres com o seletor de letras |

## Detalhes técnicos

- **Linguagem:** C com o SDCC 4.2 e a SMSlib do devkitSMS (cópia em [`devkitSMS/`](devkitSMS/LEIAME.md)). As rotinas mais usadas (`putpixel`, `getpixel`, `rand`) são em assembly.
- **ROM:** 32 KB de código e dados fixos, mais os bancos 2 a 4 com os tiles e mapas das telas (`gera_dados.py` distribui as telas pelos bancos de 16 KB).
- **VRAM:** tiles 0–295 para a tela atual, 296–359 para letras e números desenhados em tempo de execução, 360–423 para a reserva do laser e da explosão, 424–447 para os sprites (8×16).
- **Escritas na VRAM** sempre com o intervalo mínimo exigido com a imagem ligada, para o jogo não depender do VBlank. A tabela de sprites também é escrita assim, a partir de uma cópia em RAM.
- **Interrupções:** a de quadro conta o tempo e toca o som da explosão (ruído no canal 3); a de linha só é usada na cortina; a NMI do Pause pede a pausa.

## Compilar

São necessários o **SDCC 4.2** (ou mais novo), o **Python 3** com o **Pillow** e um compilador C (para o `makesms`):

```
cd sms
make
```

O `gera_dados.py` desenha todas as telas com as fontes do BGI (`ferramentas/bgi.py`) e gera os dados em `build/`, junto com uma prévia de cada tela em `build/telas/`.

## Testes

- **MAME 0.264**, driver `sg1000m3`: [`testes/testa.sh`](testes/testa.sh) roda o jogo com um roteiro de botões e um robô que lê as posições na RAM (é preciso um X, por exemplo `Xvfb :99`). Os testes conferem:
  - 5 vidas, score 0 e recorde 5000 no começo; 100 pontos por inimigo; os 50 inimigos e o PARABENS;
  - o recorde acompanhando o score, o nome digitado no seletor ("BC@") e a volta ao menu de velocidade com o recorde;
  - no modo difícil, o tiro do inimigo tirando vidas até o GAME OVER.
- Também pelo MAME, conferi a abertura quadro a quadro (duração de cada cena, explosão, cortina), os menus, o tiro duplo, a pausa e o `rand()` contra o gerador do Turbo C em Python.
- **Mednafen 1.29:** percorri a tela do DOS, a abertura, os menus, o jogo, o tiro e a pausa.
- **Ainda não testado:** num console de verdade e no Multicore 2. Também não ouvi o som, porque o ambiente não tem saída de áudio.

## O que falta

- A música do Robson nos créditos, no título e nos menus (DefleMask → VGM, tocada pela PSGlib).
- O YM2413, se valer a pena.
- A opção de menu para trocar o comportamento da ressemeadura (R2).
