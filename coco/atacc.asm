; ======================================================================
; ATAC-C para TRS-80 Color Computer 1/2 (e clones CP400, CD-6809)
;
; Port do ATAC-C (1994, Robson dos Santos Franca, Ricardo S. Silva e
; Roger Alvarenga - ETE Lauro Gomes), feito a partir do codigo
; reconstruido em src/ourgame.c e do port de MSX em msx/atacc.c.
;
; PMODE 4 (256x192, 2 cores). Como no original, nave, inimigo e itens sao
; desenhados em XOR no bitmap, e o laser detecta acerto por "pixel aceso"
; no caminho. Setas movem a nave, ESPACO (ou botao do joystick) atira.
;
; Precisa de 32 KB de RAM. Carregar com LOADM"ATACC":EXEC (disco) ou
; CLOADM:EXEC (fita). Montar com asm80 (ver Makefile).
; ======================================================================

TELA    EQU     $0E00           ; 6144 bytes de video (SAM offset 7)
PILHA   EQU     $7F00

PIA0A   EQU     $FF00           ; linhas do teclado
PIA0B   EQU     $FF02           ; colunas do teclado / limpa flag do quadro
PIA0BC  EQU     $FF03           ; controle B (bit 7 = sincronismo de quadro)
PIA1A   EQU     $FF20           ; DAC (bits 7-2)
PIA1B   EQU     $FF22           ; modo do VDG
PIA1BC  EQU     $FF23           ; controle B (CB2 = som ligado)

; ---------------------------------------------------- pagina direta ($00xx)
SEM     EQU     $00             ; semente do gerador aleatorio (2)
TMPW    EQU     $02             ; (2)
EX      EQU     $04
PCOR    EQU     $05             ; cor do pixel: 0 apaga, 1 acende
BX1     EQU     $06             ; retangulo
BY1     EQU     $07
BX2     EQU     $08
BY2     EQU     $09
BPAT    EQU     $0A
BYC     EQU     $0B
BB1     EQU     $0C
BNB     EQU     $0D
BML     EQU     $0E
BMR     EQU     $0F
TX      EQU     $10             ; texto
TY      EQU     $11
SX      EQU     $12
SY      EQU     $13
TCOR    EQU     $14
TLIN    EQU     $15
TG      EQU     $16
TCNT    EQU     $17
TPOS    EQU     $18             ; (2)
TP2     EQU     $1A             ; (2)
TSTR    EQU     $1C             ; (2)
TCOL    EQU     $1E
TREP    EQU     $1F
AY      EQU     $20
AN      EQU     $21
ACOL    EQU     $22
SPRN    EQU     $23             ; sprite
SPRX    EQU     $24
SPRY    EQU     $25
QUOC    EQU     $26             ; divisao 16 bits (2)
RESTO    EQU     $28             ; (2)
DIVID    EQU     $2A             ; (2)
LX      EQU     $2C             ; laser
LYI     EQU     $2D
LYF     EQU     $2E
LPASSO  EQU     $2F
LSOM    EQU     $30
LY      EQU     $31
LK      EQU     $32
LACERTO EQU     $33
EXX     EQU     $34             ; explosao
EXY     EQU     $35
EXR     EQU     $36
EXJ     EQU     $37
QUADRO  EQU     $38             ; contador de quadros (2)
TECLA   EQU     $3A
MENUX   EQU     $3B
VELOC   EQU     $3C             ; quadros por passo do inimigo
DIFIC   EQU     $3D             ; 0 facil, 1 dificil
NAVE_X  EQU     $3E
NAVEVIS EQU     $3F
INIMIGO_X EQU   $40
INIMIGO_Y EQU   $41
INIMVIS EQU     $42
INIMBASE EQU    $43
VIDA_ON EQU     $44
VIDA_X  EQU     $45
VIDA_Y  EQU     $46
POWER_ON EQU    $47
POWER_X EQU     $48
POWER_Y EQU     $49
BONUS_ON EQU    $4A
BONUS_X EQU     $4B
BONUS_Y EQU     $4C
VIDAS   EQU     $4D
ABATIDOS EQU    $4E
ABATIDO EQU     $4F
PONTUOU EQU     $50
NOVOREC EQU     $51
TIRODUP EQU     $52
SCORE   EQU     $53             ; (2)
RECORD  EQU     $55             ; (2)
NOME    EQU     $57             ; 4 bytes
BUFTXT  EQU     $5B             ; 8 bytes (score formatado, nome digitado)
VANTES  EQU     $63
GUARDA  EQU     $64
RESULT  EQU     $65
DIST    EQU     $66             ; 4 bytes
DIST2   EQU     $6A             ; 4 bytes
ITEM_Y  EQU     $6E
ITEMTMP EQU     $6F
CX      EQU     $70             ; abertura
CK      EQU     $71
CH      EQU     $72
CBITS   EQU     $73
CA      EQU     $74
CY5     EQU     $75
CMASK   EQU     $76
NNOME   EQU     $77
OLDX    EQU     $78
CHANCE  EQU     $79
CK2     EQU     $7A
EXT     EQU     $7B
LINEBUF EQU     $80             ; 34 bytes ($80-$A1)

        ORG     $2600

; ======================================================================
inicio:
        ORCC    #$50            ; sem interrupcoes: o jogo controla tudo
        LDS     #PILHA
        CLRA
        TFR     A,DP
        ; SAM: modo G6R (V2V1V0 = 110), tela em $0E00 (F = 7)
        STA     $FFC0
        STA     $FFC3
        STA     $FFC5
        STA     $FFC7
        STA     $FFC9
        STA     $FFCB
        STA     $FFCC
        STA     $FFCE
        STA     $FFD0
        STA     $FFD2
        ; VDG: PMODE 4, CSS = 1 (preto e branco)
        LDA     #$F8
        STA     PIA1B
        ; som: multiplexador no DAC, CB2 de PIA1 em 1 (som ligado)
        LDA     PIA0A+1
        ANDA    #$F7
        STA     PIA0A+1
        LDA     PIA0BC
        ANDA    #$F7
        STA     PIA0BC
        LDA     PIA1BC
        ORA     #$08
        STA     PIA1BC
        CLR     PIA1A
        LDD     #$ACE1
        STD     <SEM
        LDD     #5000
        STD     <RECORD
        LDD     #$524F          ; "RO"
        STD     <NOME
        LDD     #$4200          ; "B",0
        STD     <NOME+2
        JSR     CLS
        JSR     ABERTURA
        JSR     PERSONAGENS
LACO_PRINCIPAL:
        JSR     VELOCIDADE
        JSR     INSTRUCOES
        JSR     JOGO
        JSR     FIM_DE_JOGO
        BRA     LACO_PRINCIPAL

; ======================================================================
; rotinas basicas
; ======================================================================

; CLS: apaga a tela
CLS:
        LDX     #TELA
        LDD     #0
CLS1:   STD     ,X++
        STD     ,X++
        CMPX    #TELA+6144
        BNE     CLS1
        RTS

; ESPERA_QUADRO: espera o proximo sincronismo vertical (60 Hz)
ESPERA_QUADRO:
        LDA     PIA0B           ; limpa a flag
EQ1:    TST     PIA0BC
        BPL     EQ1
        LDA     PIA0B
        RTS

; ESPERA_N: espera B quadros
ESPERA_N:
        TSTB
        BEQ     EN2
EN1:    PSHS    B
        BSR     ESPERA_QUADRO
        PULS    B
        DECB
        BNE     EN1
EN2:    RTS

; RAND: xorshift de 16 bits -> D (e SEM)
RAND:
        LDD     <SEM
        STD     <TMPW
        TFR     B,A
        CLRB
        LSRA
        RORB
        EORA    <TMPW
        EORB    <TMPW+1
        STD     <TMPW
        LSRA
        EORA    <TMPW+1
        TFR     A,B
        LDA     <TMPW
        STB     <TMPW+1
        EORA    <TMPW+1
        STD     <SEM
        RTS

; DIVU: D / X -> QUOC = quociente, D = RESTO = resto (sem sinal)
DIVU:
        STD     <DIVID
        STX     <TMPW
        LDD     #0
        STD     <QUOC
        LDB     #16
        PSHS    B
        LDD     #0
DV1:    ASL     <DIVID+1
        ROL     <DIVID
        ROLB
        ROLA
        ASL     <QUOC+1
        ROL     <QUOC
        CMPD    <TMPW
        BLO     DV2
        SUBD    <TMPW
        INC     <QUOC+1
