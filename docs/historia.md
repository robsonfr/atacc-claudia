# ATAC-C: de 1994 a 2026

*A história de um jogo de escola perdido e reencontrado, e de como ele foi reconstruído e levado para seis plataformas.*

![Os sprites originais](sprites.png)

## 1994: o jogo

O **ATAC-C** é um jogo de nave para MS-DOS feito em 1994 por **Robson dos Santos França, Ricardo S. Silva e Roger Alvarenga**, da turma 2º O da área de Processamento de Dados (PD), para comemorar os **30 anos da ETE Lauro Gomes**.

Foi escrito em **Turbo C 2.0**, com a biblioteca gráfica BGI da Borland, para um PC com placa **CGA** (320×200, 4 cores: preto, verde, vermelho e amarelo claros). Rodava até num PC XT, porque o Turbo C emulava o ponto flutuante.

**Como se joga:**
- Um inimigo por vez desce a tela oscilando em cosseno.
- A nave se move com os dois **SHIFTs** e atira com o **ALT**. O teclado era lido direto da memória do BIOS (`0040:0017`).
- Às vezes cai um item: **P** (+50 pontos e tiro duplo), **B** (+1000) ou **vida extra** (+500 e 3 vidas, no máximo 5).
- No modo difícil, o inimigo também atira.
- O jogo acaba quando o indicador de vidas zera (GAME OVER) ou com 50 inimigos destruídos (PARABÉNS).
- O recorde começa em 5000, com as iniciais "ROB".

**A abertura** é uma pequena peça de animação:
1. A nave "escreve" ETE LAURO GOMES com o laser, pixel a pixel, com bipes no PC speaker.
2. O inimigo atira na nave, que explode.
3. O inimigo revela "30 anos" em letras góticas.
4. Uma cortina fecha a tela, e vêm os créditos e o título.

O código-fonte se perdeu com o tempo. Sobraram o executável, `OURGAME.EXE`, e os arquivos que ele usa.

## 2026: o reencontro

Em outubro de 2026, o Robson perguntou ao Claude, o assistente de IA da Anthropic, usando o Claude Code:

> "Eu fiz um jogo em 1994 utilizando C. Se eu passar o binário (.exe) e outro arquivo do jogo, é possível descompilar o jogo e fazer uma versão para micros antigos?"

A resposta foi sim. O Robson criou o repositório `robsonfr/atacc-claudia` e subiu o pacote original, `ourgame.zip`, com:
- `OURGAME.EXE`, o jogo;
- `ATAC-C.BMP`, os desenhos;
- `CGA.BGI`, o driver gráfico da Borland;
- as fontes vetoriais `TRIP.CHR`, `GOTH.CHR`, `SANS.CHR` e `LITT.CHR`.

Daí em diante, o trabalho seguiu um ritmo: o Robson pedia, o Claude fazia, testava em emuladores e abria um pull request, e o Robson revisava e fazia o merge.

## Linha do tempo

| Data | Etapa | Pull request |
|---|---|---|
| 14/10/2026 | Upload dos arquivos originais | — |
| 14/10/2026 | Código C reconstruído a partir do `OURGAME.EXE` | #1 |
| 14/10/2026 | Port para **MSX 1** (cartucho de 32 KB) | #2 |
| 14/10/2026 | Port para **TRS-80 Color Computer** / CP400 (assembly 6809) | #3 |
| 17/10/2026 | O código passa a usar os nomes da engenharia reversa do Robson | #4 |
| 31/10/2026 | Versão para **Android** | #5 |
| 01/11/2026 | Port para **ZX Spectrum 128** com AY | #6 |
| 06/11/2026 | Documentação de projeto do **Master System**, antes do código | #7 |
| 06/12/2026 | Sprites originais em PNG | #7 |
| 06/12/2026 | Decisões do Robson, mockup do HUD e o **port para Master System** | (no branch) |

## Capítulo 1: a reconstrução do código

### Como foi feito

O `OURGAME.EXE` foi desmontado e lido função por função. O código do jogo ocupa cerca de **7,9 KB, em 15 funções**. O resto do executável é biblioteca do Turbo C: a BGI, o `stdio` e o emulador de ponto flutuante.

