# 14. Cartucho, ferramentas e testes

## O cartucho

### Tamanho

Estimativa de ocupação da ROM:

| Conteúdo | Estimativa |
|---|---|
| Código do jogo (C compilado pelo SDCC) + SMSlib | ~16 KB (o do ZX tem 14,4 KB) |
| Tiles das telas estáticas, em 2 bits por pixel (~1.900 tiles × 16 bytes) | ~30 KB |
| Mapas de nomes das telas (~8 telas × 1,5 KB) | ~12 KB |
| Sprites, máscaras, fontes, tabelas (cosseno, explosão) | ~3 KB |
| **Subtotal** | **~61 KB** |
| Sua música (PSGlib) | alguns KB |

Isso passa dos 48 KB que o Master System enxerga sem trocar páginas. A proposta é um cartucho de **128 KB com o mapper Sega**, tamanho comum em jogos comerciais e em cartuchos flash:

- **Página 0 (0000h–3FFFh) e página 1 (4000h–7FFFh):** código, fixos.
- **Página 2 (8000h–BFFFh):** trocada para ler os dados de cada tela. O devkitSMS organiza isso (ferramenta `assets2banks`).
- Sobra espaço para a música e para mudanças, sem precisar de compressão.

Alternativa: comprimir os dados com o aPLib ou o ZX7 (descompressores já incluídos na SMSlib) e caber em 64 KB. É mais trabalho, e o ganho só importa se você quiser gravar num cartucho de 64 KB.

### Cabeçalho "TMR SEGA"

Fica em 7FF0h e tem:
- a assinatura "TMR SEGA";
- o checksum;
- o código do produto;
- a região (4 = Export: Brasil, EUA, Europa);
- o tamanho da ROM.

As BIOS de exportação não rodam um cartucho sem ele. O `makesms` do devkitSMS calcula e grava tudo isso. O devkitSMS também permite gravar um cabeçalho SDSC opcional, com nome, autor e data, que emuladores mostram:
- **Nome:** "ATAC-C";
- **Autores:** "Robson dos Santos Franca, Ricardo S. Silva e Roger Alvarenga";
- **Ano:** 1994, com a data do port.

## Ferramentas

| Ferramenta | Para quê | Licença | Situação |
|---|---|---|---|
| **SDCC 4.2.0** | Compilador C para Z80 (o mesmo dos ports de MSX e ZX) | GPL (só a ferramenta) | Instalado; é a versão mínima que o devkitSMS exige |
| **devkitSMS** (sverx) | `crt0_sms` (inicialização), **SMSlib** (VDP, sprites, joypad, Pause, VBlank), **PSGlib** (música), `makesms`, `assets2banks` | SMSlib, PSGlib e ferramentas: **domínio público**. `crt0_sms`: GPL 2 **com exceção de ligação** (o jogo não "herda" a GPL) | Baixado e verificado |
| **Python 3** | Scripts que geram os dados: sprites e máscaras do `ATAC-C.BMP`, telas com as fontes `.CHR`, tabelas | | Como nos outros ports |

### Por que o devkitSMS, e não rotinas próprias como no ZX?

- É o padrão da comunidade de Master System, testado em dezenas de jogos e em consoles reais. Ele já resolve as armadilhas de tempo do VDP, o Pause, a leitura do controle e o cabeçalho.
- Para quem nunca programou o Master System, o código fica mais legível: `SMS_addSprite(...)`, `SMS_loadTiles(...)`, `SMS_getKeysStatus()` em vez de `OUT (BEh)`.
- As rotinas especiais (escrever uma linha de tile do laser, troca de cor da explosão, cortina pela interrupção de linha) ficam em C ou em pequenos trechos de assembly, como no MSX.

Os arquivos necessários do devkitSMS (`SMSlib.h`, `SMSlib.lib`, `crt0_sms.rel`, `peep-rules.txt`, PSGlib) ficam **copiados no repositório**, em `sms/devkitSMS/`, com os textos de licença. Assim, a compilação não depende de baixar nada.

### Estrutura prevista

```
sms/
  docs/            esta documentação
  atacc.c          o jogo
  gera_dados.py    sprites, máscaras, telas, fontes e tabelas -> arquivos de dados
  Makefile
  devkitSMS/       arquivos copiados do devkitSMS, com as licenças
  testes/          emulador mínimo e roteiros
  atacc.sms        a ROM pronta
  README.md        como jogar, o que muda, como compilar, testes
```

## Testes

Como nos outros ports, em três níveis:

1. **Emulador completo, com tela:**
   - **Mednafen** 1.29 (disponível no ambiente; roda sem a BIOS) e **MAME** 0.264, rodando sob um X virtual (Xvfb);
   - teclas enviadas por `xdotool` e capturas de tela, como foi feito com o DOSBox e o Fuse;
   - vou tentar também o **Emulicious**, considerado o mais preciso para o Master System e que avisa sobre acessos ao VDP rápidos demais. Ele é em Java, e preciso ver se é possível baixá-lo daqui.
2. **Emulador mínimo próprio** (`testes/sms_emu.py`), no estilo do `zx/testes/zx_emu.py`:
   - o núcleo Z80 do pacote `z80` e um VDP simplificado (modo 4: tiles, mapa, sprites, paleta);
   - roteiros de controle;
   - um **piloto automático** que lê as posições na RAM;
   - verificações de regras: pontuação, itens, recorde "HI", game over, entrada do nome, recomeço;
   - **comparação com o DOSBox:** as capturas do `OURGAME.EXE`, que já usei no port de Android, servem de referência para posições e cores (reduzidas para 256 colunas onde for o caso).
3. **Console de verdade:** depende de você (ver pergunta abaixo). Nos outros ports, os testes reais foram feitos por você.

## Decisões

- **K1: ROM de 128 KB**, sem compressão. Depois dos seus testes, decidimos se vale cortar ou comprimir (e você pode trazer algoritmos de compressão).
- **K2:** os testes serão em emuladores. Mais adiante, o **Multicore 2** (FPGA do Victor Trucco) com o core de Master System é o mais próximo do aparelho real. Vou evitar recursos que um core de FPGA possa não ter (por exemplo, nada de depender de comportamentos não documentados do VDP).
- **K3: devkitSMS.**