DV2:    DEC     ,S
        BNE     DV1
        LEAS    1,S
        STD     <RESTO
        RTS

; RAND_MOD: B = rand % X (X < 256) -> D
RAND_MOD:
        PSHS    X
        BSR     RAND
        ANDA    #$7F
        PULS    X
        BRA     DIVU

; ---------------------------------------------------------------- pixels

MASK8:  FCB     $80,$40,$20,$10,$08,$04,$02,$01
MASKL:  FCB     $FF,$7F,$3F,$1F,$0F,$07,$03,$01
MASKR:  FCB     $80,$C0,$E0,$F0,$F8,$FC,$FE,$FF

; ENDER: A = x, B = y -> X = endereco do byte, A = mascara do bit
ENDER:
        STA     <EX
        LDA     #32
        MUL
        ADDD    #TELA
        TFR     D,X
        LDB     <EX
        LSRB
        LSRB
        LSRB
        ABX
        LDB     <EX
        ANDB    #7
        PSHS    Y
        LDY     #MASK8
        LDA     B,Y
        PULS    Y,PC

; PSET: A = x, B = y, PCOR = 0 (apaga) ou 1 (acende)
PSET:
        CMPB    #192
        BHS     PS9
        BSR     ENDER
        TST     <PCOR
        BEQ     PS1
        ORA     ,X
        STA     ,X
PS9:    RTS
PS1:    COMA
        ANDA    ,X
        STA     ,X
        RTS

; PTEST: A = x, B = y -> A <> 0 se o pixel esta aceso
PTEST:
        CMPB    #192
        BHS     PT1
        BSR     ENDER
        ANDA    ,X
        RTS
PT1:    CLRA
        RTS

; BAR: retangulo (BX1,BY1)-(BX2,BY2) com o padrao BPAT ($FF aceso, 0 apagado)
BAR:
        LDA     <BX1
        LSRA
        LSRA
        LSRA
        STA     <BB1
        LDA     <BX2
        LSRA
        LSRA
        LSRA
        SUBA    <BB1
        STA     <BNB
        LDY     #MASKL
        LDB     <BX1
        ANDB    #7
        LDA     B,Y
        STA     <BML
        LDY     #MASKR
        LDB     <BX2
        ANDB    #7
        LDA     B,Y
        STA     <BMR
        LDB     <BY1
BR1:    CMPB    #192
        BHS     BR9
        STB     <BYC
        LDA     #32
        MUL
        ADDD    #TELA
        TFR     D,X
        LDB     <BB1
        ABX
        CLRB                    ; B = indice do byte na linha
BR2:    LDA     #$FF
        TSTB
        BNE     BR3
        ANDA    <BML
BR3:    CMPB    <BNB
        BNE     BR4
        ANDA    <BMR
BR4:    PSHS    A               ; mascara
        COMA
        ANDA    ,X
        STA     <TMPW
        LDA     <BPAT
        ANDA    ,S+
        ORA     <TMPW
        STA     ,X+
        INCB
        CMPB    <BNB
        BLS     BR2
        LDB     <BYC
        CMPB    <BY2
        BEQ     BR9
        INCB
        BRA     BR1
BR9:    RTS

; BAR_COR: retangulo cheio com a cor PCOR
BAR_COR:
        CLR     <BPAT
        TST     <PCOR
        BEQ     BAR
        COM     <BPAT
        BRA     BAR

; ---------------------------------------------------------------- sprites

TAB_SPR: FDB    SPRITES,SPRITES+384,SPRITES+768,SPRITES+1152,SPRITES+1536
NAVE    EQU     0
INIMIGO EQU     1
POWERUP EQU     2
VIDAEXTRA EQU   3
BONUS   EQU     4

; SPR_XOR: desenha (ou apaga) o sprite SPRN em (SPRX, SPRY), em XOR
SPR_XOR:
        LDB     <SPRY
        LDA     #32
        MUL
        ADDD    #TELA
        TFR     D,X
        LDB     <SPRX
        LSRB
        LSRB
        LSRB
        ABX
        LDY     #TAB_SPR
        LDB     <SPRN
        ASLB
        LDY     B,Y
        LDB     <SPRX
        ANDB    #7
        LDA     #48
        MUL
        LEAY    D,Y
        LDB     #16
        LDA     <SPRY
        STA     <TMPW
SX1:    LDA     <TMPW
        CMPA    #192
        BHS     SX9
        LDA     ,Y+
        EORA    ,X
        STA     ,X
        LDA     ,Y+
        EORA    1,X
        STA     1,X
        LDA     ,Y+
        EORA    2,X
        STA     2,X
        LEAX    32,X
        INC     <TMPW
        DECB
        BNE     SX1
SX9:    RTS

; DESENHA: A = sprite, B = x, y em CY5
DESENHA:
        STA     <SPRN
        STB     <SPRX
        LDA     <CY5
        STA     <SPRY
        BRA     SPR_XOR

; ---------------------------------------------------------------- texto
; DESENHA_TEXTO: U = texto (termina em 0), TX, TY, SX, SY, TCOR
DESENHA_TEXTO:
        STU     <TSTR
        CLR     <TLIN
TX1:    LDX     #LINEBUF
        LDB     #34
TX2:    CLR     ,X+
        DECB
        BNE     TX2
        LDB     <TX
        ANDB    #7
        CLRA
        STD     <TPOS
        LDU     <TSTR
TXC:    LDB     ,U+
        LBEQ    TXAPLICA
        SUBB    #32
        BHS     TXC1
        CLRB
TXC1:   CLRA
        ASLB
        ROLA
        ASLB
        ROLA
        ASLB
        ROLA
        ADDB    <TLIN
        ADCA    #0
        ADDD    #FONTE
        TFR     D,Y
        LDA     ,Y
        ANDA    #$FC
        STA     <TG
        LBEQ     TXPROX
        LDA     <SX
        CMPA    #1
        BNE     TXLARGO
        LDB     <TPOS+1
        ANDB    #7
        STB     <TCNT
        LDA     <TG
        CLRB
TXSH:   TST     <TCNT
        BEQ     TXOR
        LSRA
        RORB
        DEC     <TCNT
        BRA     TXSH
TXOR:   PSHS    D
        LDD     <TPOS
        LSRA
        RORB
        LSRA
        RORB
        LSRA
        RORB
        CMPB    #33
        BHS     TXOR9
        LDX     #LINEBUF
        ABX
        PULS    D
        ORA     ,X
        STA     ,X
        ORB     1,X
        STB     1,X
        BRA     TXPROX
TXOR9:  PULS    D
        BRA     TXPROX
TXLARGO:
        CLR     <TCOL
        LDD     <TPOS
        STD     <TP2
TXL1:   LDY     #MASK8
        LDB     <TCOL
        LDA     <TG
        ANDA    B,Y
        BEQ     TXLSK
        LDA     <SX
        STA     <TCNT
TXL2:   LDD     <TP2
        LSRA
        RORB
        LSRA
        RORB
        LSRA
        RORB
        CMPB    #34
        BHS     TXL3
        LDX     #LINEBUF
        ABX
        LDB     <TP2+1
        ANDB    #7
        LDA     B,Y
        ORA     ,X
        STA     ,X
TXL3:   LDD     <TP2
        ADDD    #1
        STD     <TP2
        DEC     <TCNT
        BNE     TXL2
        BRA     TXLNX
TXLSK:  LDB     <SX
        CLRA
        ADDD    <TP2
        STD     <TP2
TXLNX:  INC     <TCOL
        LDA     <TCOL
        CMPA    #6
        BNE     TXL1
TXPROX: LDA     <SX
        LDB     #6
        MUL
        ADDD    <TPOS
        STD     <TPOS
        CMPD    #264
        LBLO    TXC
TXAPLICA:
        LDD     <TPOS
        ADDD    #7
        LSRA
        RORB
        LSRA
        RORB
        LSRA
        RORB
        CMPB    #34
        BLS     TXA1
        LDB     #34
TXA1:   STB     <AN
        LDA     <TLIN
        LDB     <SY
        MUL
        ADDB    <TY
        STB     <AY
        LDA     <SY
        STA     <TREP
TXA2:   BSR     APLICA
        INC     <AY
        DEC     <TREP
        BNE     TXA2
        INC     <TLIN
        LDA     <TLIN
        CMPA    #8
        LBNE    TX1
        RTS

; APLICA: aplica LINEBUF (AN bytes) na linha AY, a partir da coluna TX
APLICA:
        LDB     <AY
        CMPB    #192
        BHS     AP9
        LDA     #32
        MUL
        ADDD    #TELA
        TFR     D,X
        LDB     <TX
        LSRB
        LSRB
        LSRB
        STB     <ACOL
        ABX
        LDY     #LINEBUF
        LDB     <AN
        BEQ     AP9