O resultado, `src/ourgame.c`, é um código C **equivalente em lógica** ao original. Ele compila no Turbo C 2.0 (`tcc -mm ourgame.c graphics.lib`), mas ainda não foi comparado byte a byte com o executável.

O que se descobriu sobre o executável:
- foi compilado no Turbo C 2.0, no modelo **medium** (código far, dados near);
- usa a BGI em CGA 320×200 com a paleta 0 de alta intensidade;
- o `ATAC-C.BMP` **não é um BMP**: são 5 blocos de `getimage()` de 16×16 pixels, com 70 bytes cada (nave, inimigo, Power Up, vida extra e bônus).

### A engenharia reversa do Robson

Três dias depois, o Robson contou que já tinha feito a sua própria engenharia reversa do jogo, no **IDA Pro Free**, e pediu uma comparação. Os dois trabalhos chegaram à mesma lógica, e o Robson pediu para adotar os nomes dele, "que são mais descritivos", e o laço `for` que ele tinha usado.

Desde então, o código e todos os ports usam os nomes do Robson: `intro`, `outro`, `story`, `speed`, `level`, `hud`, `draw_laser`, `comp_cond`, `check_collision`, `circ_explosion`, `shoot`, `ship_x`, `enemy_x`, `powered_up` e os outros.

### Mapa das funções

| Endereço no EXE (seg. 0456h) | Função | O que faz |
|---|---|---|
| 0006 | `main` | Carga, menus e laço do jogo |
| 0BB9 | `instructions` | Tela "Personagens e valores" |
| 0CDA | `puttextcentered` | Escreve texto centralizado |
| 0D28 | `intro` | Desenha e guarda os pixels dos textos da abertura |
| 0E36 | `outro` | Animação de abertura e créditos |
| 12FF | `wait_key` | Espera uma tecla (Ctrl-C sai) |
| 132B | `hud` | Moldura da área de jogo |
| 1415 | `check_collision` | Altura até onde o tiro sobe |
| 153D | `draw_laser` | Raio laser com detecção de colisão por `getpixel` |
| 16EF | `comp_cond` | Condição de parada do laser |
| 171C | `circ_explosion` | Explosão circular |
| 1A34 | `shoot` | Disparo do jogador e o que ele acertou |
| 1B84 | `story` | Tela de instruções |
| 1D96 | `speed` | Menu de velocidade |
| 1E41 | `level` | Menu de dificuldade |

### Curiosidades do código de 1994

A leitura cuidadosa do executável revelou detalhes que nem os autores lembravam. Todos foram mantidos no código reconstruído:

- **O jogo não recomeça.** Ele mostra "Aperte qualquer tecla p/ recomecar...", mas o EXE simplesmente termina, sem nem fechar o modo gráfico. (Na engenharia reversa do Robson, uma opção `-l` fazia o jogo voltar ao menu; os ports seguiram essa ideia.)
- **A cor errada no fim da explosão.** A mesma variável guarda a cor atual e serve de contador, então no fim `setcolor()` recebe 16 em vez da cor salva.
- **O nome do recordista** é lido com `printf("\x1b[18;20f")` e `gets()`. A sequência ANSI só posiciona o cursor se o `ANSI.SYS` estiver carregado.
- **O Ctrl-Z no meio dos desenhos.** O `ATAC-C.BMP` é aberto em modo texto, e o byte 91 do arquivo vale `1Ah` (Ctrl-Z). O `read()` do Turbo C devolve 91 em vez de 350, mas o DOS já leu os 350 bytes para o buffer, e o jogo não usa o valor devolvido. Resultado: os desenhos aparecem completos. A primeira análise dizia que os sprites ficavam cortados; o teste no DOSBox mostrou que não, e a documentação foi corrigida.
- **O tiro duplo sempre "encontra" algo.** O laço testa duas vezes o mesmo pixel que acabou de pintar. Com o Power Up, o acerto passa a depender só da distância até a nave, e a zona de acerto fica torta.
- **O acaso se repete.** O gerador aleatório é reiniciado com a hora, em segundos, a cada inimigo. Se o jogador abate um inimigo em menos de 1 segundo, o próximo aparece **na mesma coluna**.
- **A abertura "infinita".** Pelas contas do código, a revelação do "30 anos" levaria uns **100 segundos** num PC rápido, por causa dos `delay(1)` a cada pixel. Os ports encurtaram esse tempo.

