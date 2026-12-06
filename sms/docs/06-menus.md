# 06. Telas de menu

Depois da abertura, o original segue esta ordem em `main()`: `instructions()` → `speed()` (que chama `level()`) → `story()` → jogo.

## 1. Personagens e valores (`instructions()`)

**Original:**

- "Personagens e valores :" centralizado em y = 10 (fonte padrão, amarelo).
- Os 5 desenhos com `COPY_PUT` em x = 10, y = 40, 60, 80, 100 e 120, cada um com seu texto em x = 40:
  - "Sua Nave";
  - "O Inimigo: 100 pontos";
  - "Power Up: 50 pontos + poder de fogo";
  - "Vida Extra: Mais uma vida";
  - "Bonus: 1000 pontos".
- "Pressione qualquer tecla..." (Sans Serif 1) em y = 160.

**Master System:**

- Tela estática pré-desenhada, com as posições x × 0,8.
- Os desenhos entram como tiles coloridos na própria imagem (não como sprites).
- A frase mais longa ("Power Up: 50 pontos + poder de fogo", 35 caracteres) ocupa 210 pixels na fonte 6×8, a partir de x = 32: cabe.
- Espera um botão.

## 2. Velocidade (`speed()`)

**Original:**

- "Selecione a velocidade" (Triplex 1) em y = 20.
- Opções "1. Lento", "2. Medio" e "3. Rapido" (Triplex 1) em x = 15, y = 40, 60 e 80.
- O jogador digita 1, 2 ou 3. Qualquer outra tecla vale "Medio" (atraso de 30 ms).
- Escreve "Pressione qualquer tecla" em y = 140 e espera.

**Master System:** como não há teclas numéricas, a escolha é feita com um **cursor**.

- Uma seta (ou a opção piscando) marca a escolha atual, começando em "2. Medio" (o padrão do original).
- Cima/baixo move o cursor, e o botão 1 confirma.
- Depois aparece "Pressione qualquer tecla" e o jogo espera um botão, como no PC.

Alternativa sem cursor: botão 1 = Lento, botão 2 = Médio, direcional para cima = Rápido. É mais confusa, e não é recomendada.

A seta é um tile (ou um sprite) de 8×8 em amarelo. O original não tem seta; é o único elemento novo nas telas.

## 3. Dificuldade (`level()`)

**Original:**

- "Escolha a dificuldade" (Gothic 4) em y = 20.
- "1. Facil" em y = 60 e "2. Dificil" em y = 100, em Gothic 4: o `outtextxy` herda a fonte do `puttextcentered` anterior.
- Lê 1 ou 2 (outra tecla vale "Fácil").
- Escreve "Pressione qualquer tecla" (Triplex 1) em y = 140. Repare que **não espera tecla**: a função volta para `speed()`, que volta para `main()`, que chama `story()`. É a tecla seguinte que avança.

**Master System:** o mesmo cursor da tela de velocidade, começando em "1. Facil". O "Pressione qualquer tecla" aparece e a tela segue para as instruções, que é quem espera o botão, como no original.

## 4. Instruções (`story()`)

**Original:**

- "Instrucoes" centralizado no topo, em verde (cor 1).
- 18 linhas de texto, de y = 20 a 148, de 8 em 8 pixels, na fonte padrão, alinhadas pela base (`BOTTOM_TEXT`).
- "B O A   S O R T E   ! ! !" em x = 42, y = 156.
- "Pressione qualquer tecla para comecar..." centralizado em y = 170.

**Master System:**

- Tela pré-desenhada com a fonte 6×8: 40 colunas = 240 pixels, mesmas quebras de linha (opção A do doc 04).
- **296 tiles únicos**, calculados com o texto real, abaixo do limite de 448.
- As posições verticais são as mesmas do original; a última linha termina em y = 170 < 192.
- A cor é a do original (verde, porque `setcolor(1)`).
- O texto cita ALT e SHIFT: ver a pergunta T2 do doc 04.

## Navegação e "Pressione qualquer tecla"

No PC, `wait_key()` aceita qualquer tecla, e **Ctrl-C encerra o jogo** (`closegraph(); exit(0)`).

No Master System:
- qualquer **botão** (1 ou 2) avança. O direcional não, para evitar avanços acidentais;
- não há "sair do jogo": o equivalente é desligar ou apertar Reset (no Master System 1, o Reset reinicia o console).

## Perguntas

- **M1.** Escolha de velocidade e dificuldade por cursor (recomendado), ou outra forma?
- **M2.** O direcional também conta como "qualquer tecla", ou só os botões?