AP1:    LDA     ,Y+
        BEQ     AP3
        TST     <TCOR
        BEQ     AP2
        ORA     ,X
        STA     ,X
        BRA     AP3
AP2:    COMA
        ANDA    ,X
        STA     ,X
AP3:    LEAX    1,X
        INC     <ACOL
        LDA     <ACOL
        CMPA    #32
        BHS     AP9
        DECB
        BNE     AP1
AP9:    RTS

; COMPRIMENTO: U = texto -> B = numero de caracteres
COMPRIMENTO:
        PSHS    U
        CLRB
CP1:    TST     ,U+
        BEQ     CP2
        INCB
        BRA     CP1
CP2:    PULS    U,PC

; ESTILO: A = fonte (0 = padrao), B = tamanho -> SX, SY
; (tamanho aproximado das fontes vetoriais do BGI)
ESTILO:
        TSTA
        BEQ     ES1
        LDA     #6
        MUL
        ADDD    #4
        LSRA
        RORB
        LSRA
        RORB
        LSRA
        RORB
ES1:    TSTB
        BNE     ES2
        INCB
ES2:    STB     <SY
        STB     <SX
        RTS

; CENTRA: U = texto, TY = y, A = fonte, B = tamanho (cor em TCOR)
CENTRA:
        BSR     ESTILO
        BSR     COMPRIMENTO
        STB     <TCNT
CE1:    LDA     <TCNT
        LDB     #6
        MUL                     ; B = n * 6
        LDA     <SX
        MUL                     ; D = n * 6 * SX
        CMPD    #256
        BLS     CE3
        DEC     <SX
        BRA     CE1
CE3:    STD     <TMPW
        LDD     #256
        SUBD    <TMPW
        LSRA
        RORB
        STB     <TX
        LBRA    DESENHA_TEXTO

; TXT: U = texto, A = x, B = y (fonte padrao, cor TCOR)
TXT:
        STA     <TX
        STB     <TY
        LDA     #1
        STA     <SX
        STA     <SY
        LBRA    DESENHA_TEXTO

; TXT_VERT: texto na vertical (de baixo para cima), apagando pixels
;   U = texto, A = x, B = y da base
TXT_VERT:
        STA     <CX
        STB     <CY5
TV1:    LDB     ,U+
        BEQ     TV9
        SUBB    #32
        CLRA
        ASLB
        ROLA
        ASLB
        ROLA
        ASLB
        ROLA
        ADDD    #FONTE
        TFR     D,Y
        CLR     <CK             ; linha da fonte
TV2:    LDA     ,Y+
        STA     <CBITS
        CLR     <CH             ; coluna
TV3:    ASL     <CBITS
        BCC     TV4
        LDA     <CX
        ADDA    <CK
        LDB     <CY5
        SUBB    <CH
        CLR     <PCOR
        PSHS    Y,U
        JSR     PSET
        PULS    Y,U
TV4:    INC     <CH
        LDA     <CH
        CMPA    #6
        BNE     TV3
        INC     <CK
        LDA     <CK
        CMPA    #8
        BNE     TV2
        LDA     <CY5
        SUBA    #6
        STA     <CY5
        BRA     TV1
TV9:    RTS

; ---------------------------------------------------------------- teclado
; tabela linha*8+coluna -> ASCII (8 = seta esquerda, 13 = ENTER, 3 = BREAK)
MAPA:   FCC     "@ABCDEFG"
        FCC     "HIJKLMNO"
        FCC     "PQRSTUVW"
        FCB     'X','Y','Z',0,0,8,9,' '
        FCC     "01234567"
        FCC     "89:;,-./"
        FCB     13,12,3,0,0,0,0,0

; TECLA_OK: B = mascara da coluna (0 = coluna lida), A = mascara da linha
;   -> Z = 0 se apertada
TECLA_OK:
        STB     PIA0B
        ANDA    PIA0A
        PSHS    CC
        LDB     #$FF
        STB     PIA0B
        PULS    CC
        BNE     TO1
        ANDCC   #$FB            ; Z = 0: apertada
        RTS
TO1:    ORCC    #$04            ; Z = 1: solta
        RTS

; ALGUMA: Z = 0 se alguma tecla (ou botao) esta apertada
ALGUMA:
        CLR     PIA0B
        LDA     PIA0A
        LDB     #$FF
        STB     PIA0B
        ORA     #$80
        CMPA    #$FF
        BNE     AL1
        LDA     PIA0A           ; botoes dos joysticks (sem colunas)
        ORA     #$FC
        CMPA    #$FF
AL1:    RTS

; LE_TECLA: espera soltar tudo, espera uma tecla e devolve o ASCII em A
LE_TECLA:
LT0:    INC     <SEM+1          ; o tempo do jogador mistura a semente
        BSR     ALGUMA
        BNE     LT0
        LDB     #2
        JSR     ESPERA_N
LT1:    INC     <SEM
        BSR     ALGUMA
        BEQ     LT1
        LDB     #1
        JSR     ESPERA_N
        CLR     <TCOL           ; coluna
LT2:    LDB     <TCOL
        LDA     #$FE
        TSTB
        BEQ     LT3
LT2A:   ASLA
        ORA     #1
        DECB
        BNE     LT2A
LT3:    STA     PIA0B
        LDA     PIA0A
        LDB     #$FF
        STB     PIA0B
        ORA     #$80
        CMPA    #$FF
        BNE     LT4
        INC     <TCOL
        LDA     <TCOL
        CMPA    #8
        BNE     LT2
        CLRA                    ; botao do joystick: sem caractere
        RTS
LT4:    CLRB                    ; linha = primeiro bit em 0
LT5:    LSRA
        BCC     LT6
        INCB
        BRA     LT5
LT6:    ASLB
        ASLB
        ASLB
        ADDB    <TCOL
        LDX     #MAPA
        LDA     B,X
        RTS

; ESPERA_TECLA: espera uma tecla qualquer (BREAK nao faz nada no CoCo)
ESPERA_TECLA:
        BRA     LE_TECLA

; teclas do jogo
ESQUERDA_OK:
        LDB     #$DF            ; coluna 5
        LDA     #$08            ; linha 3
        LBRA     TECLA_OK
DIREITA_OK:
        LDB     #$BF            ; coluna 6
        LDA     #$08
        LBRA     TECLA_OK
TIRO_OK:
        LDB     #$7F            ; coluna 7 (ESPACO)
        LDA     #$08
        JSR     TECLA_OK
        BNE     TK1
        LDA     PIA0A           ; botao do joystick
        ORA     #$FC
        CMPA    #$FF
TK1:    RTS

; ---------------------------------------------------------------- som
; BIPE: um ciclo de onda quadrada de 280 a 800 Hz (sound()+delay(1))
BIPE:
        JSR     RAND
        ANDB    #$7F
        ADDB    #70
        CLRA
        TFR     D,X
        PSHS    X
        LDA     #$FC
        STA     PIA1A
BP1:    LEAX    -1,X
        BNE     BP1
        CLR     PIA1A
        PULS    X
BP2:    LEAX    -1,X
        BNE     BP2
        RTS

; ======================================================================
; jogo
; ======================================================================

; CONTINUA: A = passo (+1/-1), B = y, TMPW = y_fim -> Z = 0 se continua
CONTINUA:
        TSTA
        BMI     CN1
        CMPB    <TMPW           ; passo > 0: y <= y_fim
        BLS     CNSIM
        BRA     CNNAO
CN1:    CMPB    <TMPW           ; passo < 0: y >= y_fim
        BHS     CNSIM
CNNAO:  ORCC    #$04
        RTS
CNSIM:  ANDCC   #$FB
        RTS

; ACESO_TIRO: A = x, B = y -> marca LACERTO se o pixel esta aceso
ACESO_TIRO:
        JSR     PTEST
        BEQ     AT1
        LDA     #1
        STA     <LACERTO
AT1:    RTS

; PIXEL_ALEATORIO: A = x, B = y, acende ou apaga ao acaso
PIXEL_ALEATORIO:
        PSHS    D
        JSR     RAND
        ANDB    #1
        STB     <PCOR
        PULS    D
        JMP     PSET

; LASER: LX, LYI, LYF, LPASSO, LSOM -> LACERTO
LASER:
        CLR     <LACERTO
        LDB     <LYI
        ADDB    #8
        STB     <LY
