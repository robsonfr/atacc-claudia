# 04. Textos e fontes

## O original

O jogo usa 5 fontes do BGI:

| Fonte | Onde aparece |
|---|---|
| **DEFAULT** (8×8, bitmap) | Placar, instruções, personagens, título, "Entre seu nome" |
| **TRIPLEX** (`TRIP.CHR`, vetorial) | "ETE LAURO GOMES" (tamanho 3), "ATAC-C" (5), "APRESENTAM ..." (3), "Selecione a velocidade" (1), "GAME OVER"/"PARABENS !" (4), texto vertical do HUD (2) |
| **GOTHIC** (`GOTH.CHR`) | "30 anos" (8), nomes dos autores (2), "Escolha a dificuldade" (4), "1. Facil"/"2. Dificil", "30 anos" vertical do HUD (2) |
| **SANS SERIF** (`SANS.CHR`) | "Pressione qualquer tecla..." da tela de personagens (1) |
| **SMALL** (`LITT.CHR`) | "Aperte qualquer tecla p/ recomecar..." (3) |

A tela tem 320 pixels de largura, e a fonte padrão de 8 pixels cabe **40 colunas**. Vários textos usam as 40, e alguns até passam: "ATAC-C(c) Todos os direitos reservados..." tem 41 caracteres, e o BGI simplesmente não desenha o último.

## O desafio no Master System

- A tela tem 256 pixels: com 8 pixels por letra, cabem só **32 colunas**.
- Não há bitmap para desenhar as fontes vetoriais em tempo de execução, e nem faria sentido: o Z80 levaria segundos para traçar um título.

## Proposta

### 1. Fontes vetoriais: pré-desenhadas com os arquivos `.CHR` originais

- Um script Python lê os `.CHR` do diretório `original/` e desenha os traços como o BGI faz: a tabela de escalas e a linha de base do `TOP_TEXT` já foram descobertas no port de Android e conferidas no DOSBox.
- O resultado vira tiles, por tela (doc 02).
- **Escala:** as telas foram desenhadas para 320 colunas, então os textos são desenhados com **0,8 da largura** (320 → 256) e com a altura original. As fontes vetoriais aceitam qualquer escala (o BGI tem o `setusercharsize` para isso), então o traço continua fino e nítido, sem a "serrilha" de uma imagem reduzida.
- Num televisor, o pixel do Master System é mais largo que o do CGA em 320 colunas. Com 0,8 na horizontal, o texto ocupa **a mesma fração da largura da tela** que no PC, e a aparência fica muito próxima.

Exemplos:

| Texto | Original | Master System |
|---|---|---|
| "ETE LAURO GOMES", Triplex 3 | 220×25 px em x = 40 | ~176×25 px em x = 32 |
| "30 anos", Gothic 8 | ~285×65 px em x = 20 | ~228×65 px em x = 16 |
| "ATAC-C", Triplex 5 | centralizado | centralizado, 0,8 da largura |

### 2. Fonte padrão nas telas cheias de texto: 6×8

As telas de instruções, personagens e título têm linhas de até 40 caracteres. Há duas saídas:

| Opção | Como fica | Prós | Contras |
|---|---|---|---|
| **A. Fonte 6×8** (a do C-BIOS, a mesma dos ports de MSX, ZX e CoCo) | 40 colunas em 240 pixels, **com as mesmas quebras de linha e posições do original** (x × 0,8) | Tela idêntica em layout; ninguém precisa reescrever o texto | Como 6 não divide 8, as letras atravessam os tiles. Cada tela vira uma "imagem" pré-desenhada. A tela de instruções usa **296 tiles únicos** (calculado), dentro do limite |
| B. Fonte 8×8 do BGI, em 32 colunas | Texto quebrado de novo em 32 colunas | Usa os desenhos originais das letras do BGI | As instruções ocupam 24 linhas, a tela inteira, sem margem (ruim em TV com overscan); muda o layout |

**Recomendado: A** para as telas cheias.

### 3. Fonte padrão 8×8 do BGI onde cabe 1:1

A área de jogo fica 1:1 com o original (doc 07). Nela e no HUD, os textos em fonte padrão cabem sem redução e usam a **fonte 8×8 original do BGI**, já extraída do `CGA.BGI` no port de Android (mais os caracteres abaixo de 40h, redesenhados da ROM do PC):
- "SCORE :";
- "RECORD:";
- os números;
- o nome do recordista;
- "Entre seu nome :".

São só ~60 tiles, alinhados às células, então dá para escrever em tempo de execução como num modo texto: cada letra é um tile.

### Textos que mudam durante o jogo

| Texto | Cores | Como |
|---|---|---|
| Placar e recorde (`%07.0f`) | preto sobre vermelho | 11 tiles (0–9 e espaço) já nessas cores |
| Nome do recordista | verde **ou** amarelo sobre vermelho (`setcolor(powered_up*2+1)`) | Os tiles usam o índice 5 da paleta, e o jogo troca a cor 5 entre verde e amarelo. Um só conjunto de letras serve às duas cores |
| "Entre seu nome :" e o nome digitado | cor do original sobre preto | Tiles da fonte 8×8 |

Todos os outros textos (títulos, menus, "GAME OVER", "PARABENS !", "Aperte qualquer tecla p/ recomecar...") são **pré-desenhados** com a fonte original e a cor original.

### Acentos

O original não usa acentos (escreve "Facil", "Medio", "e'"), e o port mantém os textos exatamente como estão.

## Textos que citam o teclado do PC

Alguns textos falam de teclas que o Master System não tem:
- na tela de instruções: "Aperte <ALT> p/ atirar", "Utilize tambem as teclas SHIFT para se mover";
- em outras telas: "Pressione qualquer tecla", "Aperte qualquer tecla p/ recomecar...".

Os ports de MSX e ZX mantiveram os textos originais, porque lá existem teclas. Aqui só há o joypad.

## Decisões

- **T1: A.** As telas cheias usam a fonte 6×8, com o layout e as quebras de linha do original.
- **T2: adaptar ao joypad**, priorizando a clareza. A proposta de textos, mantendo o comprimento das linhas para não mudar o layout:

  | Original | Master System |
  |---|---|
  | " de longo alcance. Aperte <ALT> p/ " | " de longo alcance. Aperte <1> p/ " |
  | "atirar. Utilize tambem as teclas" | "atirar. Utilize tambem o direcional" |
  | "SHIFT para se mover.Se destruir o" | "para se mover. Se destruir o" |
  | "Pressione qualquer tecla para comecar..." | "Pressione um botao para comecar..." |
  | "Pressione uma tecla para seguir..." | "Pressione um botao para seguir..." |
  | "Pressione qualquer tecla..." / "Pressione qualquer tecla" | "Pressione um botao..." / "Pressione um botao" |
  | "Aperte qualquer tecla p/ recomecar..." | "Aperte um botao p/ recomecar..." |
  | "Aperte qualquer tecla para iniciar" (tela do DOS) | "Aperte um botao para iniciar" |

  "<1>" segue o estilo do "<ALT>" original e é o nome do botão impresso no controle do Master System (botões "1" e "2"). O resto do texto fica igual, inclusive os erros de digitação do original (como "Aguarge").
- **T3: sim.** A fonte 8×8 original do BGI fica no HUD e na área de jogo, e a 6×8 nas telas cheias.
