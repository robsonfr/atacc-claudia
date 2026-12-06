# 01. Curso rápido do hardware do Master System

Este documento resume só o que o ATAC-C vai usar. A referência mais completa é o wiki do SMS Power! (smspower.org), base da comunidade de desenvolvimento.

## Visão geral

| Componente | Master System | Comparação com os ports anteriores |
|---|---|---|
| CPU | **Z80** a 3,58 MHz (3,55 MHz nos PAL) | Mesmo Z80 do MSX e do ZX |
| RAM | **8 KB** (C000h–DFFFh, espelhada em E000h–FFFFh) | MSX 1 tinha 16 KB+, ZX 128 tem 128 KB |
| Vídeo | **VDP 315-5124/5246**, derivado do TMS9918 do MSX, com um "modo 4" próprio | Parente do VDP do MSX 1, só que com 16 KB de VRAM só para ele |
| VRAM | 16 KB, acessada só pelas portas do VDP | Como no MSX |
| Som | **SN76489** (PSG): 3 canais de onda quadrada + 1 de ruído | MSX e ZX usavam AY-3-8910/8912 |
| Controles | 2 joypads: direcional + 2 botões, e o botão **Pause** no console | Não há teclado |
| Mídia | Cartucho ROM (até 48 KB sem mapper; mais com o mapper Sega) | Como o cartucho do MSX |

## Mapa de memória do Z80

| Endereço | Conteúdo |
|---|---|
| 0000h–3FFFh | ROM do cartucho, página 0 (o primeiro 1 KB é fixo) |
| 4000h–7FFFh | ROM, página 1 |
| 8000h–BFFFh | ROM, página 2 (é a que o jogo troca para ler os dados gráficos) |
| C000h–DFFFh | RAM de 8 KB |
| E000h–FFFFh | Espelho da RAM; os 4 últimos bytes (FFFCh–FFFFh) são os registradores do mapper |

O Z80 começa em 0000h. A interrupção do VDP chega em **0038h** (modo IM 1), e o botão Pause gera uma **NMI em 0066h**.

## Portas de E/S usadas

| Porta | Uso |
|---|---|
| BEh | Dados do VDP: escreve ou lê a VRAM, ou escreve a paleta (CRAM) |
| BFh | Controle do VDP: endereço, registradores e leitura do status (que também confirma a interrupção) |
| 7Eh | Contador de linha (V counter): usado para detectar 50 ou 60 Hz |
| 7Fh | Escrita no PSG (som) |
| DCh | Joypad 1 (e parte do 2), ativo em zero: bit 0 cima, 1 baixo, 2 esquerda, 3 direita, 4 botão 1, 5 botão 2 |

## O VDP no modo 4

É o modo gráfico nativo do Master System, e o único que o jogo vai usar.

- Tela de **256×192 pixels**, feita de **32×24 células de 8×8** (os "tiles").
- Cada tile tem **16 cores** (4 bits por pixel, 32 bytes por tile).
- Há duas paletas de 16 cores: uma para o fundo e outra para os sprites (o fundo também pode usar a segunda). Cada cor sai de **64 possíveis** (2 bits por componente: 00, 55, AA, FF).
- **Mapa de nomes** (name table): 2 bytes por célula, dizendo qual tile mostrar (0 a 511), se espelha na horizontal/vertical, qual paleta usar e se fica **na frente dos sprites** (bit de prioridade).
- **64 sprites**, no máximo **8 por linha**, de 8×8 ou 8×16 pixels, com as mesmas 16 cores (a cor 0 é transparente).
- **Não existe modo bitmap.** Qualquer "pixel solto" é feito alterando o desenho de um tile. Isso é o centro do port (ver doc 02).

### Divisão da VRAM (16 KB)

| Endereço | Conteúdo | Tamanho |
|---|---|---|
| 0000h–37FFh | Desenhos dos tiles (até 448 tiles) | 14 KB |
| 3800h–3EFFh | Mapa de nomes (32×24 × 2 bytes = 1.536 bytes; sobra até 3EFFh) | 1,75 KB |
| 3F00h–3FFFh | Tabela de sprites (SAT): posições e tiles dos 64 sprites | 256 bytes |

Os tiles dos sprites ficam entre 0 e 255 ou entre 256 e 447, conforme um registrador. Usaremos **256 em diante para os sprites**, o que deixa os tiles 0 a 255 para o fundo. Como só há 5 desenhos, o espaço para sprites quase não é usado e pode ser emprestado para o fundo (o tile do fundo tem 9 bits e alcança os 448).

### Acesso à VRAM e tempo

A VRAM não está no barramento do Z80: o programa manda um endereço pela porta BFh e depois escreve os bytes em sequência na porta BEh.

- **Durante o retraço vertical** (VBlank, as ~70 linhas que não aparecem a 60 Hz), pode-se escrever o mais rápido que o Z80 conseguir: cabem cerca de **1.000 bytes por quadro**.
- **Durante a imagem visível**, as escritas precisam de um intervalo mínimo (~26 ciclos). Fica mais lento, mas funciona.

Na prática, o jogo vai preparar as mudanças na RAM e despejá-las na VRAM logo depois da interrupção de VBlank, como fazem os jogos comerciais.

## O PSG (SN76489)

- 3 geradores de **onda quadrada**, cada um com frequência (10 bits) e volume (16 níveis), mais 1 gerador de **ruído**.
- Frequência: f = 3.579.545 / (32 × N). Os bipes de 300 a 800 Hz do PC speaker dão N entre 140 e 373, dentro da faixa.
- Volume: 0 é o máximo e 15 é mudo (invertido em relação ao AY).

## O controle

- Direcional de 4 direções e **2 botões** ("1"/START e "2").
- Não dá para apertar esquerda e direita ao mesmo tempo (a cruz física impede). No PC, os dois SHIFTs juntos paravam a nave.
- O botão **Pause** fica no console (Master System 1 e 2), não no controle, e dispara a NMI.

## Diferenças regionais que importam

- **Japão** (Mark III / Master System japonês): não verifica o cabeçalho do cartucho e pode ter o chip FM YM2413.
- **EUA, Europa e Brasil:** a BIOS confere a assinatura **"TMR SEGA"** e o checksum no fim dos primeiros 32 KB; sem isso, o jogo não roda. O devkitSMS gera esse cabeçalho.
- **Europa:** PAL 50 Hz. **EUA e Japão:** NTSC 60 Hz. **Brasil (Tec Toy):** PAL-M, que tem **60 Hz e o tempo do NTSC**, só a cor é codificada de outro jeito. Para o jogo, o Master System da Tec Toy se comporta como o americano.

Detalhes no doc 13.