LS1:    LDA     <LYF
        STA     <TMPW
        LDA     <LPASSO
        LDB     <LY
        BSR     CONTINUA
        LBEQ    LS9
        CLR     <LK
LS2:    TST     <TIRODUP
        BEQ     LS3
        LDA     <NAVE_X
        ADDA    #3
        LDB     <LY
        BSR     ACESO_TIRO
        LDA     <NAVE_X
        ADDA    #12
        LDB     <LY
        BSR     ACESO_TIRO
        LDA     <NAVE_X
        ADDA    #3
        LDB     <LY
        BSR     PIXEL_ALEATORIO
        LDA     <NAVE_X
        ADDA    #12
        LDB     <LY
        BSR     PIXEL_ALEATORIO
LS3:    LDA     <LYI
        STA     <TMPW
        LDA     <LPASSO
        NEGA
        LDB     <LY
        BSR     CONTINUA
        BEQ     LS4
        LDA     <LX
        ADDA    <LK
        LDB     <LY
        BSR     ACESO_TIRO
        LDA     <LX
        ADDA    <LK
        LDB     <LY
        BSR     PIXEL_ALEATORIO
LS4:    TST     <LSOM
        BEQ     LS5
        JSR     BIPE
LS5:    INC     <LK
        LDA     <LK
        CMPA    #2
        BNE     LS2
        LDA     <LY
        ADDA    <LPASSO
        STA     <LY
        LBRA    LS1
LS9:    ; apaga o raio
        CLR     <PCOR
        LDA     <LYI
        LDB     <LYF
        CMPA    <LYF
        BLS     LS10
        EXG     A,B
LS10:   STA     <BY1
        STB     <BY2
        LDA     <LX
        STA     <BX1
        INCA
        STA     <BX2
        JSR     BAR_COR
        TST     <TIRODUP
        BEQ     LS11
        LDA     <LYI
        ADDA    #8
        LDB     <LYF
        CMPA    <LYF
        BLS     LS12
        EXG     A,B
LS12:   STA     <BY1
        STB     <BY2
        LDA     <NAVE_X
        ADDA    #3
        STA     <BX1
        STA     <BX2
        JSR     BAR_COR
        LDA     <NAVE_X
        ADDA    #12
        STA     <BX1
        STA     <BX2
        JSR     BAR_COR
LS11:   CLR     PIA1A
        RTS

; EXPLOSAO: EXX, EXY
EXPLOSAO:
        CLR     <EXR
EP1:    CLR     <EXJ
EP2:    LDA     <EXR
        CMPA    #2
        BLS     EP3
        SUBA    #2
        CLR     <PCOR
        BSR     EXP_PONTO
EP3:    JSR     RAND
        ANDB    #1
        STB     <PCOR
        LDA     <EXR
        BSR     EXP_PONTO
        INC     <EXJ
        LDA     <EXJ
        CMPA    #15
        BNE     EP2
        INC     <EXR
        LDA     <EXR
        CMPA    #9
        BNE     EP1
        LDA     #6
        STA     <EXR
EP4:    CLR     <EXJ
EP5:    CLR     <PCOR
        LDA     <EXR
        BSR     EXP_PONTO
        INC     <EXJ
        LDA     <EXJ
        CMPA    #15
        BNE     EP5
        INC     <EXR
        LDA     <EXR
        CMPA    #9
        BNE     EP4
        CLR     <EXR
EP6:    LDA     #4
        STA     <EXJ
EP7:    JSR     RAND
        STB     <BPAT
        BSR     EXP_QUADRADO
        JSR     BIPE
        DEC     <EXJ
        BNE     EP7
        CLR     <BPAT
        BSR     EXP_QUADRADO
        INC     <EXR
        LDA     <EXR
        CMPA    #9
        BNE     EP6
        CLR     PIA1A
        RTS

; EXP_PONTO: A = raio, EXJ = angulo, cor PCOR
EXP_PONTO:
        LDB     #15
        MUL
        ADDB    <EXJ
        ADCA    #0
        PSHS    D
        LDX     #EXP_DX
        LEAX    D,X
        LDA     ,X
        ADDA    <EXX
        STA     <EXT
        PULS    D
        LDX     #EXP_DY
        LEAX    D,X
        LDB     ,X
        ADDB    <EXY
        LDA     <EXT
        JMP     PSET

; EXP_QUADRADO: quadrado de raio EXR em volta de (EXX, EXY), padrao BPAT
EXP_QUADRADO:
        LDA     <EXX
        SUBA    <EXR
        STA     <BX1
        LDA     <EXX
        ADDA    <EXR
        STA     <BX2
        LDA     <EXY
        SUBA    <EXR
        STA     <BY1
        LDA     <EXY
        ADDA    <EXR
        STA     <BY2
        JMP     BAR

; ALVO: altura ate onde o tiro do jogador sobe -> A
ALVO:
        LDA     <INIMIGO_Y
        STA     <TMPW
        TST     <BONUS_ON
        BEQ     AV1
        LDA     <BONUS_Y
        CMPA    <INIMIGO_Y
        BHS     AV1
        CMPA    <POWER_Y
        BHS     AV1
        CMPA    <VIDA_Y
        BHS     AV1
        STA     <TMPW
AV1:    TST     <POWER_ON
        BEQ     AV2
        LDA     <POWER_Y
        CMPA    <INIMIGO_Y
        BHS     AV2
        CMPA    <BONUS_Y
        BHS     AV2
        CMPA    <VIDA_Y
        BHS     AV2
        STA     <TMPW
AV2:    TST     <VIDA_ON
        BEQ     AV3
        LDA     <VIDA_Y
        CMPA    <INIMIGO_Y
        BHS     AV3
        CMPA    <POWER_Y
        BHS     AV3
        CMPA    <BONUS_Y
        BHS     AV3
        STA     <TMPW
AV3:    LDA     <TMPW
        RTS

; DISTANCIA: A = x1, B = x2 -> A = |x1 - x2| (com saturacao em 255)
DISTANCIA:
        PSHS    B
        SUBA    ,S+
        BHS     DS1
        NEGA
DS1:    RTS

; TIRO: dispara -> A = 1 inimigo, 2 power up, 3 bonus, 4 vida extra, 0 nada
TIRO:
        LDA     <NAVE_X
        LDB     <INIMIGO_X
        BSR     DISTANCIA
        STA     <DIST
        LDA     <NAVE_X
        LDB     <POWER_X
        BSR     DISTANCIA
        STA     <DIST+1
        LDA     <NAVE_X
        LDB     <BONUS_X
        BSR     DISTANCIA
        STA     <DIST+2
        LDA     <NAVE_X
        LDB     <VIDA_X
        BSR     DISTANCIA
        STA     <DIST+3
        LDA     <NAVE_X
        SUBA    #5              ; (nave_x + 3) - (x + 8)
        LDB     <INIMIGO_X
        BSR     DISTANCIA
        STA     <DIST2
        LDA     <NAVE_X
        SUBA    #5
        LDB     <POWER_X
        BSR     DISTANCIA
        STA     <DIST2+1
        LDA     <NAVE_X
        SUBA    #5
        LDB     <BONUS_X
        BSR     DISTANCIA
        STA     <DIST2+2
        LDA     <NAVE_X
        SUBA    #5
        LDB     <VIDA_X
        BSR     DISTANCIA
        STA     <DIST2+3
        JSR     ALVO
        STA     <LYF
        LDA     <NAVE_X
        ADDA    #7
        STA     <LX
        LDA     #144
        STA     <LYI
        LDA     #$FF
        STA     <LPASSO
        LDA     #1
        STA     <LSOM
        JSR     LASER
        TST     <LACERTO
        BEQ     TR9
        CLRB
TR1:    LDX     #DIST
        LDA     B,X
        CMPA    #8
        BLS     TR8
        TST     <TIRODUP
        BEQ     TR2
        LDX     #DIST2
        LDA     B,X
        CMPA    #8
        BLS     TR8
TR2:    INCB
        CMPB    #4
        BNE     TR1
TR9:    CLRA
        RTS
TR8:    TFR     B,A
        INCA
        RTS

; ---- desenho dos objetos do jogo (XOR)
XOR_NAVE:
        LDA     #NAVE
        LDB     <NAVE_X
        STB     <SPRX
        STA     <SPRN
        LDA     #144
        STA     <SPRY
        JMP     SPR_XOR

XOR_INIMIGO:
        LDA     #INIMIGO
        STA     <SPRN
        LDA     <INIMIGO_X
        STA     <SPRX
        LDA     <INIMIGO_Y
        STA     <SPRY
        JMP     SPR_XOR

