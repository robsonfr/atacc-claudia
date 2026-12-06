# 12. Som e música

## O original

O som vem só do **PC speaker**, em dois lugares:

| Onde | Como |
|---|---|
| Laser (jogador, inimigo e abertura) | 2 bipes por pixel de altura: `sound(rand() % 500 + 300); delay(1); nosound();` |
| Revelação do "30 anos" | 5 bipes por pixel, iguais aos do laser |

Não há som na explosão, nos menus, no game over, nem música.

## O chip do Master System: SN76489

| Canal | Tipo | Uso proposto |
|---|---|---|
| 0 | Onda quadrada | **Bipes do jogo** (laser, revelação) |
| 1 | Onda quadrada | Livre (música) |
| 2 | Onda quadrada | Livre (música) |
| 3 | Ruído (branco ou periódico) | Livre (música; talvez a explosão, ver doc 10) |

### Bipes

- Frequência: N = 3.579.545 / (32 × f). Para 300 a 799 Hz, N vai de 373 a 140 (10 bits, dentro do limite).
- A frequência sorteada é a mesma do original: `rand() % 500 + 300`, com o mesmo gerador do Turbo C (doc 08).
- Volume: no máximo durante 1 ms e depois mudo (no SN76489, volume 15 é mudo).
- O PC speaker é uma onda quadrada pura, e o SN76489 também: **o timbre é o mesmo**. Só o volume é mais baixo que o do alto-falante do PC, que costumava ser estridente.

**Na implementação:**
- No PC, o resto do laço do laser é desprezível perto do `delay(1)`. No Z80, ele leva quase 1 ms sozinho. Por isso o bipe **não emudece** entre um pixel e outro: o tom só troca de frequência e fica soando, e quem chama emudece no fim do laser. Um atraso curto completa o 1 ms por bipe, e o ritmo fica o do PC.
- Na abertura, o atraso é dispensado, como no ZX, para a duração ficar a decidida em A1.
- A frequência é sorteada por um gerador rápido (xorshift de 16 bits) numa tabela de 256 passos entre 300 e 800 Hz. O `rand()` do Turbo C, com a multiplicação de 32 bits, deixava o laser duas vezes mais lento que no PC. Ele continua sendo usado nas regras (doc 08).

## A sua música

Você está compondo uma abertura chiptune inspirada no thrash metal e no grunge de 1994. Assim que estiver pronta, entra em todas as versões. O que vale saber já para o Master System:

### O que o chip oferece

- **3 vozes de onda quadrada**, sem controle de largura de pulso, com 16 volumes. Para um "riff", costuma-se usar uma voz no baixo e duas na guitarra (com oitavas ou power chords em duas vozes).
- **Bateria no canal de ruído**: chimbal e caixa com o ruído branco, e bumbo com quedas rápidas de frequência num canal de tom ou com o ruído periódico.
- **Distorção:** não há filtro nem distorção. A sensação de peso vem de arpejos rápidos, power chords e volume em "ataque".
- **Chip FM (YM2413):** existe só no Master System japonês e no Mark III com a unidade FM. O Master System brasileiro, o americano e o europeu **não têm**. A proposta é fazer a música no PSG, que todos têm.

### Formato e ferramenta

- A **PSGlib** (parte do devkitSMS, domínio público) toca músicas convertidas de **VGM**, um registro das escritas no chip, gravado por trackers e emuladores.
- Ferramentas que exportam VGM para o SN76489: **Furnace** (gratuito; também tem o AY dos ports de MSX e ZX, o que facilita compor uma vez e adaptar) e **DefleMask**.
- O VGM vira o formato `.psg` com o `vgm2psg` da PSGlib, e entra na ROM.

### Convivência com os bipes

- **Proposta:** a música toca nas telas de **créditos, título e menus**, e para quando a abertura com laser começa ou quando o jogo começa. Os bipes são a "voz" do original e ficam no canal 0.
- **Alternativa:** a música toca também durante a abertura, usando só os canais 1, 2 e ruído. O laser continua no canal 0, e a PSGlib tem uma função para "reservar" canais para efeitos.

## Decisões

- **SOM1: DefleMask, exportando VGM**, primeiro para o SN76489. O caminho: VGM → `vgm2psg` (PSGlib) → `.psg` na ROM.
  - **YM2413 (FM), se você fizer depois:** o jogo pode detectar a unidade FM (Master System japonês, Mark III com FM, e alguns consoles e flash carts modernos) e tocar a versão FM no lugar da PSG. A PSGlib não toca FM, então seria preciso um tocador de VGM para o YM2413 (existem alguns de domínio público na comunidade, e dá para escrever um simples). Fica para quando a versão FM existir.
- **SOM2: créditos, título e menus.** A música para quando o jogo começa. Se a música terminar antes de o jogador avançar, ela recomeça (laço), a menos que você prefira outra coisa ao ouvir.
- **SOM3: bipes iguais aos do PC.**