## Capítulo 2: MSX 1

> "Faça o port para o MSX 1"

O primeiro port foi para o **MSX 1**, em C com o SDCC e rotinas de pixel em assembly Z80, num **cartucho ROM de 32 KB**.

![Telas do port para MSX](msx-telas.png)

- A tela é o SCREEN 2 (256×192). A área de jogo manteve as coordenadas originais.
- A nave, o inimigo e os itens viraram **sprites de hardware**. Como cada sprite do MSX 1 tem uma cor só, a nave usa 3 sprites sobrepostos e o inimigo e os itens usam 2.
- A colisão continua sendo "pixel aceso no caminho do laser", olhando o bitmap e as máscaras dos sprites.
- Os bipes do PC speaker foram para o canal A do PSG, com as mesmas frequências aleatórias.
- Testado no **openMSX** com o C-BIOS, com roteiros de teclas e um "piloto automático" que lê as posições na RAM.

## Capítulo 3: TRS-80 Color Computer

> "Depois disso, vamos trabalhar em outro port, desta vez para o TRS Color"

O Robson escolheu o **CoCo 1/2 e os clones brasileiros** (Prológica CP400, Codimex CD-6809), no modo **PMODE 4** (256×192, preto e branco). Este port foi escrito inteiro em **assembly 6809**.

![Telas do port para TRS-80 Color](coco-telas.png)

- Os sprites são desenhados em XOR, como no original, pré-deslocados nas 8 posições de bit.
- O som sai pelo DAC de 6 bits.
- Vem em disquete (`atacc.dsk`), fita (`atacc.cas` e `atacc.wav`, para tocar na entrada de cassete) e binário.
- Como não havia um emulador completo de CoCo disponível, os testes usaram um emulador mínimo escrito para o projeto, com a CPU 6809 de um pacote Python.
- Pelo caminho, apareceram bugs do próprio montador (o asm80): o endereçamento indireto saía codificado errado, e nomes de instruções do 6309 não podiam ser rótulos.

Depois de testar, o Robson comentou:

> "Aliás as versões para MSX e CoCo ficaram excelentes, depois quero conversar com você sobre esses ports."

## Capítulo 4: Android

> "Agora vamos para o próximo pedido: uma versão para Android a partir da versão para DOS"

A versão Android tomou outro caminho: em vez de adaptar, ela **emula o ambiente do PC**. O `ourgame.c` foi traduzido para Java quase linha a linha, sobre uma emulação da BGI do Turbo C. Os arquivos originais (`CGA.BGI`, as fontes `.CHR`, o `ATAC-C.BMP`) vão dentro do app.

![Telas da versão Android](android-telas.png)

- Para conferir a fidelidade, o `OURGAME.EXE` original foi rodado no **DOSBox** e as telas foram capturadas. As telas do Java foram comparadas **pixel a pixel**: a de instruções saiu idêntica, e as outras têm no máximo 0,2% de diferença, por arredondamento nas fontes vetoriais.
- Essa comparação revelou como a BGI desenha as fontes: a tabela de escalas, a linha de base, a centralização, o texto vertical. Esse conhecimento foi reaproveitado depois no Master System.
- O repositório do Google estava bloqueado no ambiente, então o APK foi montado **sem o SDK do Android**: `javac`, o `dx` do Maven Central, um gerador próprio do manifesto binário e o `jarsigner`.
- O APK tem cerca de 55 KB, roda do Android 4.3 em diante e não pede nenhuma permissão.

## Capítulo 5: ZX Spectrum 128

> "Agora vamos para mais um port, desta vez para o ZX Spectrum. Considere o uso de um Spectrum 128 com AY"