; ---- placar
; FORMATA: D -> TEXTO = "%07u" em BUFTXT
FORMATA:
        LDX     #BUFTXT
        PSHS    D
        LDD     #$3030
        STD     ,X++
        PULS    D
        LDY     #POT10
FM1:    LDU     ,Y++
        BEQ     FM9
        STU     <TMPW
        CLR     <TCNT
FM2:    CMPD    <TMPW
        BLO     FM3
        SUBD    <TMPW
        INC     <TCNT
        BRA     FM2
FM3:    PSHS    B
        LDB     <TCNT
        ADDB    #'0'
        STB     ,X+
        PULS    B
        BRA     FM1
FM9:    CLR     ,X
        RTS
POT10:  FDB     10000,1000,100,10,1,0

; NOME_PLACAR: desenha o nome do recordista (invertido com tiro duplo)
NOME_PLACAR:
        LDA     #104
        STA     <BX1
        LDA     #127
        STA     <BX2
        LDA     #177
        STA     <BY1
        LDA     #186
        STA     <BY2
        LDA     <TIRODUP
        EORA    #1
        STA     <PCOR
        JSR     BAR_COR
        LDA     <TIRODUP
        STA     <TCOR
        LDU     #NOME
        LDA     #106
        LDB     #178
        JMP     TXT

PLACAR:
        LDD     <SCORE
        CMPD    <RECORD
        BLS     PL1
        LDA     #1
        STA     <NOVOREC
        LDD     <SCORE
        STD     <RECORD
        LDD     #$4849          ; "HI"
        STD     <NOME
        LDD     #$2000          ; " ",0
        STD     <NOME+2
PL1:    BSR     NOME_PLACAR
        LDA     #58
        STA     <BX1
        LDA     #102
        STA     <BX2
        LDA     #166
        STA     <BY1
        LDA     #174
        STA     <BY2
        LDA     #1
        STA     <PCOR
        JSR     BAR_COR
        LDD     <SCORE
        JSR     FORMATA
        CLR     <TCOR
        LDU     #BUFTXT
        LDA     #60
        LDB     #166
        JSR     TXT
        LDA     #178
        STA     <BY1
        LDA     #186
        STA     <BY2
        LDA     #1
        STA     <PCOR
        JSR     BAR_COR
        LDD     <RECORD
        JSR     FORMATA
        CLR     <TCOR
        LDU     #BUFTXT
        LDA     #60
        LDB     #178
        JMP     TXT

; MOSTRA_VIDAS: icones da vida extra, apagados sobre o fundo aceso
MOSTRA_VIDAS:
        LDA     #168
        STA     <BX1
        LDA     #248
        STA     <BX2
        LDA     #163
        STA     <BY1
        LDA     #178
        STA     <BY2
        LDA     #1
        STA     <PCOR
        JSR     BAR_COR
        CLR     <TCOR
        LDA     #168
        STA     <TX
        CLR     <CH             ; linha do icone
MV1:    LDX     #LINEBUF
        LDB     #10
MV2:    CLR     ,X+
        DECB
        BNE     MV2
        LDX     #ICONE_VIDA
        LDB     <CH
        ASLB
        ABX
        LDY     #LINEBUF
        LDB     <VIDAS
        BLE     MV4
        CMPB    #5
        BLS     MV3
        LDB     #5
MV3:    LDA     ,X
        STA     ,Y+
        LDA     1,X
        STA     ,Y+
        DECB
        BNE     MV3
MV4:    LDA     #10
        STA     <AN
        LDA     <CH
        ADDA    #163
        STA     <AY
        JSR     APLICA
        INC     <CH
        LDA     <CH
        CMPA    #16
        BNE     MV1
        RTS

; TELA_JOGO: moldura da area de jogo
TELA_JOGO:
        JSR     CLS
        CLR     <BX1
        CLR     <BY1
        LDA     #255
        STA     <BX2
        LDA     #191
        STA     <BY2
        LDA     #1
        STA     <PCOR
        JSR     BAR_COR
        LDA     #10
        STA     <BX1
        STA     <BY1
        LDA     #240
        STA     <BX2
        LDA     #160
        STA     <BY2
        CLR     <PCOR
        JSR     BAR_COR
        LDU     #S_ETE
        LDA     #244
        LDB     #104
        JSR     TXT_VERT
        LDU     #S_30ANOS
        LDA     #244
        LDB     #157
        JSR     TXT_VERT
        CLR     <TCOR
        LDU     #S_SCORE
        LDA     #12
        LDB     #166
        JSR     TXT
        LDU     #S_RECORD
        LDA     #12
        LDB     #178
        JMP     TXT

; NOVO_ITEM: X = endereco de (ON, X, Y), CHANCE = chance em 1000
NOVO_ITEM:
        PSHS    X
        LDX     #1000
        JSR     RAND_MOD
        PULS    X
        PSHS    D
        LDB     <CHANCE
        CLRA
        TST     <DIFIC
        BEQ     NI1
        LSRB                    ; chance / (dificuldade + 1)
NI1:    CMPD    ,S++
        BLS     NI9             ; rand >= chance
        TST     <VIDA_ON
        BNE     NI9
        TST     <POWER_ON
        BNE     NI9
        TST     <BONUS_ON
        BNE     NI9
        LDA     #1
        STA     ,X
        LDA     #14
        STA     2,X
NI2:    PSHS    X
        LDX     #214
        JSR     RAND_MOD
        PULS    X
        ADDB    #10
        CMPB    <INIMBASE
        BEQ     NI2
        STB     1,X
NI9:    RTS

; CAI_ITEM: X = (ON, X, Y), A = sprite
CAI_ITEM:
        TST     ,X
        BEQ     CI9
        STA     <SPRN
        LDA     2,X
        CMPA    #128
        BHS     CI2
        CMPA    #14
        BLS     CI1
        BSR     CI_XOR          ; apaga
CI1:    INC     2,X
        BSR     CI_XOR          ; desenha
        LDA     2,X
        CMPA    #128
        BLO     CI9
CI2:    CLR     ,X
        BSR     CI_XOR          ; apaga
        LDA     #14
        STA     2,X
CI9:    RTS
CI_XOR: LDA     1,X
        STA     <SPRX
        LDA     2,X
        STA     <SPRY
        PSHS    X
        JSR     SPR_XOR
        PULS    X,PC

; JOGO: uma partida
JOGO:
        JSR     TELA_JOGO
        CLR     <TIRODUP
        LDD     #0
        STD     <SCORE
        CLR     <ABATIDOS
        CLR     <VIDA_ON
        CLR     <POWER_ON
        CLR     <BONUS_ON
        LDA     #14
        STA     <VIDA_Y
        STA     <POWER_Y
        STA     <BONUS_Y
        LDA     #152
        STA     <NAVE_X
        LDA     #1
        STA     <NAVEVIS
        JSR     XOR_NAVE
        LDA     #5
        STA     <VIDAS
        CLR     <NOVOREC
        JSR     MOSTRA_VIDAS
        JSR     PLACAR

JG_ONDA:
        LDX     #214
        JSR     RAND_MOD
        ADDB    #10
        STB     <INIMBASE
        CLR     <ABATIDO
        LDA     #100
        STA     <CHANCE
        LDX     #VIDA_ON
        JSR     NOVO_ITEM
        LDA     #200
        STA     <CHANCE
        LDX     #POWER_ON
        JSR     NOVO_ITEM
        LDA     #200
        STA     <CHANCE
        LDX     #BONUS_ON
        JSR     NOVO_ITEM
        LDA     #10
        STA     <INIMIGO_Y
        CLR     <INIMVIS

JG_QUADRO:
        LDA     <VIDAS
        STA     <VANTES
        ; ---- inimigo desce oscilando
        TST     <INIMVIS
        BEQ     JQ1
        DEC     <INIMIGO_Y      ; apaga na posicao anterior (uma linha acima)
        JSR     XOR_INIMIGO
        INC     <INIMIGO_Y
JQ1:    LDB     <INIMIGO_Y
        CLRA
        LDX     #90
        JSR     DIVU            ; B = y % 90
        LDX     #COS20
        LDB     B,X
        SEX
        ADDB    <INIMBASE
        ADCA    #0
        CMPD    #11
        BGE     JQ2
        LDD     #11
JQ2:    CMPD    #224
        BLE     JQ3
        LDD     #224
