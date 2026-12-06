# 07. Tela de jogo (HUD)

## O original (`hud()` e o laço de `main()`)

```
 0                                  240    270   290  319
 +--------------------------------------------------------+ 0
 |  vermelho                                 E      3     |
 |   +--------------------------------+      T      0     |
 |   |                                |      E      .     |
 |   |      área de jogo (preta)      |      .      a     |
 |   |      (10,10) a (240,160)       |      L      n     |
 |   |                                |      A      o     |
 |   +--------------------------------+      U      s     |
 |                    [vidas: 170..260, 162..178]         |
 |  SCORE :  0000000                         ...          |
 |  RECORD:  0005000  ROB                                 |
 +--------------------------------------------------------+ 199
```

- Fundo inteiro vermelho (cor 2) e área de jogo preta: `bar(10, 10, 240, 160)`.
- "ETE LAURO GOMES" (Triplex 2) e "30 anos" (Gothic 2), na vertical (`VERT_DIR`, lidos de baixo para cima), em preto, em x = 270 e 290.
- "SCORE :" em (20, 180) e "RECORD:" em (20, 191), fonte padrão, preto.
- Valores com `%07.0f` em (100, 180) e (100, 191), pretos sobre uma barra vermelha.
- Nome do recordista em (190, 191): verde, ou amarelo com o tiro duplo (`setcolor(powered_up * 2 + 1)`).
- Vidas: `bar(170, 162, 260, 178)` e um desenho da vida extra a cada 16 pixels, com `OR_PUT` sobre o vermelho. Com o OR, o verde do desenho vira amarelo (1 OR 2 = 3), e o ícone aparece **amarelo e vermelho**.

Detalhes do original:
- O placar **só é escrito quando muda** (`score_changed`). No começo da partida, os campos de valor ficam vazios até o primeiro ponto.
- O indicador de vidas é redesenhado a cada passo do inimigo. Quando a última vida se perde porque um inimigo chegou ao chão, o laço termina sem redesenhar, e o indicador fica mostrando **1 vida** na tela de GAME OVER (dá para ver nas capturas do DOSBox).

## No Master System: 256×192

A área de jogo cabe **sem redução** (231×151 pixels), então fica **1:1**, como no ZX:
- todas as coordenadas do jogo são as do original;
- a física, as distâncias de colisão e as velocidades ficam idênticas.

O que muda é o espaço em volta: sobram 16 pixels à direita (em vez de 79) e 32 embaixo (em vez de 39).

### Layout proposto (em células de 8×8; 32 colunas × 24 linhas)

```
col: 0 1 ............................ 29 30 31
lin 0  R R R R R R R R R R R R R R R R R R R | T T |
lin 1  R . . . . . . . . . . . . . . . . . . | T T |
 ...   R .    área de jogo, preta          . | T T |   T = textos verticais
lin 19 R . . . . . . . . . . . . . . . . . . | T T |       (16 px de largura)
lin 20 R R R R R R R R R R R R [vidas 2x2 x5]  | T T |
lin 21 R R R R R R R R R R R R [  (x 160-239) ]| T T |
lin 22 R R SCORE :  0000000  R R R R R R R R R | T T |
lin 23 R R RECORD:  0005000  ROB R R R R R R R | T T |
```

| Elemento | Original | Master System |
|---|---|---|
| Área de jogo | (10,10)–(240,160) | (8,8)–(239,159): células 1–29 × 1–19 |
| Vidas | x 170–260, y 162–178 | x 160–239, y 160–175 (5 ícones de 2×2 células) |
| "SCORE :" e valor | (20,180) e (100,180) | (16,176) e (80,176) |
| "RECORD:" e valor | (20,191) e (100,191) | (16,184) e (80,184) |
| Nome | (190,191) | (152,184) |
| Textos verticais | x = 270 e 290, quase toda a altura | x = 240–255 (2 colunas), empilhados |

A área de jogo começa 2 pixels antes do original (8 em vez de 10) para ficar alinhada às células, assim a borda vermelha não "invade" tiles da área de jogo. Os objetos nunca chegam a essas colunas extras: a nave vai de x = 10 a 239.

### Textos verticais

- **Problema:** no PC, os dois textos ocupam ~40 pixels de largura lado a lado. Aqui só há 16.
- **Proposta (H1):** pré-desenhar os dois com as fontes originais (Triplex e Gothic), girados, com 16 pixels de "altura de letra", **um em cima do outro** na faixa direita (ver as variantes A e B nas decisões, abaixo). É como o ZX fez, mas com as fontes da Borland em vez da 6×8.
- **Alternativas:**
  - **H2:** só "ETE LAURO GOMES" na vertical, e "30 anos" na horizontal, embaixo, à direita das vidas.
  - **H3:** tirar os textos da lateral e alargar a área de jogo. Isso muda as coordenadas, e não é recomendado.

Antes do código, posso gerar uma **imagem de prova (mockup)** de H1 e H2 em 256×192, para você comparar.

### Overscan

Em alguns televisores de tubo, as bordas da imagem ficam escondidas. Os textos da última linha (RECORD) e das colunas 30–31 podem ficar parcialmente cortados nesses aparelhos. Muitos jogos comerciais de Master System usam a tela inteira, e os emuladores mostram tudo. Se for um problema, dá para subir o placar uma linha, apertando as vidas.

## Como cada parte é atualizada

| Parte | Tiles | Atualização |
|---|---|---|
| Moldura, textos fixos | Pré-desenhados (tela estática) | Uma vez, em `hud()` |
| Números do placar | 11 tiles (0–9 e espaço), preto sobre vermelho | Quando `score_changed`: 14 entradas do mapa de nomes |
| Nome | Letras com a cor 5 da paleta (doc 04) | Ao escrever, e a cor 5 vira verde ou amarelo |
| Vidas | 4 tiles do ícone (amarelo e vermelho, como o `OR_PUT` deixa) + vermelho | A cada passo, como no original: 20 entradas do mapa |
| Área de jogo | Tile preto + reserva dinâmica (doc 02) | Laser e explosão |
| "GAME OVER" / "PARABENS !" / "Entre seu nome :" / "Aperte qualquer tecla p/ recomecar..." | Pré-desenhados com a fonte original | Colocados sobre a área de jogo no fim da partida, nas mesmas posições (é 1:1) |

As mudanças no mapa de nomes ficam numa fila em RAM e são enviadas no VBlank.

## Decisões

- **H: H1**, com mockup antes do código. As imagens estão em [`mockups/`](mockups/):

  ![Comparação do HUD](mockups/hud-comparacao.png)

  - `hud-original.png`: o `hud()` do DOS desenhado pelo script com as fontes `.CHR` originais (confere com as capturas do DOSBox), e uma cena de exemplo;
  - `hud-h1-a.png`: **"ETE LAURO GOMES" embaixo e "30 anos" em cima**. Como o texto vertical é lido de baixo para cima, a leitura fica na ordem certa ("ETE LAURO GOMES 30 anos"), como no original, em que o "ETE" começa embaixo;
  - `hud-h1-b.png`: a ordem inversa, como estava descrito acima.
  - Nos dois, as letras têm metade do tamanho 1 do BGI na altura (cabem nos 16 pixels da faixa) e 9/20 no comprimento (os dois textos cabem nas 192 linhas). A recomendação é a **H1-A**.
- **H4: manter** o placar vazio até o primeiro ponto e o indicador com "1 vida" no GAME OVER.