![Telas do port para ZX Spectrum](zx-telas.png)

- Em C com o SDCC, em fita (`atacc.tap` e `atacc.wav`).
- Os objetos são desenhados em XOR e **pintam as células de cor** por onde passam: verde para a nave, vermelho para o inimigo, amarelo para os itens. É o jeito de ter cor no Spectrum, onde a cor vale por célula de 8×8.
- O CAPS SHIFT e o SYMBOL SHIFT ficam nos cantos de baixo do teclado, como os SHIFTs do PC.
- Som no AY-3-8912.
- Testado no **Fuse** com as ROMs originais, e com um emulador mínimo para o piloto automático.

O Robson testou e aprovou:

> "Fiz um teste da versão de Spectrum e está ok."

## Capítulo 6: Master System

### Um port diferente

> "Vamos começar um novo port, porém vamos fazer diferente: ao contrário dos ports anteriores que eu já programei em todas as plataformas propostas, eu nunca programei para esta plataforma: Master System. Assim, antes de gerar código para Master, você irá gerar documentação em Markdown para cada elemento do jogo a ser convertido. Depois dessa documentação, eu irei ler, tirar eventuais dúvidas e quando eu der o ok, aí sim você gera o código."

Pela primeira vez, o trabalho começou **pelo projeto, não pelo código**. Foram escritos 15 documentos (`sms/docs/`), um para cada parte do jogo. Cada um explica:
1. como aquela parte funciona no original;
2. o que o hardware do Master System oferece;
3. a implementação proposta;
4. as perguntas que dependiam do Robson.

| # | Documento |
|---|---|
| 01 | Curso rápido do hardware (Z80, VDP, PSG, controle) |
| 02 | Vídeo, tiles e paletas |
| 03 | Sprites |
| 04 | Textos e fontes |
| 05 | Abertura e créditos |
| 06 | Menus |
| 07 | Tela de jogo (HUD) |
| 08 | Laço do jogo e regras |
| 09 | Laser e colisão |
| 10 | Explosão |
| 11 | Controles e entrada do nome |
| 12 | Som e música |
| 13 | Tempo e região |
| 14 | Cartucho, ferramentas e testes |
| 15 | Decisões |

### Os desafios do Master System

- **A boa notícia: as cores.** A paleta do Master System tem as quatro cores do CGA **exatas**. Pela primeira vez, os objetos puderam ser sprites com as três cores originais.
- **A má notícia: não existe bitmap.** O VDP só mostra tiles de 8×8. Não há como acender um pixel solto. O laser e a explosão tiveram de ser desenhados numa **reserva de tiles** que o jogo pega e devolve conforme o efeito passa.
- **A colisão sem tela para ler.** O jogo original decide os acertos lendo a tela (`getpixel`). No Master System, uma função consulta os tiles do laser e os desenhos dos sprites, e responde a mesma pergunta.
- **O placar apertado.** Os textos verticais do HUD ("ETE LAURO GOMES 30 anos") tinham uns 40 pixels de largura no PC e só 16 no Master System.

### As 27 perguntas

O último documento reuniu **27 perguntas**, cada uma com um código e uma recomendação. Antes de responder, o Robson pediu outra coisa:

> "Antes disso, preciso dos gráficos dos sprites do jogo em formato png na resolução original da versão MS-DOS. Você consegue gerar esses gráficos?"

Os cinco sprites foram extraídos do `ATAC-C.BMP` em PNG de 16×16, com fundo preto e com fundo transparente (`docs/sprites/`). Nessa hora se descobriu que a imagem ampliada do README usava a paleta errada do CGA (com ciano, magenta e branco), e ela foi corrigida.

Depois vieram as respostas, todas de uma vez:

| Código | Pergunta | Decisão do Robson |
|---|---|---|
| S1 | Sprites de hardware ou XOR em software? | Sprites |
| T1 | Fonte das telas de texto | Fonte 6×8, com o layout original |
| T2 | Textos que falam em ALT, SHIFT e "tecla" | Adaptar ao joypad, pela clareza |
| T3 | Fonte 8×8 do BGI no HUD | Sim |
| H | Textos verticais do HUD | H1, "mas mostre um mockup antes" |
| H4 | Placar vazio até o primeiro ponto, "1 vida" no GAME OVER | Manter as esquisitices do original |
| A1 | Duração da abertura | Como no ZX, e com um jeito de pular |
| A2 | Tela inicial | Imitar o modo texto do DOS, com o prompt |
| A3 | Pular a abertura | Com o botão 2, "para não pular acidentalmente" |
| M1, M2 | Menus | Com cursor; só os botões contam como "qualquer tecla" |
| R1, R2 | Recomeço e acaso | Voltar ao menu mantendo o recorde; manter a ressemeadura por segundo (talvez uma opção no menu no futuro) |
| L1 | Comportamentos estranhos do laser | "Manter tudo" |
| E1, E2 | Explosão | ~0,45 s, e "explosão com ruído. Seja criativo!" |
| TEMPO1, TEMPO2 | Velocidade | 4/2/1 quadros, assumindo 60 Hz |
| C1, C2, C3 | Controles | Só o botão 1 atira; Pause pausa; seletor de letras, "inclua também se for possível os caracteres ! e @" |
| SOM1, SOM2, SOM3 | Som | DefleMask exportando VGM para o SN76489 (talvez o YM2413 depois); música nos créditos, título e menus; bipes iguais aos do PC |
| K1, K2, K3 | Cartucho e testes | ROM de 128 KB; testes em emuladores e, mais tarde, no **Multicore 2** (FPGA do Victor Trucco); "Não sofra, use o devkitSMS" |

Na pergunta do tempo houve uma correção: o Robson imaginou que, a 60 Hz, o jogo ficaria 17% mais rápido nos consoles europeus (PAL, 50 Hz). Na verdade fica 17% **mais lento**, e ele concordou:

> "E você tem razão: no TEMPO2 na verdade vai ficar 17% mais lento mesmo. Eu tinha pensado o contrário: se fosse trabalhar com o tempo de 50 Hz do PAL, aí sim ele fica 17% mais rápido em NTSC."

### O mockup do HUD

Para a decisão H, foi feito um mockup com as fontes originais da Borland, desenhadas por um script que reproduz a BGI. Havia duas variantes: **H1-A**, com "ETE LAURO GOMES" embaixo e "30 anos" em cima, e **H1-B**, com a ordem invertida. O Robson escolheu a H1-A e mudou o prompt do DOS:

> "H1-A, e no prompt do DOS pode ser OURGAME.EXE"

![Mockup do HUD: original e variantes](../sms/docs/mockups/hud-comparacao.png)

E deu o OK:

> "Pode prosseguir, não se esquecendo de fazer testes com emuladores como o Mednafen. Caso tenha algo estranho, pode me perguntar"

### A implementação

![Telas do port para Master System](sms-telas.png)

O jogo foi escrito em C com o SDCC e a SMSlib do devkitSMS. As telas são desenhadas no PC com as **fontes originais** (`TRIP.CHR`, `GOTH.CHR`) e cortadas em tiles, que vão para os bancos da ROM.

O que o port tem:
- uma tela que imita o DOS, com `C:\>OURGAME.EXE` digitado letra por letra e até o erro de digitação do original, "Aguarge o carregamento dos desenhos...";
- a abertura completa: o laser escrevendo, a explosão, o "30 anos", a cortina e os créditos;
- uma **cortina feita com a interrupção de linha** do VDP, que fecha a tela sem tocar na memória de vídeo;
- os quadrados da explosão piscando por **troca de paleta**, com um som de ruído que o PC não tinha: um chiado que desce, um crepitar e um ronco que some (a explosão da nave é mais grave);
- a pausa pelo botão do console;
- o seletor de letras para o nome do recorde, com "!" e "@".

### O problema da velocidade

O primeiro teste mostrou a abertura **muito lenta**: depois de 30 segundos, a nave tinha escrito só "ETE LA". Medindo onde o processador gastava o tempo (com o MAME, por script), apareceram três culpados:

1. **O `rand()` do Turbo C.** A multiplicação de 32 bits, chamada para cada pixel, consumia metade do tempo. Ele foi reescrito em assembly com tabelas, e conferido contra a fórmula original: a sequência é idêntica.
2. **O `putpixel` e o `getpixel` em C** custavam mais de 1.000 ciclos cada. Foram reescritos em assembly.
3. **Os bipes.** No PC, cada bipe dura 1 ms e o resto do laço é desprezível. No Z80, o resto do laço já leva quase 1 ms. A solução, a mesma do ZX: o tom só troca de frequência e fica soando, e o ritmo final é o do PC.

Com isso, as cores do laser e as frequências dos bipes passaram para um gerador aleatório rápido, e o `rand()` exato do Turbo C ficou para o que é regra do jogo. A abertura passou a durar **~13 segundos por cena**, como no ZX.

### Os testes

- No **MAME**, um robô em Lua lê a memória do console e joga sozinho. Ele conferiu os 100 pontos por inimigo, os 50 inimigos e o PARABÉNS, o recorde, o nome digitado, o recomeço e o modo difícil tirando vidas até o GAME OVER.
- No **Mednafen**, como o Robson pediu, foram percorridos a tela do DOS, a abertura, os menus, o jogo, o tiro e a pausa.
- Ainda falta testar no **Multicore 2** e ouvir o som de verdade.

## Os números

| Versão | Linguagem | Mídia | Tamanho |
|---|---|---|---|
| Original (1994) | Turbo C 2.0 | `OURGAME.EXE` | ~7,9 KB de código do jogo |
| MSX 1 | C (SDCC) + assembly Z80 | Cartucho | 32 KB |
| TRS-80 Color / CP400 | Assembly 6809 | Disquete, fita, binário | 32 KB de RAM |
| Android | Java, com emulação da BGI | APK | ~55 KB |
| ZX Spectrum 128 | C (SDCC) | Fita | 14,4 KB de código |
| Master System | C (SDCC) + assembly Z80 | Cartucho | 80 KB |

## Ferramentas usadas

| Para quê | Ferramenta |
|---|---|
| Ver o original rodando | DOSBox |
| Compilar para Z80 (MSX, ZX, Master System) | SDCC 4.2 |
| Montar o 6809 (CoCo) | asm80 |
| Master System | devkitSMS (SMSlib, crt0, makesms), de sverx |
| Android sem o SDK | javac, dx, jarsigner e um empacotador próprio |
| Emuladores | openMSX (C-BIOS), Fuse, MAME, Mednafen, e emuladores mínimos em Python para o CoCo e o ZX |
| Gráficos e dados | Scripts Python, inclusive um que reproduz a BGI com as fontes `.CHR` |

## O que vem pela frente

- **A música.** Enquanto os ports eram feitos, o Robson compôs uma abertura chiptune inspirada no **thrash metal e no grunge de 1994**. Ela vai entrar em todas as versões, a começar pelo Master System (DefleMask → VGM → PSGlib).
- **O chip FM (YM2413)** do Master System japonês, se valer a pena. O Robson cogitou escrever ele mesmo o tocador.
- **Testes em hardware real:** o Android no celular do Robson e o Master System no Multicore 2. Os ports de MSX e CoCo ainda não rodaram em máquinas de verdade. O do ZX já foi testado pelo Robson.
- **Conversas sobre os ports de MSX e CoCo**, que o Robson quer ter.

## Créditos

- **ATAC-C (1994):** Robson dos Santos França, Ricardo S. Silva e Roger Alvarenga, turma 2º O de PD da ETE Lauro Gomes.
- **Engenharia reversa (IDA Pro Free), decisões de projeto, testes e música:** Robson dos Santos França.
- **Reconstrução do código, ports, documentação e testes em emuladores (2026):** Claude, o assistente de IA da Anthropic, pelo Claude Code, a pedido e sob a revisão do Robson.
- **Ferramentas de terceiros:** devkitSMS (sverx, domínio público), fonte 6×8 do C-BIOS (licença BSD), e as fontes e o driver BGI da Borland que acompanham o jogo original.