JQ3:    STB     <INIMIGO_X
        JSR     XOR_INIMIGO
        LDA     #1
        STA     <INIMVIS

        ; ---- itens caindo
        LDX     #VIDA_ON
        LDA     #VIDAEXTRA
        JSR     CAI_ITEM
        LDX     #POWER_ON
        LDA     #POWERUP
        JSR     CAI_ITEM
        LDX     #BONUS_ON
        LDA     #BONUS
        JSR     CAI_ITEM

        ; ---- teclado
        TST     <NAVEVIS
        BEQ     JQ6
        JSR     ESQUERDA_OK
        BEQ     JQ4
        LDA     <NAVE_X
        CMPA    #10
        BLS     JQ4
        JSR     XOR_NAVE
        DEC     <NAVE_X
        JSR     XOR_NAVE
JQ4:    JSR     DIREITA_OK
        BEQ     JQ6
        LDA     <NAVE_X
        CMPA    #224
        BHS     JQ6
        JSR     XOR_NAVE
        INC     <NAVE_X
        JSR     XOR_NAVE
JQ6:
        ; ---- no modo dificil o inimigo atira
        TST     <DIFIC
        LBEQ    JQ10
        LDA     <INIMIGO_Y
        CMPA    #112
        LBHI    JQ10
        LDX     #1000
        JSR     RAND_MOD
        CMPD    #50
        LBHS    JQ10
        LDA     <TIRODUP
        STA     <GUARDA
        CLR     <TIRODUP
        LDA     <INIMIGO_X
        ADDA    #7
        STA     <LX
        LDA     <INIMIGO_Y
        ADDA    #16
        STA     <LYI
        LDA     #150
        STA     <LYF
        LDA     #1
        STA     <LPASSO
        STA     <LSOM
        JSR     LASER
        LDA     <GUARDA
        STA     <TIRODUP
        TST     <LACERTO
        BEQ     JQ10
        LDA     <NAVE_X
        LDB     <INIMIGO_X
        JSR     DISTANCIA
        CMPA    #8
        BHS     JQ10
        LDA     <NAVE_X
        ADDA    #8
        STA     <EXX
        LDA     #152
        STA     <EXY
        JSR     EXPLOSAO
        DEC     <VIDAS
        LDA     #152
        STA     <NAVE_X
        CLR     <NAVEVIS
        TST     <VIDAS
        BLE     JQ10
        INC     <NAVEVIS
        JSR     XOR_NAVE
JQ10:
        ; ---- tiro do jogador
        CLR     <PONTUOU
        JSR     TIRO_OK
        LBEQ    JQ20
        TST     <NAVEVIS
        LBEQ    JQ20
        JSR     TIRO
        STA     <RESULT
        CMPA    #1
        BNE     JQ12
        ; inimigo
        INC     <PONTUOU
        CLR     <INIMVIS
        LDA     <INIMIGO_X
        ADDA    #8
        STA     <EXX
        LDA     <INIMIGO_Y
        ADDA    #8
        STA     <EXY
        JSR     EXPLOSAO
        LDD     <SCORE
        ADDD    #100
        STD     <SCORE
        INC     <ABATIDOS
        LDA     #1
        STA     <ABATIDO
        LBRA    JQ20
JQ12:   CMPA    #2
        BNE     JQ13
        TST     <POWER_ON
        LBEQ    JQ20
        INC     <PONTUOU
        CLR     <POWER_ON
        LDA     <POWER_X
        LDB     <POWER_Y
        JSR     EXPLODE_ITEM
        LDD     <SCORE
        ADDD    #50
        STD     <SCORE
        LDA     #1
        STA     <TIRODUP
        BRA     JQ20
JQ13:   CMPA    #3
        BNE     JQ14
        TST     <BONUS_ON
        BEQ     JQ20
        INC     <PONTUOU
        CLR     <BONUS_ON
        LDA     <BONUS_X
        LDB     <BONUS_Y
        JSR     EXPLODE_ITEM
        LDD     <SCORE
        ADDD    #1000
        STD     <SCORE
        BRA     JQ20
JQ14:   CMPA    #4
        BNE     JQ20
        TST     <VIDA_ON
        BEQ     JQ20
        INC     <PONTUOU
        CLR     <VIDA_ON
        LDA     <VIDA_X
        LDB     <VIDA_Y
        JSR     EXPLODE_ITEM
        LDD     <SCORE
        ADDD    #500
        STD     <SCORE
        LDA     <VIDAS
        ADDA    #3
        STA     <VIDAS
JQ20:
        ; ---- vidas e placar
        LDA     <VIDAS
        CMPA    #5
        BLE     JQ21
        LDA     #5
        STA     <VIDAS
JQ21:   CMPA    <VANTES
        BEQ     JQ22
        JSR     MOSTRA_VIDAS
JQ22:   TST     <PONTUOU
        BEQ     JQ23
        JSR     PLACAR
JQ23:
        ; ---- ritmo
        LDB     <VELOC
        JSR     ESPERA_N
        INC     <INIMIGO_Y
        TST     <ABATIDO
        BNE     JQ30
        LDA     <INIMIGO_Y
        CMPA    #128
        LBLS    JG_QUADRO

        ; ---- o inimigo chegou ao fim da tela
JQ30:   TST     <ABATIDO
        BNE     JQ31
        CLR     <TIRODUP
        DEC     <INIMIGO_Y
        JSR     XOR_INIMIGO
        DEC     <VIDAS
        JSR     MOSTRA_VIDAS
JQ31:   CLR     <INIMVIS
        LDA     <VIDAS
        BLE     JQ32
        LDA     <ABATIDOS
        CMPA    #50
        LBLO    JG_ONDA
JQ32:   RTS

; EXPLODE_ITEM: A = x, B = y do item
EXPLODE_ITEM:
        ADDA    #8
        STA     <EXX
        ADDB    #8
        STB     <EXY
        JMP     EXPLOSAO

; FIM_DE_JOGO
FIM_DE_JOGO:
        LDA     #1
        STA     <TCOR
        LDA     #60
        STA     <TY
        LDU     #S_GAMEOVER
        LDA     <ABATIDOS
        CMPA    #50
        BNE     FJ1
        LDU     #S_PARABENS
FJ1:    LDA     #1
        LDB     #4
        JSR     CENTRA
        TST     <NOVOREC
        BEQ     FJ9
        LDU     #S_NOME
        LDA     #24
        LDB     #120
        JSR     TXT
        CLR     <NNOME
FJ2:    LDA     #126
        STA     <BX1
        LDA     #146
        STA     <BX2
        LDA     #120
        STA     <BY1
        LDA     #128
        STA     <BY2
        CLR     <PCOR
        JSR     BAR_COR
        LDX     #BUFTXT
        LDB     <NNOME
        CLR     B,X
        LDA     #1
        STA     <TCOR
        LDU     #BUFTXT
        LDA     #126
        LDB     #120
        JSR     TXT
        JSR     LE_TECLA
        CMPA    #13
        BEQ     FJ5
        CMPA    #8
        BNE     FJ3
        TST     <NNOME
        BEQ     FJ2
        DEC     <NNOME
        BRA     FJ2
FJ3:    CMPA    #' '
        BLO     FJ2
        LDB     <NNOME
        CMPB    #3
        BHS     FJ2
        LDX     #BUFTXT
        STA     B,X
        INC     <NNOME
        BRA     FJ2
FJ5:    LDX     #BUFTXT
        LDU     #NOME
        CLRB
FJ6:    LDA     #' '
        CMPB    <NNOME
        BHS     FJ7
        LDA     B,X
FJ7:    STA     B,U
        INCB
        CMPB    #3
        BNE     FJ6
        CLR     3,U
FJ9:    LDA     #1
        STA     <TCOR
        LDA     #150
        STA     <TY
        LDU     #S_RECOMECAR
        LDA     #2
        LDB     #1
        JSR     CENTRA
        JMP     ESPERA_TECLA

; ======================================================================
; telas
; ======================================================================

