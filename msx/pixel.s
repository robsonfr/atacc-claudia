; Rotinas de pixel em assembly para o SCREEN 2 (chamadas pelo atacc.c).
; Parametros em variaveis globais: _px, _py (coordenadas), _pc (cor 0-3).
        .module pixel
        .globl  _px, _py, _pc, _pm, _pn, _pbuf
        .globl  _pset_rapido, _ponto_aceso, _grupo, _linha_buf

        .area   _CODE

; HL = endereco do byte de padrao de (_px, _py); B = mascara do bit
endereco:
        ld      a, (_py)
        ld      c, a
        rrca
        rrca
        rrca
        and     #0x1F
        ld      h, a
        ld      a, (_px)
        ld      b, a
        and     #0xF8
        ld      l, a
        ld      a, c
        and     #7
        or      l
        ld      l, a
        ld      a, b
        and     #7
        ld      b, #0x80
        ret     z
1$:     srl     b
        dec     a
        jr      nz, 1$
        ret

; escreve A no endereco HL da VRAM
escreve:
        ld      c, a
        ld      a, l
        out     (0x99), a
        ld      a, h
        or      #0x40
        out     (0x99), a
        ld      a, c
        out     (0x98), a
        ret

; pset_rapido(): acende (_pc != 0, com a cor _pc) ou apaga o pixel
_pset_rapido::
        call    endereco
        di
        ld      a, l
        out     (0x99), a
        ld      a, h
        out     (0x99), a
        ld      a, (_pc)
        or      a
        nop
        in      a, (0x98)
        jr      z, 2$
        or      b
        call    escreve
        ld      a, (_pc)
        ld      e, a
        ld      d, #0
        push    hl
        ld      hl, #cor_byte
        add     hl, de
        ld      e, (hl)
        pop     hl
        set     5, h            ; tabela de cores = padroes + 0x2000
        ld      a, e
        call    escreve
        ei
        ret
2$:     ld      c, a
        ld      a, b
        cpl
        and     c
        call    escreve
        ei
        ret

; ponto_aceso(): devolve A = 1 se o pixel (_px, _py) esta aceso no bitmap
_ponto_aceso::
        call    endereco
        di
        ld      a, l
        out     (0x99), a
        ld      a, h
        out     (0x99), a
        ex      (sp), hl
        ex      (sp), hl
        in      a, (0x98)
        ei
        and     b
        ret     z
        ld      a, #1
        ret

; grupo(): aplica a mascara _pm ao grupo de 8 pixels que contem (_px, _py):
; com _pc != 0 acende os bits e pinta o grupo com a cor _pc; com _pc = 0 apaga
_grupo::
        call    endereco
        ld      a, (_pm)
        ld      b, a
        di
        ld      a, l
        out     (0x99), a
        ld      a, h
        out     (0x99), a
        ld      a, (_pc)
        or      a
        nop
        in      a, (0x98)
        jr      z, 3$
        or      b
        call    escreve
        ld      a, (_pc)
        ld      e, a
        ld      d, #0
        push    hl
        ld      hl, #cor_byte
        add     hl, de
        ld      e, (hl)
        pop     hl
        set     5, h
        ld      a, e
        call    escreve
        ei
        ret
3$:     ld      c, a
        ld      a, b
        cpl
        and     c
        call    escreve
        ei
        ret

; linha_buf(): aplica _pn mascaras de _pbuf aos grupos da linha _py,
; comecando no grupo de _px (multiplo de 8) e indo para a direita
_linha_buf::
        ld      a, (_pc)
        ld      e, a
        ld      d, #0
        ld      hl, #cor_byte
        add     hl, de
        ld      a, (hl)
        ld      (cor_atual_b), a
        ld      a, (_py)
        ld      c, a
        rrca
        rrca
        rrca
        and     #0x1F
        ld      h, a                    ; H = linha de caracteres
        ld      a, (_px)
        and     #0xF8
        ld      l, a
        ld      a, c
        and     #7
        or      l
        ld      l, a                    ; L = coluna | linha dentro do caractere
        ld      de, (_pbuf)
        ld      a, (_pn)
        ld      b, a
        or      a
        ret     z
4$:     ld      a, (de)
        or      a
        jr      z, 6$
        ld      c, a                    ; C = mascara
        di
        ld      a, l
        out     (0x99), a
        ld      a, h
        out     (0x99), a
        ld      a, (_pc)
        or      a
        nop
        in      a, (0x98)
        jr      z, 5$
        or      c
        ld      c, a
        ld      a, l
        out     (0x99), a
        ld      a, h
        or      #0x40
        out     (0x99), a
        ld      a, c
        out     (0x98), a
        ld      a, l
        out     (0x99), a
        ld      a, h
        or      #0x60                   ; tabela de cores (0x2000) + escrita
        out     (0x99), a
        ld      a, (cor_atual_b)
        out     (0x98), a
        ei
        jr      6$
5$:     ld      (tmp_b), a
        ld      a, c
        cpl
        ld      c, a
        ld      a, (tmp_b)
        and     c
        ld      c, a
        ld      a, l
        out     (0x99), a
        ld      a, h
        or      #0x40
        out     (0x99), a
        ld      a, c
        out     (0x98), a
        ei
6$:     inc     de
        ld      a, l
        add     a, #8
        ret     c                       ; passou da coluna 255
        ld      l, a
        djnz    4$
        ret

; cor do MSX no nibble alto, fundo preto: preto, verde, vermelho, amarelo
cor_byte:
        .db     0x11, 0x21, 0x81, 0xA1

        .area   _DATA
cor_atual_b:
        .ds     1
tmp_b:
        .ds     1
