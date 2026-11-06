# 15. Decisões pendentes

Todas as perguntas dos documentos anteriores, com a recomendação de cada uma. Basta responder pelo código (por exemplo, "T1: A; H: quero ver o mockup"). O que não for respondido segue a recomendação.

## Gráficos

| # | Pergunta | Recomendação | Doc |
|---|---|---|---|
| S1 | Nave, inimigo e itens como **sprites de hardware**, com as cores originais e sem os "restos" do XOR? Ou XOR em software no fundo? | Sprites | [03](03-sprites.md) |
| T1 | Telas cheias de texto: **A** (fonte 6×8, layout idêntico ao PC) ou **B** (fonte 8×8 do BGI, texto quebrado em 32 colunas)? | A | [04](04-textos-e-fontes.md) |
| T2 | Textos que citam ALT, SHIFT e "tecla": manter como no original ou adaptar ao joypad? | Sua escolha: fidelidade ou clareza | [04](04-textos-e-fontes.md) |
| T3 | Fonte 8×8 original do BGI no HUD e na área de jogo, e 6×8 nas telas cheias? | Sim | [04](04-textos-e-fontes.md) |
| H | Textos verticais do HUD: **H1** (os dois empilhados na faixa de 16 px), **H2** ("30 anos" na horizontal) ou **H3** (sem textos laterais)? | H1, e mostro um mockup antes, se quiser | [07](07-tela-de-jogo.md) |
| H4 | Manter o placar vazio até o primeiro ponto e o indicador com "1 vida" no GAME OVER, como no original? | Manter | [07](07-tela-de-jogo.md) |

## Abertura e menus

| # | Pergunta | Recomendação | Doc |
|---|---|---|---|
| A1 | Duração das revelações: ~13 s ("ETE LAURO GOMES") e ~12 s ("30 anos"), como no ZX? | Sim | [05](05-abertura.md) |
| A2 | Tela inicial imitando o modo texto do DOS ("Aguarde o carregamento...")? Ela também semeia o acaso | Sim | [05](05-abertura.md) |
| A3 | Um botão pula a abertura? | Não, como no PC | [05](05-abertura.md) |
| M1 | Velocidade e dificuldade escolhidas com cursor (cima/baixo + botão)? | Sim | [06](06-menus.md) |
| M2 | O direcional também conta como "qualquer tecla"? | Não, só os botões | [06](06-menus.md) |

## Jogo

| # | Pergunta | Recomendação | Doc |
|---|---|---|---|
| R1 | Depois do fim de jogo, voltar à escolha de velocidade mantendo o recorde? | Sim, como nos outros ports | [08](08-laco-e-regras.md) |
| R2 | Reproduzir a ressemeadura por segundo do `srand(time(NULL))` (inimigo repetido quando abatido rápido)? | Sim | [08](08-laco-e-regras.md) |
| L1 | Manter os comportamentos do laser: zona de acerto assimétrica do tiro duplo, tiro contínuo, "congelamento" de ~0,3 s por tiro, tiro do inimigo com folga de 8 px | Manter tudo | [09](09-laser-e-colisao.md) |
| E1 | Explosão de ~0,45 s? | Sim | [10](10-explosao.md) |
| E2 | Explosão silenciosa (como no PC) ou com ruído? | Silenciosa | [10](10-explosao.md) |
| TEMPO1 | Velocidades: 4/2/1 quadros a 60 Hz (3/2/1 a 50 Hz)? | Sim | [13](13-tempo-e-regiao.md) |
| TEMPO2 | Detectar 50/60 Hz e ajustar? | Sim | [13](13-tempo-e-regiao.md) |

## Controles

| # | Pergunta | Recomendação | Doc |
|---|---|---|---|
| C1 | Os dois botões atiram? | Sim | [11](11-controles-e-nome.md) |
| C2 | Pausa com o botão Pause do console? | Sim | [11](11-controles-e-nome.md) |
| C3 | Seletor de letras (A–Z, espaço, 0–9, ponto) para o nome do recorde? | Sim | [11](11-controles-e-nome.md) |

## Som

| # | Pergunta | Recomendação | Doc |
|---|---|---|---|
| SOM1 | Em que ferramenta e para qual chip você está compondo a música? | Furnace, exportando VGM para o SN76489 e para o AY | [12](12-som-e-musica.md) |
| SOM2 | Em que telas a música toca? Repete em laço? | Créditos, título e menus | [12](12-som-e-musica.md) |
| SOM3 | Bipes iguais aos do PC (onda quadrada, 300–800 Hz, 1 ms)? | Sim | [12](12-som-e-musica.md) |

## Cartucho e testes

| # | Pergunta | Recomendação | Doc |
|---|---|---|---|
| K1 | ROM de 128 KB (com mapper) ou 64 KB comprimida? | 128 KB | [14](14-cartucho-e-ferramentas.md) |
| K2 | Você tem um Master System e um cartucho flash para testar? Qual modelo? | — | [14](14-cartucho-e-ferramentas.md) |
| K3 | Usar o devkitSMS (domínio público) ou rotinas próprias? | devkitSMS | [14](14-cartucho-e-ferramentas.md) |

## Próximos passos depois do seu OK

1. **Mockups** em 256×192 (HUD H1/H2, uma tela de texto com a fonte 6×8), se você quiser vê-los antes. São gerados pelos scripts de dados, sem código do console.
2. Scripts de dados (`gera_dados.py`): sprites, máscaras, telas e tabelas.
3. O jogo, em etapas testáveis:
   1. HUD e sprites se movendo;
   2. laser, colisão e explosão;
   3. regras completas, fim de jogo e recorde;
   4. menus;
   5. abertura.
4. Testes nos emuladores, README e capturas, como nos outros ports.
