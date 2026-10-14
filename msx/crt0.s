; Inicializacao do cartucho ROM de 32 KB (0x4000-0xBFFF) para MSX 1.
        .module crt0
        .globl  _main
        .globl  l__INITIALIZER
        .globl  s__INITIALIZER
        .globl  s__INITIALIZED

ENASLT  = 0x0024
RSLREG  = 0x0138
EXPTBL  = 0xFCC1
SLTTBL  = 0xFCC5

        .area   _HEADER (ABS)
        .org    0x4000
        .db     0x41, 0x42              ; "AB"
        .dw     inicio                  ; INIT
        .dw     0, 0, 0                 ; STATEMENT, DEVICE, TEXT
        .dw     0, 0, 0                 ; reservado

        .area   _HOME
        .area   _CODE
        .area   _INITIALIZER
        .area   _GSINIT
        .area   _GSFINAL
        .area   _DATA
        .area   _INITIALIZED
        .area   _BSEG
        .area   _BSS
        .area   _HEAP

        .area   _CODE
inicio:
        di
        ld      sp, #0xF380
        ; A ROM ja esta na pagina 1 (0x4000); liga o mesmo slot na pagina 2
        call    RSLREG
        rrca
        rrca
        and     #0x03                   ; slot primario da pagina 1
        ld      c, a
        ld      hl, #EXPTBL
        add     a, l
        ld      l, a
        ld      a, (hl)
        and     #0x80                   ; slot expandido?
        or      c
        ld      c, a
        ld      a, l
        add     a, #(SLTTBL - EXPTBL)
        ld      l, a
        ld      a, (hl)                 ; registro de subslot desse slot
        and     #0x0C                   ; subslot da pagina 1
        or      c
        ld      h, #0x80
        call    ENASLT
        di
        ; zera a RAM do programa (0xC000 ate a pilha)
        ld      hl, #0xC000
        ld      de, #0xC001
        ld      bc, #0x3000
        ld      (hl), #0
        ldir
        ; copia as variaveis inicializadas
        ld      bc, #l__INITIALIZER
        ld      a, b
        or      c
        jr      z, 1$
        ld      de, #s__INITIALIZED
        ld      hl, #s__INITIALIZER
        ldir
1$:
        call    gsinit
        ei
        call    _main
2$:
        halt
        jr      2$

        .area   _GSINIT
gsinit::
        .area   _GSFINAL
        ret
