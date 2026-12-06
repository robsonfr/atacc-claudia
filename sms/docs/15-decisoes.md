# 15. Decisões

As respostas do Robson às perguntas dos documentos anteriores. Cada documento tem, no fim, uma seção "Decisões" com os detalhes que resultaram delas.

## Gráficos

| # | Pergunta | Decisão | Doc |
|---|---|---|---|
| S1 | Sprites de hardware ou XOR em software? | **Sprites de hardware** | [03](03-sprites.md) |
| T1 | Telas cheias: fonte 6×8 (A) ou 8×8 em 32 colunas (B)? | **A** | [04](04-textos-e-fontes.md) |
| T2 | Textos com ALT, SHIFT e "tecla" | **Adaptar ao joypad** (clareza). Textos propostos no doc 04 | [04](04-textos-e-fontes.md) |
| T3 | 8×8 do BGI no HUD e 6×8 nas telas cheias? | **Sim** | [04](04-textos-e-fontes.md) |
| H | Textos verticais do HUD | **H1**, com mockup antes. Mockups em [`mockups/`](mockups/), com a variante A recomendada | [07](07-tela-de-jogo.md) |
| H4 | Placar vazio até o primeiro ponto e "1 vida" no GAME OVER | **Manter** | [07](07-tela-de-jogo.md) |

## Abertura e menus

| # | Pergunta | Decisão | Doc |
|---|---|---|---|
| A1 | Duração das revelações | **Como no ZX** (~13 s e ~12 s) | [05](05-abertura.md) |
| A2 | Tela inicial imitando o DOS | **Sim**, com `C:\>ATAC-C.COM` digitado no prompt | [05](05-abertura.md) |
| A3 | Pular a abertura | **Sim, com o botão 2** (o 1 não pula) | [05](05-abertura.md) |
| M1 | Menus com cursor | **Sim** | [06](06-menus.md) |
| M2 | Direcional como "qualquer tecla" | **Não, só os botões** | [06](06-menus.md) |

## Jogo

| # | Pergunta | Decisão | Doc |
|---|---|---|---|
| R1 | Recomeçar mantendo o recorde | **Sim** | [08](08-laco-e-regras.md) |
| R2 | Ressemeadura por segundo | **Sim**; no futuro, talvez uma opção no menu | [08](08-laco-e-regras.md) |
| L1 | Comportamentos do laser | **Manter tudo** | [09](09-laser-e-colisao.md) |
| E1 | Explosão de ~0,45 s | **Sim** | [10](10-explosao.md) |
| E2 | Som da explosão | **Com ruído**, desenho criativo descrito no doc 10 | [10](10-explosao.md) |
| TEMPO1 | 4/2/1 quadros a 60 Hz | **Sim** | [13](13-tempo-e-regiao.md) |
| TEMPO2 | Detectar 50/60 Hz | **Não por enquanto: assumir 60 Hz** (nos PAL, o jogo fica ~17% mais lento) | [13](13-tempo-e-regiao.md) |

## Controles

| # | Pergunta | Decisão | Doc |
|---|---|---|---|
| C1 | Botões que atiram | **Só o botão 1** | [11](11-controles-e-nome.md) |
| C2 | Pausa | **Sim** | [11](11-controles-e-nome.md) |
| C3 | Seletor de letras | **Sim**, com "!" e "@" | [11](11-controles-e-nome.md) |

## Som

| # | Pergunta | Decisão | Doc |
|---|---|---|---|
| SOM1 | Ferramenta e chip | **DefleMask → VGM**, primeiro SN76489; talvez YM2413 depois | [12](12-som-e-musica.md) |
| SOM2 | Onde a música toca | **Créditos, título e menus** | [12](12-som-e-musica.md) |
| SOM3 | Bipes iguais aos do PC | **Sim** | [12](12-som-e-musica.md) |

## Cartucho e testes

| # | Pergunta | Decisão | Doc |
|---|---|---|---|
| K1 | Tamanho da ROM | **128 KB**; cortes ou compressão depois dos testes | [14](14-cartucho-e-ferramentas.md) |
| K2 | Teste no aparelho | **Emuladores**; mais tarde, o Multicore 2 (FPGA) | [14](14-cartucho-e-ferramentas.md) |
| K3 | devkitSMS ou rotinas próprias | **devkitSMS** | [14](14-cartucho-e-ferramentas.md) |

## Ainda em aberto

- **H1-A ou H1-B:** a ordem dos textos verticais (ver os mockups no doc 07). A recomendação é a A.
- **A2:** `ATAC-C.COM` (como pedido) ou o nome histórico `OURGAME.EXE` no prompt.

## Próximos passos

1. Scripts de dados (`gera_dados.py`): sprites, máscaras, telas e tabelas. A base já existe em `sms/ferramentas/bgi.py`, que desenha as fontes `.CHR` com escala livre e foi usada nos mockups.
2. O jogo, em etapas testáveis:
   1. HUD e sprites se movendo;
   2. laser, colisão e explosão;
   3. regras completas, fim de jogo e recorde;
   4. menus;
   5. abertura e tela do DOS.
3. Testes nos emuladores, README e capturas, como nos outros ports.
