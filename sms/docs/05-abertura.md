# 05. Abertura e créditos (`intro()` e `outro()`)

## O original, passo a passo

Antes do modo gráfico, o DOS mostra em modo texto "Aguarge o carregamento dos desenhos...", "Carregamento concluido" e "Aperte qualquer tecla para iniciar".

### `intro()`: preparação invisível

- Escreve "ETE LAURO GOMES" (Triplex 3, amarelo) em (40, 10) e guarda os pixels de uma área de 220×25 em `titulo[]`.
- Escreve "30 anos" (Gothic 8, vermelho) em (20, 100) e guarda os pixels de uma área de 305×65, a partir de (10, 120), em `subtitulo[]`.
- Limpa a tela. Nada disso aparece para o jogador.

### `outro()`: a animação

| # | Cena | Detalhes do código |
|---|---|---|
| 1 | **A nave escreve "ETE LAURO GOMES"** | A nave anda em y = 40, de x = 40 a 258. A cada passo, atira para cima (`draw_laser(x+47, 35, 11, -1, 1)`, com bipes), salpica 2×2 pixels aleatórios na coluna do laser e grava ali a coluna do título. O texto vai aparecendo atrás da nave. |
| 2 | **A nave e o inimigo voltam** | Os dois andam juntos para a esquerda, de x = 258 até 152 (nave em y = 40, inimigo em y = 60), sem pausa. |
| 3 | **O inimigo atira na nave** | `draw_laser(160, 58, 39, -1, 1)` sobe do inimigo até a nave, e `circ_explosion(160, 48)` explode **a nave**. Depois, o inimigo é apagado. |
| 4 | **O inimigo revela "30 anos"** | O inimigo anda em y = 100, de x = 3 a 306. Em cada coluna, de baixo para cima, cada pixel recebe 5 cores aleatórias, cada uma com um bipe de 1 ms, antes da cor final. |
| 5 | Espera uma tecla | |
| 6 | **Cortina** | Linhas pretas fecham a tela de cima e de baixo até o meio (y = 100). |
| 7 | **Créditos** | "Robson dos Santos Franca", "Ricardo S. Silva", "e Roger Alvarenga" (Gothic 2, amarelo) e "APRESENTAM ..." (Triplex 3). Espera uma tecla. |
| 8 | **Título** | "ATAC-C" (Triplex 5, vermelho) com duas linhas embaixo, os três textos de direitos (fonte padrão, amarelo) e "Pressione uma tecla para seguir...". Espera uma tecla. |

### Detalhes do original que o port preserva

- Na cena 1, cada coluna do título é gravada **duas vezes**, em x + 47 e x + 48. Por isso, o texto final fica **7 pixels à direita** de onde foi escrito em `intro()`.
- O laço vai de h = 25 a 1: a linha de cima (h = 0) nunca é gravada, e a "linha 25" lê o primeiro pixel da coluna seguinte. Na cena 4 acontece o mesmo com x = 65.
- O script que gera os dados vai **reproduzir essas contas**, para a imagem final ser a mesma do PC (reduzida para 256 colunas).

### Duração

| Cena | Original (teórico) | ZX Spectrum (referência) |
|---|---|---|
| 1. ETE LAURO GOMES | 219 passos × ~66 ms de bipes ≈ 15 s | 219 × 3 quadros ≈ 13 s |
| 2–3. Volta e tiro | rápido (sem `delay`) | ~2 s |
| 4. "30 anos" | 304 colunas × 66 pixels × 5 × 1 ms ≈ **100 s** | 304 × 2 quadros ≈ 12 s |

O original, no papel, gastaria mais de um minuto e meio na cena 4. Os ports encurtaram, e a proposta é seguir o ZX.

## No Master System

### Coordenadas

As telas de abertura foram desenhadas para 320 colunas, então todas as posições horizontais são multiplicadas por **0,8**. As verticais ficam iguais: todos os elementos estão acima de y = 186.

| Elemento | Original | Master System |
|---|---|---|
| Nave na cena 1 | x de 40 a 258 | x de 32 a 206 |
| Coluna do laser | x + 47 | (x + 47) × 0,8 |
| "ETE LAURO GOMES" final | x de 47 a 266 | x de 38 a 213 |
| "30 anos" | x de 10 a 314 | x de 8 a 251 |

