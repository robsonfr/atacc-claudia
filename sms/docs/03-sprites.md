# 03. Sprites: nave, inimigo e itens

## O original

- O `ATAC-C.BMP` tem 5 blocos de `getimage()` de 16×16 pixels (70 bytes cada): **nave**, **inimigo**, **Power Up (P)**, **vida extra** e **bônus (B)**. Os pixels usam 2 bits (cores 0–3 da paleta CGA).
- Os objetos são desenhados com `putimage(..., XOR_PUT)`: desenhar de novo no mesmo lugar apaga. Mover é "apaga na posição velha, desenha na nova".
- Posições no jogo:
  - nave em y = 144, x de 10 a 224;
  - inimigo em y de 10 a 128, x de 11 a 224;
  - itens em y de 14 a 128, x de 10 a 223.

![Os 5 desenhos](../../docs/sprites.png)

## No Master System

O VDP mostra sprites de **8×8** ou **8×16** pixels, com até 15 cores mais o transparente. Um objeto de 16×16 é feito com **2 sprites de 8×16 lado a lado**, usando o modo 8×16 (registrador 1, bit SIZE). Cada sprite 8×16 usa dois tiles seguidos (o de cima tem número par).

| Desenho | Tiles na VRAM (área dos sprites) | Sprites por objeto |
|---|---|---|
| Nave | 4 tiles | 2 |
| Inimigo | 4 tiles | 2 |
| Power Up | 4 tiles | 2 |
| Vida extra | 4 tiles | 2 |
| Bônus | 4 tiles | 2 |
| **Total** | **20 tiles (640 bytes)** | |

**As cores ficam idênticas às do PC.** A paleta dos sprites usa 1 = verde, 2 = vermelho, 3 = amarelo (doc 02), e os bits do `ATAC-C.BMP` são convertidos direto, sem perda. É a primeira versão, depois do Android, a mostrar os desenhos com as cores originais.

A conversão é feita por um script Python no PC, que lê o `original/ATAC-C.BMP` (como os scripts dos outros ports) e gera os tiles no formato do VDP.

### Limite de 8 sprites por linha

No jogo, há no máximo **3 objetos ao mesmo tempo**:
- a nave;
- o inimigo;
- **um** item: o original só sorteia um item novo quando nenhum outro está caindo (`!dr_powerup && !dr_bonus && !dr_oneup`).

Isso dá 6 sprites, mesmo que os três fiquem na mesma altura. **Não há risco de cintilação** (o "flicker" de muitos jogos de Master System). Na abertura, aparecem só a nave e o inimigo.

### Tabela de sprites (SAT)

- Para cada sprite: y, x e número do tile.
- O VDP mostra o sprite **uma linha abaixo** do y gravado, então o programa grava y − 1.
- O valor y = D0h encerra a lista. O programa mantém uma cópia da SAT em RAM e a envia inteira no VBlank (192 bytes, rápido).
- Um objeto escondido (item que não está caindo, nave depois de perder a última vida) recebe y fora da tela.

## O que muda em relação ao XOR

| Situação | Original (XOR no bitmap) | Master System (sprites) |
|---|---|---|
| Mover um objeto | Apaga e redesenha com XOR | Só muda x/y na SAT |
| Dois objetos se sobrepõem | As cores se misturam (XOR) | O sprite de número menor fica na frente |
| Laser passa por um objeto e é apagado com `line(..., 0)` | O apagamento abre um "risco" preto no objeto. Quando o objeto se move, o XOR deixa **pixels soltos** para trás | O laser fica no fundo, na frente dos sprites (doc 02); ao apagar, o objeto reaparece inteiro e não sobra resto |
| Explosão (`bar` preto) sobre um item vizinho | Abre um buraco que vira resto ao mover | O item continua inteiro |

Os "restos" do XOR são um efeito colateral, não uma regra do jogo. Eles também não alteram as colisões de forma relevante: um pixel solto no caminho do laser poderia, raramente, contar como acerto. A proposta é **não imitar** esses restos.

### Alternativa (não recomendada): XOR em software no fundo

Também é possível desenhar os objetos como pixels na reserva de tiles, com XOR, reproduzindo os restos.

- **Custo:**
  - cada objeto ocupa até 9 células;
  - cada movimento reescreve 9 tiles duas vezes (~576 bytes de VRAM por objeto por passo);
  - a reserva teria de crescer para ~150 tiles (2,4 KB de RAM);
  - e os restos acumulados podem esgotá-la.
- **Resultado:** a mesma aparência "monocromática por célula" de outros ports, mais lenta, para reproduzir um defeito visual.

## Na tela de personagens e no indicador de vidas

Nessas telas, os desenhos não se movem:
- em `instructions()`, os 5 desenhos aparecem com `COPY_PUT`;
- no HUD, o indicador de vidas usa a vida extra com `OR_PUT`.

Por isso entram como **tiles do fundo**, pré-desenhados na imagem da tela (doc 06 e doc 07). Assim não gastam sprites nem esbarram no limite de 8 por linha: o indicador tem até 5 vidas lado a lado, o que daria 10 sprites.

## Perguntas

- **S1.** Confirma sprites de hardware sem os restos do XOR (recomendado)? A alternativa é o XOR em software.
