# ATAC-C para TRS-80 Color Computer

Port do ATAC-C (1994) para o **TRS-80 Color Computer 1 e 2** e os clones brasileiros (**Prológica CP400**, **Codimex CD-6809**). Foi escrito em assembly 6809 a partir do código reconstruído em `../src/ourgame.c` e do port de MSX. Usa o modo gráfico **PMODE 4** (256×192, preto e branco) e precisa de **32 KB de RAM**. Também deve rodar no CoCo 3, que é compatível com esses modos.

![Telas do port](../docs/coco-telas.png)

## Como carregar

| Mídia | Arquivo | Comando no BASIC |
|---|---|---|
| Disquete (Disk BASIC) | `atacc.dsk` (contém `ATACC.BIN`) | `LOADM"ATACC":EXEC` |
| Fita | `atacc.cas` (emuladores) ou `atacc.wav` (tocar na entrada de cassete) | `CLOADM:EXEC` |
| Emulador | `ATACC.BIN` | carregar o binário direto (por exemplo `xroar -run ATACC.BIN`) |

O jogo assume o controle da máquina: desliga as interrupções e não volta para o BASIC. Para sair, use o RESET.

## Como jogar

| Ação | Tecla |
|---|---|
| Mover a nave | ← → |
| Atirar | ESPAÇO (ou o botão de um joystick) |
| Escolher nos menus | 1, 2, 3 |
| Apagar no nome do recorde | ← |
| Confirmar o nome | ENTER |

As regras são as do original:
- Cada inimigo vale 100 pontos.
- O **P** vale 50 pontos e dá tiro duplo.
- O **B** vale 1000 pontos.
- A **vida extra** vale 500 pontos e devolve 3 vidas (máximo de 5).
- O jogo acaba quando o indicador de vidas zera, ou com 50 inimigos destruídos.
- No modo difícil, o inimigo também atira.

## O que muda em relação ao DOS

| Original (DOS, CGA) | TRS-80 Color |
|---|---|
| 320×200, 4 cores | PMODE 4, 256×192, 2 cores. A área de jogo mantém as coordenadas originais (10,10)-(240,160). |
| Sprites de 3 cores desenhados com `putimage` em XOR | Também em XOR, mas monocromáticos: acendem os pixels de cor 1 e 3, o que mantém o "P" e o "B" legíveis. Cada sprite vem pré-deslocado nas 8 posições de bit. |
| Laser com cores aleatórias; acerto por `getpixel` | Pixels acesos e apagados ao acaso; o acerto continua sendo "pixel aceso no caminho". |
| Nome do recordista em verde, ou amarelo com tiro duplo | Normal, ou em vídeo invertido com tiro duplo. |
| SHIFT esquerdo/direito move, ALT atira | Setas movem, ESPAÇO atira. |
| Fontes vetoriais do BGI | Fonte 6×8 do C-BIOS, ampliada nos títulos (ver `LICENCA-FONTE.txt`). |
| PC speaker | DAC de 6 bits, com um ciclo de onda quadrada de 280 a 800 Hz a cada passo, como o `sound()`/`delay(1)` original. |
| Ponto flutuante | Inteiros e tabelas pré-calculadas. |
| Atrasos de 60/30/10 ms | 4/2/1 quadros de vídeo (60 Hz). |
| Termina depois de "Aperte qualquer tecla p/ recomecar..." | Volta para a escolha de velocidade, mantendo o recorde. |
| `setcolor(16)` por engano no fim da explosão | Não existe mais (não há cores). |

## Compilar

São necessários o **Node.js** (para o montador [asm80](https://www.npmjs.com/package/asm80), baixado pelo `npx`) e o **Python 3**:

```
cd coco
make
```

O `make` gera:
- `ATACC.BIN`;
- `atacc.dsk`;
- `atacc.cas`;
- `atacc.wav`.

Para usar um `asm80` já instalado, passe o caminho: `make ASM80=/caminho/asm80`.

Cuidado com dois pontos do asm80:
- O endereçamento indireto (`[n,X]`) sai codificado errado, por isso o código não usa esse modo.
- Rótulos são comparados sem diferenciar maiúsculas e minúsculas, e nomes de instruções do 6309 (como `DIVD`) não podem ser usados como rótulos.

## Arquivos

| Arquivo | O que é |
|---|---|
| `atacc.asm` | O jogo, em assembly 6809 |
| `gera_dados.py` | Gera `dados.asm`: sprites pré-deslocados, fonte e tabelas de seno/cosseno |
| `fonte_cbios.bin` | Fonte 6×8 (caracteres 32 a 127) |
| `empacota.py` | Gera o `.BIN`, o disquete, a fita e o áudio |
| `testes/coco_emu.py` | Emulador mínimo de CoCo usado nos testes |
| `ATACC.BIN`, `atacc.dsk`, `atacc.cas`, `atacc.wav` | O jogo pronto |

## Testes

Não havia um emulador completo de CoCo com as ROMs disponível. Por isso, os testes usaram o `testes/coco_emu.py`, que junta a CPU 6809 do pacote Python [MC6809](https://pypi.org/project/MC6809/) com uma emulação mínima do hardware:
- PIA0: teclado e sincronismo de 60 Hz;
- PIA1: DAC e modo do VDG;
- SAM;
- VDG em PMODE 4.

Ele roda roteiros com teclas e capturas de tela, e tem um "piloto automático". Foram cobertos:
- a abertura;
- os créditos, o título, os personagens e as instruções;
- os menus;
- acertos e pontuação;
- o tiro do inimigo no modo difícil;
- a perda de vidas;
- o game over;
- o novo recorde com o nome digitado;
- o recomeço.

O `atacc.dsk` e o `atacc.cas`/`atacc.wav` foram conferidos decodificando os arquivos de volta e comparando com o `ATACC.BIN`.

**Ainda não foi testado:**
- em CoCo real, CP400 ou CD-6809;
- em emuladores completos (XRoar, MAME);
- o carregamento pelo BASIC (LOADM/CLOADM) e o som do DAC. O código configura os PIAs partindo do estado que o BASIC deixa.