PERSONAGENS:
        JSR     CLS
        LDA     #1
        STA     <TCOR
        LDA     #10
        STA     <TY
        LDU     #S_PERSONAGENS
        CLRA
        LDB     #1
        JSR     CENTRA
        LDA     #40
        STA     <CY5
        LDA     #NAVE
        LDB     #10
        JSR     DESENHA
        LDA     #60
        STA     <CY5
        LDA     #INIMIGO
        LDB     #10
        JSR     DESENHA
        LDA     #80
        STA     <CY5
        LDA     #POWERUP
        LDB     #10
        JSR     DESENHA
        LDA     #100
        STA     <CY5
        LDA     #VIDAEXTRA
        LDB     #10
        JSR     DESENHA
        LDA     #120
        STA     <CY5
        LDA     #BONUS
        LDB     #10
        JSR     DESENHA
        LDU     #S_SUANAVE
        LDA     #40
        LDB     #44
        JSR     TXT
        LDU     #S_INIMIGO
        LDA     #40
        LDB     #64
        JSR     TXT
        LDU     #S_POWERUP
        LDA     #40
        LDB     #84
        JSR     TXT
        LDU     #S_VIDAEXTRA
        LDA     #40
        LDB     #104
        JSR     TXT
        LDU     #S_BONUS
        LDA     #40
        LDB     #124
        JSR     TXT
        LDA     #160
        STA     <TY
        LDU     #S_PRESSIONE3
        LDA     #3
        LDB     #1
        JSR     CENTRA
        JSR     ESPERA_TECLA
        JMP     CLS

INSTRUCOES:
        JSR     CLS
        LDA     #1
        STA     <TCOR
        LDA     #4
        STA     <TY
        LDU     #S_INSTRUCOES
        CLRA
        LDB     #1
        JSR     CENTRA
        LDU     #S_INSTR
        LDB     #16
IN1:    PSHS    B
        LDA     #2
        JSR     TXT             ; (U termina logo depois do texto)
        PULS    B
        ADDB    #8
        CMPB    #152
        BNE     IN1
        LDA     #53
        LDB     #156
        JSR     TXT
        LDA     #172
        STA     <TY
        LDU     #S_COMECAR
        CLRA
        LDB     #1
        JSR     CENTRA
        JMP     ESPERA_TECLA

VELOCIDADE:
        JSR     CLS
        LDA     #1
        STA     <TCOR
        LDA     #20
        STA     <TY
        LDU     #S_SELECIONE
        LDA     #1
        LDB     #1
        JSR     CENTRA
        LDU     #S_LENTO
        LDA     #15
        LDB     #40
        JSR     TXT
        LDU     #S_MEDIO
        LDA     #15
        LDB     #60
        JSR     TXT
        LDU     #S_RAPIDO
        LDA     #15
        LDB     #80
        JSR     TXT
        JSR     LE_TECLA
        LDB     #2              ; padrao: medio
        CMPA    #'1'
        BNE     VL1
        LDB     #4
VL1:    CMPA    #'3'
        BNE     VL2
        LDB     #1
VL2:    STB     <VELOC
        LDA     #140
        STA     <TY
        LDU     #S_PRESSIONE
        LDA     #1
        LDB     #1
        JSR     CENTRA
        JSR     ESPERA_TECLA
        ; ---- dificuldade
        JSR     CLS
        LDA     #20
        STA     <TY
        LDU     #S_DIFICULDADE
        LDA     #4
        LDB     #4
        JSR     CENTRA
        LDU     #S_FACIL
        LDA     #20
        LDB     #60
        JSR     TXT
        LDU     #S_DIFICIL
        LDA     #20
        LDB     #100
        JSR     TXT
        JSR     LE_TECLA
        CLR     <DIFIC
        CMPA    #'2'
        BNE     VL3
        INC     <DIFIC
VL3:    LDA     #140
        STA     <TY
        LDU     #S_PRESSIONE
        LDA     #1
        LDB     #1
        JMP     CENTRA

; ---------------------------------------------------------------- abertura
ETE_X   EQU     38
ETE_Y   EQU     11
ANOS_X  EQU     23
ANOS_Y  EQU     120

; COLUNA_TEXTO: U = texto, A = x inicial do texto, B = coluna da tela
;   (escala SX) -> A = bits da coluna (bit 7 = linha 0 da fonte)
COLUNA_TEXTO:
        STA     <TMPW
        SUBB    <TMPW
        BLO     CT0             ; antes do texto
        STB     <TMPW+1
        LDA     #6
        LDB     <SX
        MUL
        STB     <TCNT           ; largura de um caractere
        LDB     <TMPW+1
        CLRA
CT1:    CMPB    <TCNT
        BLO     CT2
        SUBB    <TCNT
        INCA
        BRA     CT1
CT2:    STA     <CK2            ; indice do caractere
        CLRA
CT3:    CMPB    <SX
        BLO     CT4
        SUBB    <SX
        INCA
        BRA     CT3
CT4:    STA     <TCOL           ; coluna dentro do caractere
        JSR     COMPRIMENTO
        CMPB    <CK2
        BLS     CT0             ; depois do texto
        LDB     <CK2
        LDB     B,U
        SUBB    #32
        CLRA
        ASLB
        ROLA
        ASLB
        ROLA
        ASLB
        ROLA
        ADDD    #FONTE
        TFR     D,X
        LDY     #MASK8
        LDB     <TCOL
        LDA     B,Y
        STA     <CMASK
        CLR     <CBITS
        LDB     #8
CT5:    LDA     ,X+
        ANDA    <CMASK
        BEQ     CT6
        ORCC    #$01
        BRA     CT7
CT6:    ANDCC   #$FE
CT7:    ROL     <CBITS
        DECB
        BNE     CT5
        LDA     <CBITS
        RTS
CT0:    CLRA
        RTS

ABERTURA:
        JSR     CLS
        CLR     <TIRODUP
        ; ---- a nave cruza a tela "escrevendo" ETE LAURO GOMES com o laser
        LDA     #1
        LDB     #3
        JSR     ESTILO          ; triplex 3 -> escala 2
        LDA     #24
        STA     <CX
        STA     <OLDX
        LDA     #40
        STA     <CY5
        LDA     #NAVE
        LDB     <CX
        JSR     DESENHA
AB1:    LDA     <CX
        CMPA    <OLDX
        BEQ     AB2
        LDA     #NAVE           ; apaga e redesenha
        LDB     <OLDX
        JSR     DESENHA
        LDA     #NAVE
        LDB     <CX
        JSR     DESENHA
AB2:    LDA     <CX
        STA     <OLDX
        STA     <NAVE_X
        ADDA    #7
        STA     <LX
        LDA     #35
        STA     <LYI
        LDA     #11
        STA     <LYF
        LDA     #$FF
        STA     <LPASSO
        LDA     #1
        STA     <LSOM
        JSR     LASER
        CLR     <CK
AB3:    LDU     #S_ETE
        LDA     #ETE_X
        LDB     <CX
        ADDB    #7
        ADDB    <CK
        JSR     COLUNA_TEXTO
        STA     <CBITS
        LDA     #15
        STA     <CH
AB4:    LDA     <CX
        ADDA    #7
        ADDA    <CK
        LDB     <CH
        ADDB    #ETE_Y
        JSR     PIXEL_ALEATORIO
        LDB     <CH
        LSRB
        LDY     #MASK8
        LDA     B,Y
        ANDA    <CBITS
        BEQ     AB5
        LDA     #1
AB5:    STA     <PCOR
        LDA     <CX
        ADDA    #7
        ADDA    <CK
        LDB     <CH
        ADDB    #ETE_Y
        JSR     PSET
        DEC     <CH
        BPL     AB4
        INC     <CK
        LDA     <CK
        CMPA    #2
        BNE     AB3
        LDA     <CX
        ADDA    #2
        STA     <CX
        CMPA    #214
        LBLO    AB1

        ; ---- nave e inimigo voltam juntos ate o meio
        LDA     #NAVE
        LDB     <OLDX
        JSR     DESENHA         ; apaga a nave
        LDA     #212
        STA     <CX
        STA     <OLDX
        LDA     #40
        STA     <CY5
        LDA     #NAVE
        LDB     <CX
        JSR     DESENHA
        LDA     #60
        STA     <CY5
        LDA     #INIMIGO
        LDB     <CX
        JSR     DESENHA
AB6:    JSR     ESPERA_QUADRO
        LDA     #40
        STA     <CY5
        LDA     #NAVE
        LDB     <CX
        JSR     DESENHA
        LDA     #60
        STA     <CY5
        LDA     #INIMIGO
        LDB     <CX
        JSR     DESENHA
        DEC     <CX
        LDA     #40
        STA     <CY5
        LDA     #NAVE
        LDB     <CX
        JSR     DESENHA
        LDA     #60
        STA     <CY5
        LDA     #INIMIGO
        LDB     <CX
        JSR     DESENHA
        LDA     <CX
        CMPA    #152
        BHI     AB6
        LDA     #152
        STA     <NAVE_X
        LDA     #160
        STA     <LX
        LDA     #58
        STA     <LYI
        LDA     #39
        STA     <LYF
        LDA     #$FF
        STA     <LPASSO
        LDA     #1
        STA     <LSOM
        JSR     LASER
        LDA     #160
        STA     <EXX
        LDA     #48
        STA     <EXY
        JSR     EXPLOSAO
        LDA     #60
        STA     <CY5
        LDA     #INIMIGO
        LDB     #152
        JSR     DESENHA         ; apaga o inimigo

        ; ---- o inimigo cruza a tela revelando "30 anos", com som
        LDA     #4
        LDB     #7
        JSR     ESTILO          ; gothic 8 -> escala 5
        LDA     #100
        STA     <CY5
        CLR     <CX
        LDA     #INIMIGO
        CLRB
        JSR     DESENHA
