# ATAC-C para Master System: documentação de projeto

Esta pasta descreve, **antes de qualquer código**, como cada parte do ATAC-C (1994) será convertida para o **Sega Master System**. Cada documento explica:

1. como o elemento funciona no original (com referência a `src/ourgame.c`);
2. o que o hardware do Master System oferece para fazê-lo;
3. a implementação proposta;
4. as perguntas que ainda dependem da sua decisão.

As decisões já foram tomadas (doc 15), e os mockups estão em [`mockups/`](mockups/). Os scripts que desenham as fontes originais ficam em `../ferramentas/`.

**O port já foi implementado** a partir destes documentos: ver [`../README.md`](../README.md). Onde a implementação precisou se afastar do que está aqui, o documento tem uma nota "Na implementação".

## Ordem de leitura

| # | Documento | Assunto |
|---|---|---|
| 01 | [Curso rápido do hardware](01-hardware.md) | Z80, VDP, PSG, controle, memória: o mínimo para entender o resto |
| 02 | [Vídeo, tiles e paletas](02-video-e-paletas.md) | Como uma tela é montada e como o jogo "desenha pixels" num console sem bitmap |
| 03 | [Sprites: nave, inimigo e itens](03-sprites.md) | Os 5 desenhos do `ATAC-C.BMP` como sprites de hardware |
| 04 | [Textos e fontes](04-textos-e-fontes.md) | Fonte padrão 8×8, fontes vetoriais (Triplex, Gothic…), 320 → 256 colunas |
| 05 | [Abertura e créditos](05-abertura.md) | `intro()` e `outro()`: laser escrevendo, "30 anos", cortina, créditos, título |
| 06 | [Telas de menu](06-menus.md) | Personagens, velocidade, dificuldade, instruções |
| 07 | [Tela de jogo (HUD)](07-tela-de-jogo.md) | Moldura, área de jogo, placar, vidas, textos verticais |
| 08 | [Laço do jogo e regras](08-laco-e-regras.md) | Inimigo em cosseno, itens, pontuação, fim de jogo, recomeço |
| 09 | [Laser e colisão](09-laser-e-colisao.md) | `draw_laser`, `shoot`, `check_collision` e o `getpixel` sem bitmap |
| 10 | [Explosão](10-explosao.md) | `circ_explosion` |
| 11 | [Controles e entrada do nome](11-controles-e-nome.md) | Joypad no lugar de SHIFT/ALT, menus, Pause, nome do recordista |
| 12 | [Som e música](12-som-e-musica.md) | Bipes do PC speaker no SN76489 e o plano para a sua música |
| 13 | [Tempo e região](13-tempo-e-regiao.md) | 60 Hz (EUA, Japão, Brasil/Tec Toy) e 50 Hz (Europa) |
| 14 | [Cartucho, ferramentas e testes](14-cartucho-e-ferramentas.md) | ROM, cabeçalho TMR SEGA, devkitSMS, emuladores, testes automáticos |
| 15 | [Decisões](15-decisoes.md) | **As respostas a todas as perguntas, numa lista só** |

## Resumo da proposta

- **Plataforma:** Master System 1, 2 e 3 (inclusive os da Tec Toy), cartucho de 128 KB com o mapper Sega. Sem chip FM, sem acessórios.
- **Linguagem:** C com o SDCC 4.2 e a biblioteca **devkitSMS/SMSlib** (domínio público), como fizemos com o SDCC no MSX e no ZX.
- **Objetos** (nave, inimigo, itens): **sprites de hardware com as 3 cores originais**. Aqui o Master System leva vantagem sobre o MSX 1, o ZX e o CoCo: as cores do CGA (verde, vermelho e amarelo claros) existem **exatas** na paleta dele.
- **Laser e explosão:** desenhados pixel a pixel numa reserva de tiles que o jogo aloca e libera conforme o efeito passa (o Master System não tem modo bitmap).
- **Colisão:** a mesma regra do original ("há pixel aceso no caminho do laser?"), respondida por uma função que consulta os desenhos dos sprites e os tiles do laser.
- **Coordenadas:** a área de jogo fica 1:1 com o original (x de 10 a 240, y de 10 a 160), como no ZX. As outras telas, desenhadas para 320 colunas, são reduzidas para 256 (fator 0,8 na horizontal).
- **Textos:** os títulos usam as **fontes vetoriais originais da Borland** (`TRIP.CHR`, `GOTH.CHR`…), pré-desenhadas em tiles no PC. Os textos corridos usam uma fonte 6×8, para caber nas 40 colunas do original.
- **Controle:** direcional esquerda/direita move, botão 1 atira. Os menus usam cima/baixo e botão.
- **Som:** o canal 0 do PSG toca os mesmos bipes aleatórios de 300 a 800 Hz. A sua música entra depois, num formato a combinar (ver doc 12).

## Convenções

- "Original" é o `OURGAME.EXE` de 1994, e as referências de função são ao `src/ourgame.c`.
- Coordenadas do original estão em pixels do CGA (320×200), e as do Master System em pixels do VDP (256×192).
- Os números de VRAM, ciclos e bytes são estimativas de projeto e serão conferidos na implementação.
