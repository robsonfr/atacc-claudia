; Inicializacao do ATAC-C para ZX Spectrum (chamado por RANDOMIZE USR 32768).
; O codigo fica em 0x8000 (memoria sem contencao) e as variaveis em 0xC000.
; Usa interrupcao em modo 2 propria, so para contar os quadros (50 Hz),
; sem depender da ROM nem do registrador IY.
        .module crt0
        .globl  _main
        .globl  _quadros
        .globl  l__INITIALIZER
        .globl  s__INITIALIZER
        .globl  s__INITIALIZED

        .area   _HEADER (ABS)
        .org    0x8000
        jp      inicio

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
        ld      sp, #0xFDF0
        ; zera as variaveis (0xC000 ate a pilha)
        ld      hl, #0xC000
        ld      de, #0xC001
        ld      bc, #0x3D00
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
        ; tabela do modo 2: 257 bytes 0xFD em 0xFE00, salto em 0xFDFD
        ld      hl, #0xFE00
        ld      de, #0xFE01
        ld      bc, #256
        ld      (hl), #0xFD
        ldir
        ld      a, #0xC3
        ld      (0xFDFD), a
        ld      hl, #isr
        ld      (0xFDFE), hl
        ld      a, #0xFE
        ld      i, a
        im      2
        call    gsinit
        ei
        call    _main
2$:
        halt
        jr      2$

isr:
        push    af
        push    hl
        ld      hl, (_quadros)
        inc     hl
        ld      (_quadros), hl
        pop     hl
        pop     af
        ei
        reti

        .area   _GSINIT
gsinit::
        .area   _GSFINAL
        ret
