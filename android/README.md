# ATAC-C para Android

Versão Android do ATAC-C feita **a partir da versão para DOS**. O jogo é o `src/ourgame.c` traduzido para Java quase linha a linha, rodando sobre uma emulação das rotinas do BGI (`graphics.lib` do Turbo C). Os arquivos originais do jogo vão dentro do app:
- `CGA.BGI`;
- as fontes `TRIP.CHR`, `GOTH.CHR`, `SANS.CHR` e `LITT.CHR`;
- `ATAC-C.BMP`.

Assim, as telas saem praticamente iguais às do PC.

![Telas geradas pelo núcleo do jogo](../docs/android-telas.png)

*Telas geradas pelo núcleo Java no teste do PC (`make teste`). No celular, a imagem do jogo aparece no centro, com os botões nas laterais.*

## Instalar

O arquivo pronto é o `atacc.apk`:
- Android 4.3 (API 18) ou mais novo;
- cerca de 55 KB;
- sem nenhuma permissão.

Copie para o celular e abra. O Android vai pedir para permitir a instalação de "fontes desconhecidas".

O app é assinado com uma **chave de teste** (`atacc-teste.keystore`, senha `atacc1994`) e só usa a assinatura v1, que basta para o alvo Android 10 (API 29). Para publicar numa loja, gere uma chave própria.

## Controles

A tela fica em paisagem. A imagem do jogo, de 320×200, aparece no centro com a proporção de um monitor CGA (4:3).

| No PC | Na tela | Teclado físico (Bluetooth, Chromebook) |
|---|---|---|
| SHIFT esquerdo / direito | botões ◀ e ▶, à esquerda | SHIFT esquerdo/direito, ou as setas |
| ALT (atirar) | botão FOGO, à direita | ALT, ou ESPAÇO |
| 1, 2, 3 nos menus | botões 1, 2 e 3, no alto à direita | 1, 2, 3 |
| "Aperte qualquer tecla" | tocar na imagem do jogo | qualquer tecla |
| Ctrl-C (sair) | botão Voltar do Android | Ctrl+C |
| Nome do recorde | caixa de texto do Android | — |

## O que é igual e o que muda

**Igual ao DOS:**
- todas as telas, textos, posições e cores (paleta CGA 0 em alta intensidade);
- as fontes vetoriais e a fonte padrão do BGI;
- os sprites desenhados em XOR;
- a colisão do laser por pixel aceso;
- os números com `float`;
- o `rand()` do Turbo C 2.0;
- os atrasos em milissegundos;
- os bipes do PC speaker, tocados como uma onda quadrada;
- o bug do `setcolor(16)` no fim da explosão.

**Diferente:**
- **Recomeço:** depois de "Aperte qualquer tecla p/ recomecar...", o jogo volta à escolha da velocidade em vez de sair para o DOS, como a opção `-l` da engenharia reversa do Robson.
- **Abertura:** na abertura, tocar na tela acelera a animação. No PC ela leva quase dois minutos e não dava para pular.
- **Fonte padrão:** os caracteres 20h a 3Fh (espaço, números e pontuação) foram redesenhados. No PC, o BGI os tira da ROM do BIOS, que não faz parte do jogo. As letras (40h a 7Fh) vêm do próprio `CGA.BGI`.
- **Nome do recorde:** é digitado numa caixa de texto. No original, era `printf("\x1b[18;20f")` mais `gets()`.

## Como foi conferido

1. **Telas de referência:** o `OURGAME.EXE` original foi rodado no DOSBox (máquina CGA), com teclas enviadas por script. Isso deu capturas de cada tela.
2. **Comparação pixel a pixel:** o núcleo Java (`Bgi.java` e `Jogo.java`) roda no PC com tempo virtual (`testes/TesteDesktop.java`). As telas geradas foram comparadas com as capturas:
   - a tela de instruções sai **idêntica**;
   - as demais têm de 0,0% a 0,2% de pixels diferentes, por arredondamento nos traços das fontes vetoriais.
3. **Calibração:** a escala e o posicionamento das fontes do BGI foram calibrados por essas capturas.
4. **Partida completa:** `make teste` joga com um piloto automático, passando pela abertura, menus, partida, game over e recomeço.
5. **Validação do APK:** o `androguard` leu o manifesto, o ícone e as classes do DEX, e o `jarsigner` conferiu a assinatura.

**Ainda não testado:** o app não rodou num aparelho nem num emulador Android, porque não havia nenhum disponível no ambiente. Precisam de teste no aparelho:
- a camada Android (`MainActivity.java`): toque, som, teclado físico e caixa do nome;
- o próprio carregamento do APK.

## Compilar

São necessários o **JDK** (8 a 21), o **Python 3** e acesso ao Maven Central:

```
cd android
make            # gera atacc.apk
make teste      # roda o jogo no PC e grava as telas em build/teste/
```

O SDK do Android **não é usado**, porque o repositório do Google estava inacessível no ambiente onde o port foi feito. No lugar dele:
- **Compilação:** o `javac` compila contra o `android.jar` da API 16 (`com.google.android:android:4.1.1.4`, do Maven Central).
- **DEX:** o `dx` (`com.jakewharton.android.repackaged:dalvik-dx:16.0.1`) gera o `classes.dex`.
- **Montagem:** o `empacota.py` escreve o manifesto binário (AXML) e o `resources.arsc` do ícone, monta o zip e alinha as entradas.
- **Assinatura:** o `jarsigner` assina.

As duas ferramentas são baixadas na primeira compilação e conferidas pelo SHA-1.

## Arquivos

| Arquivo | O que é |
|---|---|
| `src/br/etelg/atacc/Jogo.java` | O jogo, traduzido de `src/ourgame.c` |
| `src/br/etelg/atacc/Bgi.java` | Emulação do BGI: framebuffer CGA, primitivas, `putimage` e texto |
| `src/br/etelg/atacc/FonteChr.java` | Leitura das fontes vetoriais `.CHR` da Borland |
| `src/br/etelg/atacc/Pc.java` | O que o jogo usa do PC: `delay`, `getch`, teclado do BIOS, speaker, `gets` |
| `src/br/etelg/atacc/MainActivity.java` | Camada Android: tela, toques, teclado, som e thread do jogo |
| `testes/br/etelg/atacc/TesteDesktop.java` e `testes/roteiro.txt` | Teste no PC com tempo virtual e capturas |
| `empacota.py` | Monta o APK sem o SDK |
| `Makefile` | Baixa as ferramentas, compila, monta, assina e testa |
| `atacc.apk` | O app pronto |
| `atacc-teste.keystore` | Chave de teste usada na assinatura |
