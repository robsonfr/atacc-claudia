# 09. Laser e colisão

Esta é a parte mais delicada do port. No original, **a colisão é decidida lendo a tela** (`getpixel`), e o Master System não deixa ler pixels: não há bitmap.

## O original

### `draw_laser(x, y_ini, y_fim, passo, som)`

Desenha um raio vertical de 2 pixels de largura (colunas x e x+1) e devolve 1 se **algum pixel aceso** foi encontrado no caminho.

```
para y = y_ini + 8 até y_fim (passo -1 sobe, +1 desce):
    repete 2 vezes (k = 0, 1):
        se tiro duplo: testa e pinta com cor aleatória (ship_x+3, y) e (ship_x+12, y)
        se y ainda não passou de y_ini: testa e pinta com cor aleatória (x+k, y)
        se som: bipe de 1 ms em 300..799 Hz
apaga com linhas pretas: colunas x e x+1 de y_ini a y_fim (e as do tiro duplo)
```

### Quem chama

| Chamada | Onde | Caminho |
|---|---|---|
| `shoot()` | jogador aperta o botão | `draw_laser(ship_x+7, 144, alvo, -1, 1)`: sobe de y = 152 até o alvo; a coluna central só a partir de y = 144 (a ponta da nave) |
| tiro do inimigo | difícil, 5% por passo | `draw_laser(enemy_x+7, e_y+16, 150, +1, 1)`: desce de e_y+24 até 150, com o tiro duplo desligado |
| abertura | cenas 1 e 3 | doc 05 |

### `check_collision()`: até onde o tiro sobe

Devolve o y do objeto **mais alto** entre o inimigo e o item que estiver caindo. O laser sobe até a parte de cima desse objeto.

### `shoot()`: o que foi atingido

1. Calcula as distâncias horizontais entre a nave e cada objeto:
   - `dist[k] = |(ship_x + 8) − (objeto_x + 8)|`, a partir do centro da nave;
   - `dist2[k] = |(ship_x + 3) − (objeto_x + 8)|`, a partir do canhão esquerdo do tiro duplo.
2. Se `draw_laser` encontrou pixel aceso, devolve o **primeiro** objeto, na ordem inimigo → P → B → vida, com `dist ≤ 8` (ou `dist2 ≤ 8` com o tiro duplo).
3. No `switch` de `main()`, um item só conta se estiver mesmo caindo (`dr_* == 1`). As distâncias usam as posições x de itens antigos, que já sumiram.

**Arredondamento:** `abs()` é de inteiro e recebe um `double`, então a diferença é **truncada** antes do módulo. Como `enemy_x` tem parte fracionária (vem do cosseno), a tabela de cosseno do port guarda a fração (ponto fixo 8.8), para o limite "≤ 8" dar exatamente o mesmo resultado.

## Comportamentos do original que viram regra

Estas são consequências do código, não intenções, mas mudam o jogo e por isso o port as mantém.

1. **Com o tiro duplo, todo disparo "acerta alguma coisa".**
   - Para cada y, o laço `k` roda 2 vezes sobre os **mesmos** pixels dos canhões laterais: na 2ª vez, ele lê o pixel que acabou de pintar com cor aleatória (aceso em 3 de 4 casos).
   - Por isso, `draw_laser` devolve 1 praticamente sempre, e o acerto é decidido **só pela distância**: o inimigo é destruído se o centro dele estiver a até 8 pixels do centro da nave **ou** do canhão esquerdo.
   - O canhão direito (x+12) não tem teste de distância próprio. Na prática, a zona de acerto vai de 13 pixels à esquerda até 8 à direita: é **assimétrica**.
