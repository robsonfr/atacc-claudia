# 13. Tempo e região

## O original

- A velocidade do jogo vem de `delay(velocity)` no fim de cada passo do inimigo: **60, 30 ou 10 ms** (lento, médio, rápido).
- O tempo total de um passo é esse atraso **mais** o trabalho do passo. Num XT, só o `cos()` emulado (sem coprocessador) já custava alguns milissegundos.
- Nas animações (laser, revelação), os bipes de 1 ms dão o ritmo.
- Ou seja, o ritmo real dependia da máquina. Num 386 ou num DOSBox rápido, o jogo fica mais ágil que num XT.

## No Master System

### O relógio: o quadro de vídeo

O VDP gera uma interrupção a cada quadro: **60 por segundo** nos consoles NTSC e PAL-M, **50** nos PAL. É o relógio natural do console, e também o momento certo para atualizar sprites e tiles (VBlank).

O passo do inimigo passa a durar **um número fixo de quadros**, contado desde o início do passo. Assim, o trabalho do passo (inclusive um tiro) entra no tempo, como no ZX.

| Velocidade | Original | 60 Hz (Brasil, EUA, Japão) | 50 Hz (Europa) |
|---|---|---|---|
| 1. Lento | 60 ms | 4 quadros = 67 ms | 3 quadros = 60 ms |
| 2. Médio | 30 ms | 2 quadros = 33 ms | 2 quadros = 40 ms |
| 3. Rápido | 10 ms | 1 quadro = 17 ms | 1 quadro = 20 ms |

Descida completa de um inimigo (119 passos), sem tiros:

| Velocidade | 60 Hz | 50 Hz | ZX (50 Hz, referência) |
|---|---|---|---|
| Lento | 7,9 s | 7,1 s | 7,1 s |
| Médio | 4,0 s | 4,8 s | 4,8 s |
| Rápido | 2,0 s | 2,4 s | 2,4 s |

O "rápido" não pode ficar abaixo de 1 quadro, porque é a menor unidade que a tela mostra. Fica entre o "rápido" de um XT e o de um PC rápido.

### Esperas curtas: em ciclos

O `delay(1)` dos bipes é curto demais para quadros. Ele vira uma **espera calibrada em ciclos do Z80** (~3.580 ciclos por milissegundo). A diferença de clock entre o NTSC (3,58 MHz) e o PAL (3,55 MHz) é de 1%, e pode ser ignorada.

### Detectar 50 ou 60 Hz

- O programa conta quantas linhas o VDP percorre num quadro, pela porta 7Eh: **262 no NTSC/PAL-M** e **313 no PAL**.
- Com isso, escolhe a tabela de quadros acima e o tempo das animações.
- A alternativa seria assumir 60 Hz sempre. Na Europa, o jogo ficaria 17% mais lento.

### Brasil (Tec Toy)

- O Master System da Tec Toy usa **PAL-M**: 60 Hz e 525 linhas, com o tempo do NTSC e só a codificação de cor diferente.
- Para o programa, é igual ao console americano, e a detecção acima diz "60 Hz".
- O cabeçalho do cartucho vai marcado como **"Export"** (região 4), aceito pelas BIOS americana, europeia e brasileira. O console japonês não confere o cabeçalho.

### Compatibilidade com outros consoles

- **Mega Drive** com o adaptador (Power Base Converter / Master System Converter da Tec Toy): o VDP do Mega Drive tem o modo 4. O port não usa nada que ele não tenha (nada de modos de 224/240 linhas nem do "zoom" de sprites), então deve funcionar. Vou testar no emulador.
- **Game Gear:** tela de 160×144, e não está nos planos.

## Decisões

- **TEMPO1: sim**: 4, 2 e 1 quadros por passo.
- **TEMPO2: assumir 60 Hz** por enquanto, sem detecção.
  - Correção de sentido: num console PAL (50 Hz), com as mesmas contagens de quadros, o jogo roda **mais devagar**, a 50/60 ≈ 83% da velocidade (cerca de 17% mais lento), não mais rápido. A música da PSGlib também, se for tocada no VBlank.
  - Os consoles brasileiros (PAL-M) e americanos são de 60 Hz e não são afetados. A detecção pode entrar depois, se você quiser atender os europeus.
