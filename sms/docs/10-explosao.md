# 10. Explosão (`circ_explosion`)

## O original

`circ_explosion(x, y)` tem três fases, todas em volta do centro (x, y):

1. **Anel que cresce:** para r de 0 a 8, 15 pontos a cada 24° com cor aleatória; a partir de r = 3, apaga o anel de raio r − 2. Fica um anel colorido se expandindo.
2. **Limpa a borda:** apaga os anéis de raio 6, 7 e 8.
3. **Quadrados piscando:** para r de 0 a 8, pinta 16 vezes o quadrado `(x−r, y−r)–(x+r, y+r)` com uma cor aleatória (inclusive preto) e depois o pinta de preto. O resultado é um quadrado que pisca e cresce até 17×17, deixando tudo preto.

No fim, **o bug:** a variável `j` guardava a cor atual, mas foi reaproveitada como contador, então o `setcolor()` final recebe 16. Não tem efeito visível (doc 08).

Quem explode:

| Chamada | Centro |
|---|---|
| Inimigo atingido | (enemy_x + 8, e_y + 8) |
| Item atingido | (item_x + 8, item_y + 8) |
| Nave atingida pelo inimigo | (ship_x + 8, 152) |
| Abertura, cena 3 | (160, 48) |

A explosão **não tem som** nem `delay`: dura o tempo que o PC leva para pintar 153 quadrados (9 tamanhos × 17 pinturas), algo como meio segundo num XT.

## No Master System

### Onde desenhar

O quadrado de até 17×17 pixels cobre no máximo 3×3 ou 4×4 células: **até 16 tiles da reserva** (doc 02), com o bit de prioridade, para ficar **na frente** dos sprites.

O original pinta por cima dos objetos. Com sprites, o objeto atingido é **escondido** quando os quadrados o cobrem (o `bar` preto do PC o apaga). Um item vizinho fica intacto (doc 03).

### Fases 1 e 2: anel

- Os 9 × 15 pontos vêm de uma tabela pré-calculada no PC: os mesmos `cos`/`sin` do original, truncados como no `putpixel`.
- Cada raio é um quadro: altera os tiles na RAM e envia os sujos no VBlank (16 tiles × 32 bytes = 512 bytes, que cabem num VBlank).

### Fase 3: quadrados piscando, com a paleta

Repintar 16 tiles 153 vezes seria pesado: 78 KB de escrita na VRAM. O Master System permite um truque barato:

- O quadrado é desenhado **uma vez por tamanho** com a cor de índice **4** da paleta (a "cor da explosão", doc 02).
- Para piscar, o programa só troca **a cor 4** na paleta: 1 byte por troca, em vez de 512.
- Ao mudar o tamanho, redesenha o quadrado maior. No fim, zera tudo e devolve os tiles à reserva.

### Tempo

O original não tem tempo definido: depende da velocidade do PC. A proposta, parecida com o ZX:

| Fase | Quadros (60 Hz) |
|---|---|
| Anel (9 raios) | 9 |
| Quadrados (9 tamanhos × 2 quadros, trocando a cor a cada quadro) | 18 |
| **Total** | **27 quadros ≈ 0,45 s** |

As 16 trocas de cor por tamanho viram 2, uma por quadro: trocar a paleta mais de uma vez por quadro não seria visto, ou criaria faixas na tela.

### Recorte

- No original, a área de jogo vai até x = 240 e y = 160, e a explosão da nave (centro em y = 152) chega a y = 160, ainda dentro dela.
- No Master System, a área vai até x = 239 e y = 159. Os pixels fora dela são **descartados**, para a explosão não apagar a moldura vermelha.

## Som?

O original não toca nada na explosão. O ZX acrescentou ruído. A proposta é ficar **em silêncio**, como no PC, a menos que você prefira usar o canal de ruído do PSG (doc 12).

## Decisões

- **E1: ~0,45 s.**
- **E2: explosão com ruído**, criada para o port (o PC não tinha som aqui). Proposta de desenho do som, usando o canal de ruído do SN76489 e o canal 2 como "controle de altura" do ruído (o registrador de ruído pode seguir a frequência do canal 2, que fica mudo):

  | Fase da imagem | Som |
  |---|---|
  | Anel crescendo (9 quadros) | Ruído branco no volume máximo, com a altura **descendo** rápido (o canal 2 vai de agudo a grave): um "chiado" que vira estrondo |
  | Quadrados piscando (18 quadros) | O ruído acompanha o piscar: forte nos quadros coloridos, quase mudo nos pretos, dando um **crepitar** sincronizado com a imagem. O volume geral cai a cada tamanho |
  | Depois do último quadrado | **Ronco** de ~8 quadros em ruído periódico grave, sumindo aos poucos |

  - A explosão da **nave** (atingida pelo inimigo, e na cena 3 da abertura) usa a mesma receita, uma oitava mais grave e com o ronco mais longo, para o jogador sentir a perda.
  - Os bipes do laser continuam no canal 0, então tiro e explosão nunca disputam o mesmo canal. Durante o jogo não há música, e os canais 2 e 3 ficam livres.
  - É fácil ajustar depois de ouvir no emulador: são tabelas de volume e altura por quadro.