Há uma etapa por **coluna do Master System** (175 em vez de 219 na cena 1), e o tempo de cada etapa é ajustado para a duração total ficar parecida.

### Os títulos: tiles revelados aos poucos

Os dois títulos são pré-desenhados no PC (doc 04) e guardados na ROM como tiles prontos. A revelação usa uma **"frente" móvel**:

- as células **à esquerda** da coluna atual apontam para os tiles finais (já prontos, com repetidos removidos);
- as células **à direita** apontam para o tile preto;
- só as células da coluna atual (até 4 no "ETE", até 9 no "30 anos") usam **tiles temporários**: o programa copia o tile final mascarando os pixels ainda não revelados e acrescenta o "chuvisco" de cores aleatórias na coluna da frente;
- cada etapa reescreve no máximo 9 tiles (288 bytes) na VRAM, o que cabe com folga num VBlank.

**VRAM nesta tela:** ~300 tiles dos títulos + 9 temporários + 64 da reserva (laser e explosão) ≈ 373, de 448.

### Nave, inimigo, laser e explosão

- A nave e o inimigo são **sprites** (doc 03).
- O laser da cena 1 e o tiro da cena 3 usam a mesma rotina do jogo (doc 09), com bipes, e a explosão da cena 3 também (doc 10).
- A nave explode na cena 3 como no original. Com os sprites, o programa esconde o sprite da nave quando os "quadrados pretos" da explosão a cobrem (no PC, o `bar` preto a apaga).

### Cortina

No PC são 100 linhas pretas desenhadas o mais rápido possível. No Master System há um truque melhor que redesenhar tiles: a **interrupção de linha** do VDP.

- O VDP pode avisar o Z80 numa linha escolhida da tela.
- O programa **desliga a imagem** (só a cor da borda, preta, aparece) do topo até a linha `a`, liga entre `a` e `191 − a`, e desliga de novo até o fim.
- A cada quadro, `a` cresce, e a cortina fecha **pixel a pixel**, sem tocar na VRAM.
- No fim, a tela é limpa e a próxima é montada com a imagem desligada.

Se o truque der problema em algum console ou emulador, a alternativa é fechar de 8 em 8 linhas, apagando linhas inteiras do mapa de nomes.

### Créditos e título

São telas estáticas, pré-desenhadas com as fontes vetoriais e a 6×8 (doc 04), montadas de uma vez com a imagem desligada.

### A tela de "carregamento"

No Master System não há o que carregar, mas a pausa "Aperte qualquer tecla para iniciar" tem uma utilidade: ela **semeia o gerador aleatório** com o tempo que o jogador levou para apertar. Sem relógio, é a única fonte de acaso (como no ZX).

Proposta: uma tela preta simples, com "ATAC-C" e "Aperte um botao para iniciar" na fonte 8×8 do BGI, imitando o modo texto do PC.

## Decisões

- **A1: duração como no ZX** (~13 s para o "ETE LAURO GOMES" e ~12 s para o "30 anos").
  - **Na implementação**, medido no MAME: ~13 s na cena 1 (4,5 quadros por coluna) e ~13 s na cena 4 (3 quadros por coluna, com o "chuvisco" na coluna da frente e um bipe a cada 4 pixels).
- **A3: o botão 2 pula a abertura**, indo direto para a tela de título. O botão 1 não pula, para evitar pulos acidentais.
- **A2: tela inicial imitando o modo texto do DOS**, com o nome do executável original digitado no prompt:

  ```
  C:\>OURGAME.EXE_

   Aguarge o carregamento dos desenhos...
   Carregamento concluido
   Aperte um botao para iniciar
  ```

  - Fonte 6×8 em cinza (a cor do modo texto do PC; o índice 7 da paleta do fundo recebe o cinza AAAAAAh), com o cursor piscando.
  - Uma pequena animação: o prompt aparece, o comando é "digitado" letra a letra, e as mensagens surgem como no DOS. Ao apertar um botão, a abertura começa.
  - As mensagens são as do `printf` do original, inclusive o "Aguarge". Só a última foi adaptada ao joypad (T2).
  - O nome no prompt é o do executável original, `OURGAME.EXE`.
