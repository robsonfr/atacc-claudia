# 02. Vídeo, tiles e paletas

## O original

- BGI no CGA 320×200, **paleta 0 de alta intensidade**: 0 preto, 1 verde-claro (55FF55h), 2 vermelho-claro (FF5555h), 3 amarelo (FFFF55h).
- Tudo é bitmap: `putpixel`, `getpixel`, `line`, `bar`, `putimage` em XOR e textos BGI.
- O jogo **lê a tela** para decidir colisões (`getpixel` em `draw_laser`) e para guardar os textos da abertura (`intro()`).

## As cores no Master System

Cada cor do Master System é um byte `--BBGGRR`, com 4 níveis por componente: 00, 55h, AAh e FFh. As cores do CGA usam só 55h e FFh, então **existem exatas**:

| Cor CGA | RGB | Byte do SMS |
|---|---|---|
| 0 preto | 000000 | 00h |
| 1 verde-claro | 55FF55 | 1Dh (R=1, G=3, B=1) |
| 2 vermelho-claro | FF5555 | 17h (R=3, G=1, B=1) |
| 3 amarelo | FFFF55 | 1Fh (R=3, G=3, B=1) |

### Paletas propostas

**Paleta do fundo (cores 0–15):**

| Índice | Cor | Uso |
|---|---|---|
| 0 | preto | fundo, área de jogo |
| 1 | verde | textos, desenhos |
| 2 | vermelho | moldura do HUD, textos |
| 3 | amarelo | textos, desenhos |
| 4 | variável | "cor da explosão": trocada a cada quadro para piscar (doc 10) |
| 5–15 | livres | reserva para a música, efeitos ou ajustes |

Como os índices 0–3 são iguais aos do CGA, os tiles podem ser guardados no cartucho em **2 bits por pixel** (como o CGA), e o programa completa os outros 2 bits com zero ao copiar para a VRAM. Isso corta pela metade o espaço dos gráficos na ROM.

**Paleta dos sprites (cores 16–31):** índice 0 transparente, 1 verde, 2 vermelho, 3 amarelo. Os desenhos do `ATAC-C.BMP` entram sem conversão de cor.

## O problema: não há bitmap

A tela é formada por 768 células, e cada uma aponta para um de no máximo 448 desenhos de tile. Não dá para dar um tile exclusivo para cada célula da tela (seriam 768), nem mesmo para a área de jogo (29 × 19 = 551 células).

Por sorte, quase toda a área de jogo fica **preta** quase o tempo todo. O que muda é pouco:

| O que muda na tela | Como o port faz |
|---|---|
| Nave, inimigo, itens | **Sprites de hardware** (doc 03): não tocam no fundo |
| Raio laser (2 pixels de largura, até 140 de altura) | Tiles alocados sob demanda (abaixo) |
| Explosão (até 17×17 pixels) | Tiles alocados sob demanda (doc 10) |
| Placar, vidas | Tiles fixos do HUD, reescritos quando mudam (doc 07) |
| Textos e títulos das outras telas | Cada tela é montada com seus próprios tiles (doc 04) |

### A reserva de tiles ("pool")

É a peça central do port, e substitui o `putpixel` do BGI.

- Uma faixa de tiles, por exemplo os **tiles 192 a 255** (64 tiles), fica reservada para desenhos dinâmicos.
- Para acender um pixel em (x, y):
  1. calcula a célula (x/8, y/8);
  2. se a célula ainda aponta para o tile preto, pega um tile livre da reserva, zera-o e aponta a célula para ele;
  3. altera o pixel na **cópia em RAM** do tile (2 bits por pixel, 16 bytes);
  4. marca o tile como "sujo", para ser enviado à VRAM no próximo VBlank (ou na hora, se o efeito precisar).
- Para apagar (os `line(..., 0)` e `bar(..., 0)` do original), o pixel volta a zero. Quando um tile fica todo preto, a célula volta para o tile preto e o tile volta para a reserva.
- O `getpixel` da reserva é imediato: basta ler a cópia em RAM.

**Uso de memória:** 64 tiles × 16 bytes = 1 KB de RAM, mais 1 byte por célula da área de jogo para saber qual tile está em uso (551 bytes). Cabe nos 8 KB.

**Quantos tiles o pior caso usa:**
- Laser do jogador com tiro duplo: as colunas ship_x+3, +7, +8 e +12 cobrem 2 ou 3 colunas de células por até 18 linhas: **até 54 tiles**.
- Explosão: até 4×4 = **16 tiles**, e só depois que o laser foi apagado.
- Os dois nunca coexistem (no original, também são sequenciais).
- A reserva de 64 basta. Se esgotar (não deveria), o pixel é simplesmente ignorado, sem travar o jogo.

### Prioridade sobre os sprites

No original, o laser e a explosão são desenhados **por cima** dos objetos (o `putpixel` sobrescreve o que estiver lá). No Master System, cada célula do fundo tem um bit de prioridade que a coloca **na frente** dos sprites (só nos pixels não pretos). As células da reserva usarão esse bit, então o laser e a explosão aparecem sobre a nave e o inimigo, como no PC.

## Telas estáticas

Fora da área de jogo, as telas (abertura, créditos, menus, instruções) são imagens fixas com textos. Para elas:

1. Um script Python, no PC, desenha a tela inteira no tamanho final (256×192), usando as fontes reais do BGI (doc 04).
2. Corta a imagem em células de 8×8 e **remove os tiles repetidos**. As células pretas, por exemplo, viram um só tile.
3. Gera, para cada tela, a lista de tiles únicos e o mapa de nomes. Isso vai para a ROM.

O programa só copia os dados para a VRAM ao mudar de tela. As telas animadas (abertura) usam a mesma ideia, mas revelam os tiles aos poucos (doc 05).

**Orçamento estimado por tela** (tiles únicos, a confirmar na implementação):

| Tela | Tiles estimados |
|---|---|
| Abertura (ETE LAURO GOMES + "30 anos") | ~300 |
| Créditos (3 nomes em Gothic + APRESENTAM) | ~300 |
| Título ATAC-C | ~200 |
| Personagens | ~150 |
| Velocidade / dificuldade | ~150 cada |
| Instruções (20 linhas em fonte 6×8) | ~300 (calculado: 296 com a fonte do C-BIOS) |
| HUD do jogo | ~150 + 64 da reserva |

Todas ficam abaixo dos 448 tiles disponíveis.

## Perguntas

- **V1.** Aceita que nave, inimigo e itens sejam sprites de hardware (coloridos e sem os "restos" do XOR, ver doc 03), em vez de imitar o XOR no fundo?
