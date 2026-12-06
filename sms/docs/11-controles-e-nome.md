# 11. Controles e entrada do nome

## O original

| Ação | Tecla | Como é lido |
|---|---|---|
| Mover para a esquerda | SHIFT esquerdo | Byte da BIOS em 0040:0017, bit 1 |
| Mover para a direita | SHIFT direito | Bit 0 |
| Atirar | ALT | Bit 3 |
| Menus | 1, 2, 3 | `getch()` |
| "Qualquer tecla" | qualquer | `getch()`; Ctrl-C sai do jogo |
| Nome do recordista | teclado | `gets()` (até 39 letras; o jogo usa as 3 primeiras) |

Detalhes:
- `keys = byte & 0x0F`, e a nave só se move se o valor for **exatamente** 2 (só o SHIFT esquerdo) ou 1 (só o direito). Com os dois SHIFTs, ou com SHIFT + Ctrl, ela fica parada.
- O tiro é testado à parte (`keys & 8`): dá para andar e atirar ao mesmo tempo.
- O estado é lido **uma vez por passo** do inimigo, não por interrupção.

## No Master System

### Durante o jogo

| Original | Master System |
|---|---|
| SHIFT esquerdo | **Direcional para a esquerda** |
| SHIFT direito | **Direcional para a direita** |
| ALT | **Botão 1** (o botão 2 não atira) |
| Os dois SHIFTs = parado | Impossível na cruz do controle; equivale a soltar |

- A leitura é a da porta DCh, uma vez por passo, como no PC.
- Só o controle 1 é usado. O jogo do PC é para um jogador.
- **Pause:** o botão do console dispara a NMI. O original não tem pausa, mas todo jogo de Master System tem, e o jogador espera por isso. A proposta é **pausar** o jogo no passo seguinte (com um "PAUSA" na tela) e continuar ao apertar de novo. No Master System 2 e em alguns modelos da Tec Toy, o Pause fica no próprio console, como no 1.

### Nos menus

- Doc 06: cursor com cima/baixo e confirmação com o botão.
- "Qualquer tecla" = botão 1 ou 2 (doc 06, pergunta M2).
- O programa espera **soltar** antes de aceitar um novo aperto. Sem isso, um único aperto atravessaria várias telas, porque `getch()` consumia uma tecla por vez e o joypad não tem buffer.

### Entrada do nome

**Original:** "Entre seu nome :" em (24, 136); o cursor do DOS é posicionado com uma sequência ANSI e o `gets()` lê a linha. Só as 3 primeiras letras viram o recorde. Se o nome tiver menos de 3 letras, entram o `\0` e o lixo que estiver em `letra[]`.

**Master System:** sem teclado, um **seletor de letras**, como nos fliperamas:

```
Entre seu nome :  R O B
                  ^
```

| Comando | Efeito |
|---|---|
| Cima / baixo | Troca a letra da posição atual: A–Z, espaço, 0–9, ponto, ! e @ |
| Direita / botão 1 | Confirma a letra e vai para a próxima |
| Esquerda / botão 2 | Volta uma posição |
| Botão 1 na 3ª letra | Termina |

- As 3 posições começam com "A", ou com o nome do recorde anterior, para facilitar.
- O texto fica na fonte 8×8 do BGI (doc 04), na cor do original.
- A letra atual pisca, usando a mesma troca de cor de paleta do nome no HUD.

Os ports de MSX e ZX aceitam até 3 letras digitadas; aqui o efeito é o mesmo.

## Decisões

- **C1: só o botão 1 atira.** O botão 2 não faz nada durante o jogo; na abertura, ele a pula (doc 05).
- **C2: pausa** com o botão Pause do console.
- **C3: seletor de letras** com A–Z, espaço, 0–9, ponto, **"!" e "@"**. Os dois existem na fonte 8×8 do BGI (o "!" e o "@" estão nos caracteres 21h e 40h).