2. **Sem o tiro duplo**, é preciso que um pixel aceso cruze as colunas x+7 ou x+8 da nave. O laser sobe até o topo do objeto mais alto: se o item mais alto não estiver na coluna, mas o inimigo (mais baixo) estiver, o laser passa por ele e acerta.
3. **Tiro contínuo:** com o botão apertado, sai um tiro a cada passo do inimigo.
4. **Cada tiro congela o jogo:** a animação do laser tem 2 bipes de 1 ms por pixel de altura. Um tiro de baixo até o topo leva cerca de **0,3 s**, e nesse tempo nada mais se move.
5. **Tiro do inimigo:**
   - começa **8 pixels abaixo** do inimigo (e_y+24) e desce até y = 150, que fica dentro da nave (144–159);
   - "acerta" se encontrou pixel aceso **e** `|ship_x − enemy_x| < 8`;
   - um item cruzando o caminho também faz o laser "encontrar pixel".

## No Master System

### Desenho do laser: a reserva de tiles

- Cada pixel do laser é escrito na reserva de tiles (doc 02), nas células com bit de prioridade, para ficar **na frente** dos sprites, como no PC.
- **Custo por passo:** a cada y, o laser muda **uma linha** (4 bytes) de 1 a 3 tiles. Dá para escrever direto na VRAM durante a imagem, respeitando o intervalo mínimo entre escritas, sem esperar o VBlank. O raio sobe "ao vivo", pixel a pixel, como no PC.
- **Apagar:** os pixels voltam a 0 e os tiles vazios voltam para a reserva. Como os objetos são sprites, eles **reaparecem inteiros** depois do laser (doc 03).

### O `getpixel` sem bitmap

O port responde "este pixel está aceso?" consultando, nesta ordem:

1. **a reserva de tiles**, pela cópia em RAM: pixels do laser (inclusive os que acabou de pintar, o que preserva o comportamento 1) e da explosão;
2. **os objetos ativos** (nave, inimigo, item caindo): se (x, y) cai dentro do quadrado 16×16 de um objeto, consulta a **máscara** do desenho, gerada no PC a partir do `ATAC-C.BMP` (32 bytes por desenho).

O resto da área de jogo é preto, e o laser nunca sai dela, então isso basta para dar **a mesma resposta que o `getpixel` do PC**.

A única diferença está nos casos raros já descritos no doc 03: no PC, dois objetos sobrepostos se anulam no XOR, e restos de XOR podem ser "acertados". Aqui, um pixel coberto por qualquer objeto conta como aceso.

### Som

O bipe de 1 ms vira:
- o canal 0 do PSG com uma frequência aleatória de 300 a 799 Hz;
- uma **espera calibrada de 1 ms** (~3.580 ciclos do Z80);
- o volume no zero.

O tempo do tiro fica igual ao do PC, inclusive o "congelamento" de cerca de 0,3 s (doc 12).

### Desempenho

- Cada passo do laser: até 3 tiles alterados, 2 consultas ao `getpixel` (≈ 200 ciclos cada), 2 bipes de 1 ms.
- O tempo é dominado pelos bipes, como no original. O Z80 tem folga.
- O `rand()` do Turbo C é chamado para cada pixel pintado (≈ 300 vezes num tiro duplo longo). Uma multiplicação de 32 bits no Z80 custa ~1.000 ciclos, então isso soma ~0,1 s por tiro, que cabe dentro do tempo dos bipes. Se for preciso, os bipes encurtam para compensar.

**Na implementação:** a estimativa foi otimista. Em C, o `putpixel` e o `getpixel` custavam mais de 1.000 ciclos cada, e o laser ficava duas vezes mais lento que no PC. Foram reescritos em assembly. As cores dos pixels passaram a vir de um gerador rápido (doc 12), e o apagamento do raio reenvia cada tile uma vez só, em vez de uma linha por pixel. Com isso, cada bipe com seu pixel leva ~1 ms, como no PC.

## Decisões

- **L1: manter tudo**: zona de acerto assimétrica do tiro duplo, tiro contínuo, "congelamento" de ~0,3 s por tiro e a folga de 8 pixels do tiro do inimigo.