AB7:    CLR     <CK
AB8:    LDU     #S_30ANOS
        LDA     #ANOS_X
        LDB     <CX
        ADDB    #7
        ADDB    <CK
        JSR     COLUNA_TEXTO
        STA     <CBITS
        LDA     #39
        STA     <CA
        LDA     #5
        STA     <CH             ; contador de 5 pixels por linha da fonte
        LDA     #$01
        STA     <CMASK
AB9:    LDA     <CX
        ADDA    #7
        ADDA    <CK
        LDB     <CA
        ADDB    #ANOS_Y
        JSR     PIXEL_ALEATORIO
        LDA     <CBITS
        ANDA    <CMASK
        BEQ     AB10
        LDA     #1
AB10:   STA     <PCOR
        LDA     <CX
        ADDA    #7
        ADDA    <CK
        LDB     <CA
        ADDB    #ANOS_Y
        JSR     PSET
        DEC     <CH
        BNE     AB11
        LDA     #5
        STA     <CH
        ASL     <CMASK
AB11:   DEC     <CA
        BPL     AB9
        JSR     BIPE
        INC     <CK
        LDA     <CK
        CMPA    #2
        BNE     AB8
        LDA     #INIMIGO
        LDB     <CX
        JSR     DESENHA
        LDA     <CX
        ADDA    #2
        STA     <CX
        CMPA    #236
        BHS     AB12
        LDA     #INIMIGO
        LDB     <CX
        JSR     DESENHA
        LBRA    AB7
AB12:   CLR     PIA1A
        JSR     ESPERA_TECLA

        ; ---- fecha a tela como uma cortina
        CLR     <PCOR
        CLR     <BX1
        LDA     #255
        STA     <BX2
        CLR     <CA
AB13:   LDA     <CA
        STA     <BY1
        STA     <BY2
        JSR     BAR_COR
        LDA     #191
        SUBA    <CA
        STA     <BY1
        STA     <BY2
        JSR     BAR_COR
        INC     <CA
        LDA     <CA
        CMPA    #96
        BNE     AB13

        ; ---- creditos
        LDA     #1
        STA     <TCOR
        LDA     #40
        STA     <TY
        LDU     #S_ROBSON
        LDA     #4
        LDB     #2
        JSR     CENTRA
        LDA     #62
        STA     <TY
        LDU     #S_RICARDO
        LDA     #4
        LDB     #2
        JSR     CENTRA
        LDA     #82
        STA     <TY
        LDU     #S_ROGER
        LDA     #4
        LDB     #2
        JSR     CENTRA
        LDA     #150
        STA     <TY
        LDU     #S_APRESENTAM
        LDA     #1
        LDB     #3
        JSR     CENTRA
        JSR     ESPERA_TECLA
        JSR     CLS

        ; ---- titulo
        LDA     #20
        STA     <TY
        LDU     #S_ATACC
        LDA     #1
        LDB     #5
        JSR     CENTRA
        LDA     #10
        STA     <BX1
        LDA     #245
        STA     <BX2
        LDA     #55
        STA     <BY1
        STA     <BY2
        LDA     #1
        STA     <PCOR
        JSR     BAR_COR
        LDA     #58
        STA     <BY1
        STA     <BY2
        JSR     BAR_COR
        LDU     #S_DIREITOS
        LDA     #5
        LDB     #80
        JSR     TXT
        LDU     #S_TURMA
        LDA     #5
        LDB     #90
        JSR     TXT
        LDU     #S_ETE30
        LDA     #5
        LDB     #100
        JSR     TXT
        LDA     #150
        STA     <TY
        LDU     #S_SEGUIR
        CLRA
        LDB     #1
        JSR     CENTRA
        JSR     ESPERA_TECLA
        JMP     CLS

; ======================================================================
; textos
; ======================================================================
S_ETE:          FCC "ETE LAURO GOMES"
                FCB 0
S_30ANOS:       FCC "30 anos"
                FCB 0
S_ROBSON:       FCC "Robson dos Santos Franca"
                FCB 0
S_RICARDO:      FCC "Ricardo S. Silva"
                FCB 0
S_ROGER:        FCC "e Roger Alvarenga"
                FCB 0
S_APRESENTAM:   FCC "APRESENTAM ..."
                FCB 0
S_ATACC:        FCC "ATAC-C"
                FCB 0
S_DIREITOS:     FCC "ATAC-C(c) Todos os direitos reservados..."
                FCB 0
S_TURMA:        FCC "... a turma 2o. O da area de PD e"
                FCB 0
S_ETE30:        FCC " a ETE LAURO GOMES pelos seus 30 anos"
                FCB 0
S_SEGUIR:       FCC "Pressione uma tecla para seguir..."
                FCB 0
S_PERSONAGENS:  FCC "Personagens e valores :"
                FCB 0
S_SUANAVE:      FCC "Sua Nave"
                FCB 0
S_INIMIGO:      FCC "O Inimigo: 100 pontos"
                FCB 0
S_POWERUP:      FCC "Power Up: 50 pontos + poder de fogo"
                FCB 0
S_VIDAEXTRA:    FCC "Vida Extra: Mais uma vida"
                FCB 0
S_BONUS:        FCC "Bonus: 1000 pontos"
                FCB 0
S_PRESSIONE3:   FCC "Pressione qualquer tecla..."
                FCB 0
S_INSTRUCOES:   FCC "Instrucoes"
                FCB 0
S_INSTR:        FCC "Seu objetivo e' destruir as naves"
                FCB 0
                FCC "inimigas que sobrevoam sobre voce."
                FCB 0
                FCC ".Para isso voce dispoe de um canhao"
                FCB 0
                FCC " de longo alcance. Aperte <ESPACO> p/"
                FCB 0
                FCC "atirar. Utilize tambem as SETAS"
                FCB 0
                FCC "para se mover. Se destruir o"
                FCB 0
                FCC "(P) obtera mais dois tiros extras."
                FCB 0
                FCC "Ha', entretanto, um porem... se 5 "
                FCB 0
                FCC "naves descerem para o fim da tela..."
                FCB 0
                FCC "GAME OVER!! Tem um indicador abaixo "
                FCB 0
                FCC "que indica as naves que desceram,so"
                FCB 0
                FCC "que ao contrario... Assim se tem 2 "
                FCB 0
                FCC "naves significa que 3 ja desceram..."
                FCB 0
                FCC "De vez em quando esse simbolo cai na"
                FCB 0
                FCB "tela. Se destrui-lo, voce ",$22,"ganha",$22," 3 vi-",0
                FCC "das extras. Tem tambem um (B) que da "
                FCB 0
                FCC "1000 pontos se voce destrui-lo"
                FCB 0
                FCC "B O A   S O R T E   ! ! !"
                FCB 0
S_COMECAR:      FCC "Pressione qualquer tecla para comecar..."
                FCB 0
S_SELECIONE:    FCC "Selecione a velocidade"
                FCB 0
S_LENTO:        FCC "1. Lento"
                FCB 0
S_MEDIO:        FCC "2. Medio"
                FCB 0
S_RAPIDO:       FCC "3. Rapido"
                FCB 0
S_PRESSIONE:    FCC "Pressione qualquer tecla"
                FCB 0
S_DIFICULDADE:  FCC "Escolha a dificuldade"
                FCB 0
S_FACIL:        FCC "1. Facil"
                FCB 0
S_DIFICIL:      FCC "2. Dificil"
                FCB 0
S_SCORE:        FCC "SCORE :"
                FCB 0
S_RECORD:       FCC "RECORD:"
                FCB 0
S_GAMEOVER:     FCC "GAME OVER"
                FCB 0
S_PARABENS:     FCC "PARABENS !"
                FCB 0
S_NOME:         FCC "Entre seu nome :"
                FCB 0
S_RECOMECAR:    FCC "Aperte qualquer tecla p/ recomecar..."
                FCB 0

        .INCLUDE dados.asm

FIM_PROGRAMA:
        .ENT    inicio
