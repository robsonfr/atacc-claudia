# 08. Laço do jogo e regras

Este é o coração do `main()` original. A proposta é reproduzir **as mesmas regras, números e ordem de operações**, trocando só o que depende do PC.

## Início da partida

| Variável | Valor | Observação |
|---|---|---|
| `ship_x` | 152 | Nave em y = 144 |
| `lives` | 5 | É o indicador de vidas: o número de inimigos que ainda podem passar |
| `score`, `enemy_count`, `powered_up`, `dr_*` | 0 | |
| `br_record` | 0 | |
| `record` / `r_name` | 5000 / "ROB" | Só na primeira partida; entre partidas, o recorde fica na RAM |

## Uma "onda" (um inimigo)

1. `srand(time(NULL))`. O gerador é ressemeado com o **relógio em segundos** a cada inimigo (ver "Acaso", abaixo).
2. `enemy_center = rand() % 214 + 10`, entre 10 e 223.
3. **Sorteio de itens**, um de cada vez e só se nenhum estiver caindo:

   | Item | Chance no fácil | Chance no difícil |
   |---|---|---|
   | Vida extra | 100/1000 = 10% | 50/1000 = 5% |
   | Power Up (P) | 200/1000 = 20% | 100/1000 = 10% |
   | Bônus (B) | 200/1000 = 20% | 100/1000 = 10% |

   O x do item é `rand() % 214 + 10`, sorteado de novo enquanto for igual a `enemy_center`, e o y começa em 14.
4. **O inimigo desce**: `enemy_y` vai de 10 a 128, de 1 em 1 (até 119 passos), enquanto não for atingido. Em cada passo:
   - `enemy_x = cos(enemy_y × 4°) × 20 + enemy_center`, limitado entre 11 e 224;
   - **tiro do inimigo** (só no difícil): 5% de chance por passo enquanto `e_y ≤ 112` (doc 09);
   - **itens** descem 1 pixel por passo, e somem ao chegar em y = 128;
   - **controle**: esquerda (x > 10) ou direita (x < 224) move 1 pixel. Os dois juntos não movem;
   - **tiro do jogador**: enquanto o botão estiver apertado, um tiro **a cada passo** (doc 09);
   - **vidas** são limitadas a 5 e o indicador é redesenhado;
   - **placar** reescrito se mudou;
   - espera `velocity` (60, 30 ou 10 ms; doc 13).
5. Se o inimigo chegou ao fim sem ser atingido: `powered_up = 0` (**perde o tiro duplo**), `lives--` e o inimigo é apagado.
6. Repete enquanto `lives > 0` e `enemy_count < 50`.

## Pontuação

| Acerto | Pontos | Efeito |
|---|---|---|
| Inimigo | 100 | `enemy_count++`; a onda termina |
| Power Up (P) | 50 | `powered_up = 1` (tiro duplo) |
| Bônus (B) | 1000 | |
| Vida extra | 500 | `lives += 3` (limitado a 5 no passo seguinte) |

**Recorde:**
- quando `score > record`, o nome vira "HI " na hora e `br_record = 1`;
- o nome digitado no fim vale para o recorde novo;
- o recorde é só da memória: no Master System, some ao desligar, como no PC.

## Fim de jogo

- 50 inimigos: "PARABENS !". Fim das vidas: "GAME OVER". Os dois em Triplex 4, vermelho, centrados em (125, 75).
- Se bateu o recorde: "Entre seu nome :" em (24, 136) e entrada do nome (doc 11).
- "Aperte qualquer tecla p/ recomecar..." (Small 3, verde) em y = 150, e espera.
- **O original termina aqui e volta ao DOS**, apesar do texto. Todos os ports anteriores voltam à **escolha de velocidade, mantendo o recorde**. Num console, sair não existe, então a proposta é fazer o mesmo.

## O que muda na implementação

### Ponto flutuante → inteiros

O original usa `float` em `score`, `record`, `enemy_y`, `enemy_x` e nas posições y dos itens. O Z80 não tem ponto flutuante e a emulação seria lenta.

| Original | Master System | Exatidão |
|---|---|---|
| `enemy_y`, `*_y` (float, passos de 1.0) | inteiros | exata: só recebem valores inteiros |
| `cos(enemy_y × 4/57,29…) × 20` | tabela de 119 valores em **ponto fixo 8.8**, gerada no PC | exata para o desenho (truncado como no `putimage`) e para as distâncias de `shoot()`, que dependem da parte fracionária (doc 09) |
| `score`, `record` (float) | inteiro de 32 bits | exata: só somas de inteiros; `%07.0f` vira 7 dígitos com zeros à esquerda |
| `cos`/`sin` da explosão | tabela de deslocamentos (doc 10) | exata |

### Acaso

O original:
- usa o `rand()` do Turbo C, um gerador congruencial: `semente = semente × 22695477 + 1`, devolvendo os bits 16 a 30;
- chama `srand(time(NULL))` **a cada inimigo**, com a hora em segundos.

**Consequência curiosa:** se o jogador abate um inimigo em menos de 1 segundo, a onda seguinte começa com a **mesma semente** e o inimigo novo aparece na **mesma coluna**, com os mesmos sorteios de itens.

O Master System não tem relógio. A proposta:
- usar **o mesmo gerador do Turbo C** (as probabilidades e o "jeito" do acaso ficam iguais);
- trocar `time(NULL)` por "segundos desde que o jogador apertou o primeiro botão" (quadros ÷ 60 ou ÷ 50), somados a uma semente tirada do tempo que ele levou para apertar. Isso preserva a curiosidade do mesmo segundo.

**Na implementação:** o `rand()` do Turbo C é exato (conferido contra o Python) e decide tudo que é regra: a coluna do inimigo, os itens e os tiros do inimigo. A multiplicação de 32 bits é feita em assembly com tabelas (~900 ciclos). As cores aleatórias do laser e da explosão e as frequências dos bipes usam um gerador rápido à parte (doc 12), porque são só ruído visual e sonoro.

O ZX usou o contador de quadros, que muda a cada 1/50 s, e a curiosidade se perdeu.

### Variáveis que o original nunca lê

`hit_ship`, `unused_f`, `unused_i` e `laser_hit` fora do tiro do inimigo não têm efeito e não entram no port.

### O bug do `setcolor(16)`

No fim da explosão, `setcolor()` recebe 16 em vez da cor salva (doc 10). No jogo, não há efeito visível: o laser salva e restaura a cor, e o placar define a cor antes de escrever. Como no port as cores não são "estado global", o bug simplesmente não existe.

## Decisões

- **R1: sim.** Depois do fim de jogo, volta para a escolha de velocidade, mantendo o recorde.
- **R2: sim**, para começar: o acaso é ressemeado com os "segundos" a cada inimigo, como o `srand(time(NULL))`. Mais tarde, pode entrar uma opção no menu para escolher entre esse comportamento e o acaso contínuo.
