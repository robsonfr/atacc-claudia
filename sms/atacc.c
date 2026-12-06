/*
 * ATAC-C para Sega Master System
 *
 * Port do ATAC-C (1994, Robson dos Santos Franca, Ricardo S. Silva e
 * Roger Alvarenga - ETE Lauro Gomes, turma 2o. O de PD) a partir do codigo
 * reconstruido em src/ourgame.c. As decisoes de projeto estao em
 * sms/docs/ (um documento por elemento do jogo; a lista em 15-decisoes.md).
 *
 *   - nave, inimigo e itens sao sprites de hardware com as cores originais
 *     do CGA (que existem exatas na paleta do Master System);
 *   - laser e explosao sao desenhados pixel a pixel numa reserva de tiles
 *     alocados sob demanda (o VDP nao tem modo bitmap);
 *   - a colisao e a do original ("ha pixel aceso no caminho do laser?"),
 *     com um getpixel que consulta a reserva e as mascaras dos sprites;
 *   - a area de jogo e o HUD sao 1:1 com o original; as outras telas foram
 *     reduzidas de 320 para 256 colunas (gera_dados.py);
 *   - direcional = SHIFTs, botao 1 = ALT; botao 2 pula a abertura.
 *
 * Compilar: make (SDCC 4.2 e devkitSMS; ver README.md)
 */

#include "SMSlib.h"
#include "dados.h"
#include <string.h>

typedef unsigned char u8;
typedef signed char   s8;
typedef unsigned int  u16;
typedef unsigned long u32;

SMS_EMBED_SEGA_ROM_HEADER(1994, 0);
SMS_EMBED_SDSC_HEADER(1, 0, 2026, 12, 6, "Robson, Ricardo e Roger", "ATAC-C",
                      "ETE Lauro Gomes, 30 anos (1994)");

__sfr __at 0x7F PSG;
__sfr __at 0xBE VDP_DADOS;

#define NOP() __asm nop __endasm
#define HALT() __asm halt __endasm

/* ------------------------------------------------------------------ */
/* tempo                                                               */
/* ------------------------------------------------------------------ */

volatile u16 quadros;                    /* quadros desde que ligou (60 Hz) */
static volatile u16 segundos;            /* time(NULL) do original */
static volatile u8 sub60;
static u16 semente_base;                 /* do tempo que o jogador levou na tela do DOS */

static void sfx_quadro(void);

static void isr_quadro(void)
{
    quadros++;
    if (++sub60 == 60) {
        sub60 = 0;
        segundos++;
    }
    sfx_quadro();
}

static void espera_quadros(u8 n)
{
    u16 t = quadros;
    while ((u16)(quadros - t) < n)
        HALT();
}

static void espera_ate(u16 t0, u8 n)
{
    while ((u16)(quadros - t0) < n)
        HALT();
}

/* ------------------------------------------------------------------ */
/* numeros aleatorios: o gerador do Turbo C                            */
/* ------------------------------------------------------------------ */

static u32 semente = 1;

static void tc_srand(u16 s)
{
    semente = s;
}

/* rand() do Turbo C: semente = semente * 0x015A4E35 + 1, devolve os bits
   16 a 30. A multiplicacao de 32 bits e feita byte a byte com tabelas de
   x*35h, x*4Eh e x*5Ah (o byte alto da constante e 1): ~900 ciclos, contra
   ~2.500 da rotina generica do SDCC. */
static u16 tc_rand(void) __naked __sdcccall(1)
{
    __asm
        ; bytes 0-1: m35[s0]
        ld  a, (_semente+0)
        ld  l, a
        ld  h, #0
        add hl, hl
        ld  de, #_rand_m35
        add hl, de
        ld  e, (hl)
        inc hl
        ld  d, (hl)
        ld  c, e
        ld  b, d
        ; + (m35[s1] + m4e[s0]) << 8
        ld  a, (_semente+1)
        ld  l, a
        ld  h, #0
        add hl, hl
        ld  de, #_rand_m35
        add hl, de
        ld  e, (hl)
        inc hl
        ld  d, (hl)
        push de
        ld  a, (_semente+0)
        ld  l, a
        ld  h, #0
        add hl, hl
        ld  de, #_rand_m4e
        add hl, de
        ld  e, (hl)
        inc hl
        ld  d, (hl)
        pop hl
        add hl, de
        ld  a, b
        add a, l
        ld  b, a
        ld  a, h
        adc a, #0
        ld  l, a
        ld  a, #0
        adc a, #0
        ld  h, a
        push hl
        ; + (m35[s2] + m4e[s1] + m5a[s0]) << 16
        ld  a, (_semente+2)
        ld  l, a
        ld  h, #0
        add hl, hl
        ld  de, #_rand_m35
        add hl, de
        ld  e, (hl)
        inc hl
        ld  d, (hl)
        push de
        ld  a, (_semente+1)
        ld  l, a
        ld  h, #0
        add hl, hl
        ld  de, #_rand_m4e
        add hl, de
        ld  e, (hl)
        inc hl
        ld  d, (hl)
        pop hl
        add hl, de
        push hl
        ld  a, (_semente+0)
        ld  l, a
        ld  h, #0
        add hl, hl
        ld  de, #_rand_m5a
        add hl, de
        ld  e, (hl)
        inc hl
        ld  d, (hl)
        pop hl
        add hl, de
        pop de
        add hl, de
        push hl
        push bc
        ; + (m35[s3] + m4e[s2] + m5a[s1] + s0) << 24, so o byte baixo
        ld  a, (_semente+3)
        ld  l, a
        ld  h, #0
        add hl, hl
        ld  de, #_rand_m35
        add hl, de
        ld  a, (hl)
        ld  c, a
        ld  a, (_semente+2)
        ld  l, a
        ld  h, #0
        add hl, hl
        ld  de, #_rand_m4e
        add hl, de
        ld  a, (hl)
        add a, c
        ld  c, a
        ld  a, (_semente+1)
        ld  l, a
        ld  h, #0
        add hl, hl
        ld  de, #_rand_m5a
        add hl, de
        ld  a, (hl)
        add a, c
        ld  c, a
        ld  a, (_semente+0)
        add a, c
        pop de
        pop hl
        add a, h
        ld  h, a
        ; + 1
        inc de
        ld  a, d
        or  a, e
        jr  nz, 00001$
        inc hl
    00001$:
        ld  (_semente+0), de
        ld  (_semente+2), hl
        ld  a, h
        and a, #0x7F
        ld  d, a
        ld  e, l
        ret
    __endasm;
}

static int iabs(int v)
{
    return v < 0 ? -v : v;
}

/* ------------------------------------------------------------------ */
/* som: PSG SN76489                                                    */
/* ------------------------------------------------------------------ */

static void psg_tom(u8 canal, u16 n)
{
    __asm di __endasm;
    PSG = 0x80 | (canal << 5) | (n & 0x0F);
    PSG = (n >> 4) & 0x3F;
    __asm ei __endasm;
}

static void nosound(void)
{
    PSG = 0x9F;
}

/* Gerador rapido (xorshift de 16 bits) para o que e so ruido visual ou
   sonoro: as cores do laser e da explosao e a frequencia dos bipes. O rand()
   do Turbo C, acima, fica para as regras (posicao do inimigo, itens, tiros
   do inimigo); com ele em cada pixel, o laser ficava duas vezes mais lento
   que no PC. */
static u16 rnd_x = 0xACE1;

static u8 rnd8(void)
{
    rnd_x ^= rnd_x << 7;
    rnd_x ^= rnd_x >> 9;
    rnd_x ^= rnd_x << 8;
    return (u8)rnd_x;
}

/* ~1.200 ciclos: completa, com o resto do laco do laser, o 1 ms do delay(1) */
static void espera_bipe(void) __naked
{
    __asm
        ld  b, #92
    00001$:
        djnz    00001$
        ret
    __endasm;
}

/* sound(rand() % 500 + 300); delay(1); nosound();
   No PC, cada bipe soa por 1 ms e o resto do laco (desprezivel num 386)
   passa com o alto-falante mudo. Aqui o tom muda de frequencia e fica
   soando ate o proximo bipe, e o laco todo leva ~1 ms; quem chama emudece
   no fim. O resultado e o mesmo zumbido de frequencias aleatorias, no
   mesmo ritmo (66 bipes = 4 quadros por coluna na abertura). */
static u8 bipe_curto;            /* na abertura: sem o atraso (doc 05, A1) */

static void bipe(void)
{
    psg_tom(0, psg_bipe[rnd8()]);
    PSG = 0x91;
    if (!bipe_curto)
        espera_bipe();
}

/* ---- explosao com ruido (doc 10): tocada pela interrupcao de quadro.
   Canal 3 = ruido; canal 2 (mudo) controla a altura do ruido branco. */
static volatile u8 sfx_fase, sfx_t, sfx_grave;
static u8 sfx_lfsr = 0x5A;

static void psg_ruido(u8 controle)
{
    PSG = 0xE0 | controle;
}

static void sfx_explosao(u8 grave)
{
    __asm di __endasm;
    sfx_grave = grave;
    sfx_t = 0;
    sfx_fase = 1;
    __asm ei __endasm;
}

static void sfx_quadro(void)
{
    u16 n;
    u8 at;
    if (!sfx_fase)
        return;
    if (sfx_fase == 1) {                      /* anel: chiado descendo */
        if (sfx_t == 0) {
            PSG = 0xDF;                       /* canal 2 mudo */
            psg_ruido(0x07);                  /* ruido branco, altura do canal 2 */
        }
        n = 0x030 + (u16)sfx_t * (sfx_grave ? 0x60 : 0x30);
        PSG = 0xC0 | (n & 0x0F);
        PSG = (n >> 4) & 0x3F;
        PSG = 0xF0 | (sfx_t >> 2);
        if (++sfx_t == 9) {
            sfx_fase = 2;
            sfx_t = 0;
        }
    } else if (sfx_fase == 2) {               /* quadrados: crepitar */
        sfx_lfsr = (sfx_lfsr >> 1) ^ ((sfx_lfsr & 1) ? 0xB8 : 0);
        at = 2 + (sfx_t >> 2);
        if (sfx_lfsr & 1)
            at += 6;
        PSG = 0xF0 | (at > 15 ? 15 : at);
        if (++sfx_t == 18) {
            sfx_fase = 3;
            sfx_t = 0;
            psg_ruido(sfx_grave ? 0x03 : 0x02);   /* ruido periodico grave */
            if (sfx_grave) {
                PSG = 0xC0 | 0x0F;
                PSG = 0x3F;
            }
        }
    } else {                                  /* ronco sumindo */
        at = 4 + (sfx_t >> (sfx_grave ? 1 : 0));
        PSG = 0xF0 | (at > 15 ? 15 : at);
        if (++sfx_t == (sfx_grave ? 22 : 11)) {
            PSG = 0xFF;
            sfx_fase = 0;
        }
    }
}

static void silencio(void)
{
    __asm di __endasm;
    sfx_fase = 0;
    PSG = 0x9F;
    PSG = 0xBF;
    PSG = 0xDF;
    PSG = 0xFF;
    __asm ei __endasm;
}

/* ------------------------------------------------------------------ */
/* video                                                               */
/* ------------------------------------------------------------------ */

#define COR_EXPLOSAO 4
#define COR_NOME     5
#define COR_CINZA    7

static const u8 cga[4] = { 0x00, 0x1D, 0x17, 0x1F };    /* preto, verde, vermelho, amarelo */
static const u8 paleta_fundo[16] = { 0x00, 0x1D, 0x17, 0x1F, 0x00, 0x1D, 0x00, 0x2A,
                                     0, 0, 0, 0, 0, 0, 0, 0 };
static const u8 paleta_spr[16] = { 0x00, 0x1D, 0x17, 0x1F, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };

/* escreve n bytes na VRAM respeitando o intervalo minimo do VDP com a
   imagem ligada */
static void vram_escreve(u16 end, const u8 *p, u8 n)
{
    SMS_setAddr(0x4000 | end);
    while (n--) {
        VDP_DADOS = *p++;
        NOP();
        NOP();
    }
}

static void mapa_poe(u8 cx, u8 cy, u16 tile)
{
    SMS_setTileatXY(cx, cy, tile);
}

/* glifo 1 bit por pixel -> tile com cores de frente e fundo */
static void glifo_tile(u16 tile, const u8 *g, u8 frente, u8 fundo)
{
    u8 b[32], r, p, bits;
    for (r = 0; r < 8; r++) {
        bits = g[r];
        for (p = 0; p < 4; p++)
            b[r * 4 + p] = (((frente >> p) & 1) ? bits : 0) | (((fundo >> p) & 1) ? (u8)~bits : 0);
    }
    vram_escreve(tile << 5, b, 32);
}

#define GLIFO8(c) (&fonte8[((u8)(c) - 32) * 8])
#define GLIFO6(c) (&fonte6[((u8)(c) - 32) * 8])

/* ---- sprites: tabela propria em RAM, escrita com escritas lentas, para
   poder atualizar a qualquer momento (sem esperar o VBlank) */
#define OBJ_NAVE    0
#define OBJ_INIMIGO 1
#define OBJ_POWERUP 2
#define OBJ_VIDA    3
#define OBJ_BONUS   4
#define OBJ_SETA    5
#define N_OBJ       4                    /* nave, inimigo, item, seta */

static u8 obj_vis[N_OBJ], obj_img[N_OBJ];
static int obj_x[N_OBJ], obj_y[N_OBJ];

static void sat_atualiza(void)
{
    u8 y[9], xt[16], n = 0, i, t;
    for (i = 0; i < N_OBJ; i++) {
        if (!obj_vis[i])
            continue;
        t = (T_SPR - 256) + obj_img[i] * 4;
        y[n] = obj_y[i] - 1;
        xt[n * 2] = obj_x[i];
        xt[n * 2 + 1] = t;
        n++;
        if (obj_img[i] != OBJ_SETA) {
            y[n] = obj_y[i] - 1;
            xt[n * 2] = obj_x[i] + 8;
            xt[n * 2 + 1] = t + 2;
            n++;
        }
    }
    y[n] = 0xD0;
    vram_escreve(0x3F00, y, n + 1);
    if (n)
        vram_escreve(0x3F80, xt, n * 2);
}

static void esconde_sprites(void)
{
    u8 i;
    for (i = 0; i < N_OBJ; i++)
        obj_vis[i] = 0;
    sat_atualiza();
}

static void objeto(u8 i, u8 img, int x, int y)
{
    obj_img[i] = img;
    obj_x[i] = x;
    obj_y[i] = y;
    obj_vis[i] = 1;
}

/* ---- reserva de tiles (doc 02) */
#define N_POOL 64
static u8 pool_px[N_POOL][32];
static u8 pool_usado[N_POOL];
static u16 pool_cel[N_POOL];
static u16 pool_fundo[N_POOL];
static u8 celula[768];                   /* 0 = tile da tela; senao indice + 1 */
static u8 clip_x0, clip_x1, clip_y0, clip_y1;

static void pool_zera(void)
{
    u16 i;
    for (i = 0; i < 768; i++)
        celula[i] = 0;
    for (i = 0; i < N_POOL; i++)
        pool_usado[i] = 0;
}

static u8 pool_aloca(u16 cel, u16 fundo)
{
    u8 p, k;
    for (p = 0; p < N_POOL; p++)
        if (!pool_usado[p])
            break;
    if (p == N_POOL)
        return 0;                        /* esgotou: o pixel e ignorado */
    pool_usado[p] = 1;
    pool_cel[p] = cel;
    pool_fundo[p] = fundo;
    for (k = 0; k < 32; k++)
        pool_px[p][k] = 0;
    vram_escreve((T_POOL + p) << 5, pool_px[p], 32);
    celula[cel] = p + 1;
    mapa_poe(cel & 31, cel >> 5, (T_POOL + p) | TILE_PRIORITY);
    return p + 1;
}

static void pool_libera(u8 p)
{
    u16 cel = pool_cel[p];
    pool_usado[p] = 0;
    celula[cel] = 0;
    mapa_poe(cel & 31, cel >> 5, pool_fundo[p]);
}

/* devolve a reserva os tiles que ficaram todos pretos */
static void pool_libera_vazios(void)
{
    u8 p, k;
    for (p = 0; p < N_POOL; p++) {
        if (!pool_usado[p])
            continue;
        for (k = 0; k < 32; k++)
            if (pool_px[p][k])
                break;
        if (k == 32)
            pool_libera(p);
    }
}

static const u8 bit_tab[8] = { 0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01 };

/* putpixel do BGI sobre a reserva. E a rotina mais quente do jogo (laser,
   explosao, abertura), por isso em assembly: muda o pixel na copia em RAM
   do tile e manda a linha do tile (4 bytes) para a VRAM, com o intervalo
   minimo entre escritas exigido com a imagem ligada.
   Entrada (sdcccall 1): HL = x, DE = y, cor na pilha (1 byte, que a
   funcao chamada tira da pilha). */
static u8 pp_cor;

static void putpixel(int x, int y, u8 c) __naked __sdcccall(1)
{
    (void)x; (void)y; (void)c;
    __asm
        pop bc                  ; endereco de retorno
        dec sp
        pop af                  ; A = cor (e tira o byte da pilha)
        push    bc
        ld  (_pp_cor), a
        ld  a, h
        or  a, d
        ret nz                  ; x ou y fora de 0..255
        ld  a, e
        cp  a, #192
        ret nc
        ld  a, (_clip_y0)
        ld  b, a
        ld  a, e
        cp  a, b
        ret c
        ld  a, (_clip_y1)
        cp  a, e
        ret c
        ld  a, (_clip_x0)
        ld  b, a
        ld  a, l
        cp  a, b
        ret c
        ld  a, (_clip_x1)
        cp  a, l
        ret c
        ld  c, l                ; C = x
        ld  b, e                ; B = y
        ; HL = celula: (y & F8h) * 4 + x / 8
        ld  a, b
        and a, #0xF8
        ld  l, a
        ld  h, #0
        add hl, hl
        add hl, hl
        ld  a, c
        rrca
        rrca
        rrca
        and a, #0x1F
        or  a, l
        ld  l, a
        push    hl
        ld  de, #_celula
        add hl, de
        ld  a, (hl)
        pop hl
        or  a, a
        jr  nz, 00001$
        ; celula preta: so aloca um tile se a cor nao for 0
        ld  a, (_pp_cor)
        or  a, a
        ret z
        push    bc
        ld  de, #0
        call    _pool_aloca
        pop bc
        or  a, a
        ret z
    00001$:
        dec a                   ; A = indice na reserva
        ld  l, a
        ld  h, #0
        add hl, hl
        add hl, hl
        add hl, hl
        add hl, hl
        add hl, hl
        ld  a, b
        and a, #7
        add a, a
        add a, a
        or  a, l
        ld  l, a                ; HL = p * 32 + (y & 7) * 4
        push    hl
        ld  de, #_pool_px
        add hl, de              ; HL = linha do tile em RAM
        ld  a, c
        and a, #7
        ld  e, a
        ld  d, #0
        ld  iy, #_bit_tab
        add iy, de
        ld  d, 0 (iy)           ; D = bit do pixel
        ld  a, (_pp_cor)
        ld  e, a                ; E = cor
        ld  a, d
        cpl
        ld  c, a                ; C = mascara
        ld  b, #3               ; planos 0 a 2 (o 3 fica sempre zero)
    00002$:
        ld  a, (hl)
        and a, c
        rr  e
        jr  nc, 00003$
        or  a, d
    00003$:
        ld  (hl), a
        inc hl
        djnz    00002$
        dec hl
        dec hl
        dec hl
        ex  de, hl              ; DE = linha em RAM
        pop hl
        ld  bc, #(0x4000 + T_POOL * 32)
        add hl, bc
        rst #0x08               ; endereco na VRAM
        ex  de, hl
        ld  a, (hl)
        out (#0xBE), a
        inc hl
        ld  a, (hl)
        nop
        out (#0xBE), a          ; 28 ciclos depois da anterior
        inc hl
        ld  a, (hl)
        nop
        out (#0xBE), a
        xor a, a
        nop
        nop
        nop
        out (#0xBE), a
        ret
    __endasm;
}

/* A = desenho, H = dy, L = dx (0..15): NZ se o pixel da mascara esta aceso */
static void mascara_bit(void) __naked
{
    __asm
        rrca
        rrca
        rrca
        and a, #0xE0            ; desenho * 32
        add a, h
        add a, h                ; + dy * 2
        ld  e, a
        ld  a, l
        cp  a, #8
        jr  c, 00001$
        inc e
        sub a, #8
    00001$:
        ld  d, #0
        ld  iy, #_mascaras
        add iy, de
        ld  e, a
        ld  hl, #_bit_tab
        add hl, de
        ld  a, (hl)
        and a, 0 (iy)
        ret
    __endasm;
}

/* getpixel do original: reserva (laser, explosao) + mascaras dos objetos
   (nave, inimigo e item). Entrada: HL = x, DE = y; saida: A = 0 ou 1. */
static u8 getpixel(int x, int y) __naked __sdcccall(1)
{
    (void)x; (void)y;
    __asm
        ld  a, h
        or  a, d
        jp  nz, 00001$
        ld  a, e
        cp  a, #192
        jp  nc, 00001$
        ld  c, l
        ld  b, e
        ld  a, b
        and a, #0xF8
        ld  l, a
        ld  h, #0
        add hl, hl
        add hl, hl
        ld  a, c
        rrca
        rrca
        rrca
        and a, #0x1F
        or  a, l
        ld  l, a
        ld  de, #_celula
        add hl, de
        ld  a, (hl)
        or  a, a
        jr  z, 00010$
        dec a
        ld  l, a
        ld  h, #0
        add hl, hl
        add hl, hl
        add hl, hl
        add hl, hl
        add hl, hl
        ld  a, b
        and a, #7
        add a, a
        add a, a
        or  a, l
        ld  l, a
        ld  de, #_pool_px
        add hl, de
        ld  a, (hl)
        inc hl
        or  a, (hl)
        inc hl
        or  a, (hl)
        ld  e, a
        ld  a, c
        and a, #7
        ld  hl, #_bit_tab
        add a, l
        ld  l, a
        adc a, h
        sub a, l
        ld  h, a
        ld  a, (hl)
        and a, e
        jp  nz, 00002$
    00010$:
        ld  a, (_obj_vis+0)
        or  a, a
        jr  z, 0020$
        ld  a, (_obj_x+0)
        ld  l, a
        ld  a, c
        sub a, l
        cp  a, #16
        jr  nc, 0020$
        ld  l, a
        ld  a, (_obj_y+0)
        ld  h, a
        ld  a, b
        sub a, h
        cp  a, #16
        jr  nc, 0020$
        ld  h, a
        ld  a, (_obj_img+0)
        call    _mascara_bit
        jp  nz, 00002$
    0020$:
        ld  a, (_obj_vis+1)
        or  a, a
        jr  z, 0021$
        ld  a, (_obj_x+2)
        ld  l, a
        ld  a, c
        sub a, l
        cp  a, #16
        jr  nc, 0021$
        ld  l, a
        ld  a, (_obj_y+2)
        ld  h, a
        ld  a, b
        sub a, h
        cp  a, #16
        jr  nc, 0021$
        ld  h, a
        ld  a, (_obj_img+1)
        call    _mascara_bit
        jp  nz, 00002$
    0021$:
        ld  a, (_obj_vis+2)
        or  a, a
        jr  z, 0022$
        ld  a, (_obj_x+4)
        ld  l, a
        ld  a, c
        sub a, l
        cp  a, #16
        jr  nc, 0022$
        ld  l, a
        ld  a, (_obj_y+4)
        ld  h, a
        ld  a, b
        sub a, h
        cp  a, #16
        jr  nc, 0022$
        ld  h, a
        ld  a, (_obj_img+2)
        call    _mascara_bit
        jp  nz, 00002$
    0022$:
    00001$:
        xor a, a
        ret
    00002$:
        ld  a, #1
        ret
    __endasm;
}

static void recorte(u8 x0, u8 y0, u8 x1, u8 y1)
{
    clip_x0 = x0;
    clip_y0 = y0;
    clip_x1 = x1;
    clip_y1 = y1;
}

/* ---- telas */

static void mapa_limpa(void)
{
    u16 i;
    SMS_setNextTileatXY(0, 0);
    for (i = 0; i < 768; i++)
        SMS_setTile(0);
}

static void tela_carrega(u8 id, u8 com_mapa)
{
    SMS_displayOff();
    esconde_sprites();
    silencio();
    SMS_loadBGPalette(paleta_fundo);
    SMS_mapROMBank(tela_banco[id]);
    SMS_load2bppTiles(tela_tiles[id], 0, tela_ntiles[id] * 16);
    if (com_mapa)
        SMS_loadTileMap(0, 0, tela_mapa[id], 768 * 2);
    else
        mapa_limpa();
    pool_zera();
    recorte(0, 0, 255, 191);
}

/* esconde (ou mostra) as fileiras de celulas y0..y1 de uma tela */
static void fileiras(u8 id, u8 y0, u8 y1, u8 mostra)
{
    u8 x, y;
    const u16 *m = tela_mapa[id];
    SMS_mapROMBank(tela_banco[id]);
    for (y = y0; y <= y1; y++)
        for (x = 0; x < 32; x++)
            mapa_poe(x, y, mostra ? m[y * 32 + x] : 0);
}

/* ------------------------------------------------------------------ */
/* controle                                                            */
/* ------------------------------------------------------------------ */

#define BOTOES (PORT_A_KEY_1 | PORT_A_KEY_2)

static u16 teclas(void)
{
    return SMS_getKeysStatus();
}

/* wait_key(): espera soltar, espera um botao; devolve os botoes */
static u16 espera_botao(void)
{
    u16 k;
    while (teclas() & BOTOES)
        HALT();
    espera_quadros(2);
    while (!((k = teclas()) & BOTOES)) {
        semente_base++;
        HALT();
    }
    return k;
}

/* ------------------------------------------------------------------ */
/* laser e explosao                                                    */
/* ------------------------------------------------------------------ */

u8 powered_up;                          /* global: os testes leem e mudam */
int ship_x;                              /* globais: os testes leem estas posicoes */
int enemy_x, enemy_y;

/* line(x, y0, x, y1, 0) para os pixels da coluna de celulas de x cujos
   bits estao em "bits" (1 ou 2 colunas vizinhas): apaga na copia em RAM e
   reenvia cada tile alterado uma vez so */
static void apaga_colunas(u8 x, u8 bits, int y0, int y1)
{
    u8 y, ya, yb, p, *q, nb = ~bits;
    u16 cel;
    if (y0 > y1) {
        int t = y0;
        y0 = y1;
        y1 = t;
    }
    if (y0 < 0)
        y0 = 0;
    if (y1 > 191)
        y1 = 191;
    if (y0 > y1)
        return;
    ya = (u8)y0;
    yb = (u8)y1;
    for (y = ya & 0xF8; y <= yb; y += 8) {
        cel = ((u16)y << 2) | (x >> 3);
        p = celula[cel];
        if (p) {
            p--;
            q = pool_px[p];
            for (ya = 0; ya < 8; ya++, q += 4)
                if (y + ya >= (u8)y0 && y + ya <= yb) {
                    q[0] &= nb;
                    q[1] &= nb;
                    q[2] &= nb;
                }
            vram_escreve((T_POOL + p) << 5, pool_px[p], 32);
        }
        if (y >= 184)
            break;
    }
}

static void linha_preta(int x, int y0, int y1)
{
    if ((u16)x < 256)
        apaga_colunas((u8)x, bit_tab[x & 7], y0, y1);
}

/* raio laser vertical; devolve 1 se encontrou algum pixel aceso (doc 09) */
static u8 draw_laser(int x, int y_ini, int y_fim, int passo, u8 som)
{
    int y;
    u8 k, acertou = 0, desce = passo > 0;

    for (y = y_ini + 8; desce ? y <= y_fim : y >= y_fim; y += passo) {
        for (k = 0; k < 2; k++) {
            if (powered_up) {
                if (getpixel(ship_x + 3, y) || getpixel(ship_x + 12, y))
                    acertou = 1;
                putpixel(ship_x + 3, y, rnd8() & 3);
                putpixel(ship_x + 12, y, rnd8() & 3);
            }
            if (desce ? y >= y_ini : y <= y_ini) {
                if (getpixel(x + k, y))
                    acertou = 1;
                putpixel(x + k, y, rnd8() & 3);
            }
            if (som)
                bipe();
        }
    }
    if (som)
        nosound();
    if ((x & 7) != 7 && (u16)x < 255)
        apaga_colunas((u8)x, bit_tab[x & 7] | bit_tab[(x & 7) + 1], y_ini, y_fim);
    else {
        linha_preta(x, y_ini, y_fim);
        linha_preta(x + 1, y_ini, y_fim);
    }
    if (powered_up) {
        linha_preta(ship_x + 3, y_ini + 8, y_fim);
        linha_preta(ship_x + 12, y_ini + 8, y_fim);
    }
    pool_libera_vazios();
    return acertou;
}

/* explosao circular centrada em (x, y) (doc 10). obj: objeto atingido,
   escondido quando os quadrados o cobrem (o bar() preto do original) */
static void circ_explosion(int x, int y, s8 obj)
{
    u8 r, j, f;
    int k;

    sfx_explosao(obj == OBJ_NAVE);
    for (r = 0; r <= 8; r++) {
        for (j = 0; j < 15; j++) {
            if (r > 2)
                putpixel(x + exp_dx[(r - 2) * 15 + j], y + exp_dy[(r - 2) * 15 + j], 0);
            putpixel(x + exp_dx[r * 15 + j], y + exp_dy[r * 15 + j], rnd8() & 3);
        }
        espera_quadros(1);
    }
    for (r = 6; r <= 8; r++)
        for (j = 0; j < 15; j++)
            putpixel(x + exp_dx[r * 15 + j], y + exp_dy[r * 15 + j], 0);

    if (obj >= 0) {
        obj_vis[obj] = 0;
        sat_atualiza();
    }
    /* quadrados que crescem e piscam: desenhados uma vez com a cor 4 da
       paleta, que muda de valor a cada quadro */
    for (r = 0; r <= 8; r++) {
        for (k = -r; k <= r; k++) {
            putpixel(x + k, y - r, COR_EXPLOSAO);
            putpixel(x + k, y + r, COR_EXPLOSAO);
            putpixel(x - r, y + k, COR_EXPLOSAO);
            putpixel(x + r, y + k, COR_EXPLOSAO);
        }
        for (f = 0; f < 2; f++) {
            SMS_setBGPaletteColor(COR_EXPLOSAO, cga[rnd8() & 3]);
            espera_quadros(1);
        }
    }
    for (k = -8; k <= 8; k++)
        for (j = 0; j <= 16; j++)
            putpixel(x + k, y - 8 + j, 0);
    pool_libera_vazios();
}

/* ------------------------------------------------------------------ */
/* tela do DOS (doc 05)                                                */
/* ------------------------------------------------------------------ */

static u8 dos_buf[32 * 8];               /* linha atual, 1 bit por pixel */
static u8 dos_lin, dos_col;

static void dos_celula(u8 cx)
{
    u8 g[8], r;
    for (r = 0; r < 8; r++)
        g[r] = dos_buf[cx * 8 + r];
    glifo_tile(1 + dos_lin * 32 + cx, g, COR_CINZA, 0);
    mapa_poe(cx, dos_lin, 1 + dos_lin * 32 + cx);
}

static void dos_char_em(u8 col, char ch)
{
    u16 x = 4 + col * 6;
    u8 cx = x >> 3, s = x & 7, r;
    const u8 *g = GLIFO6(ch);
    u16 m, v;
    for (r = 0; r < 8; r++) {
        m = (u16)0xFC00 >> s;                      /* 6 pixels */
        v = (u16)(g[r] & 0xFC) << 8 >> s;
        dos_buf[cx * 8 + r] = (dos_buf[cx * 8 + r] & ~(m >> 8)) | (v >> 8);
        if (cx < 31)
            dos_buf[(cx + 1) * 8 + r] = (dos_buf[(cx + 1) * 8 + r] & ~(m & 0xFF)) | (v & 0xFF);
    }
    dos_celula(cx);
    if (s > 2 && cx < 31)
        dos_celula(cx + 1);
}

static void dos_nova_linha(void)
{
    u16 i;
    dos_lin++;
    dos_col = 0;
    for (i = 0; i < sizeof(dos_buf); i++)
        dos_buf[i] = 0;
}

static void dos_escreve(const char *s, u8 pausa)
{
    while (*s) {
        if (*s == '\n')
            dos_nova_linha();
        else
            dos_char_em(dos_col++, *s);
        s++;
        if (pausa)
            espera_quadros(pausa);
    }
}

/* cursor piscando ate passarem n quadros (ou ate um botao, se n == 0) */
static void dos_cursor(u16 n)
{
    u16 t0 = quadros;
    u8 aceso = 0;
    for (;;) {
        if (((quadros - t0) & 15) == 0 || ((quadros - t0) & 15) == 8) {
            aceso = !aceso;
            dos_char_em(dos_col, aceso ? '_' : ' ');
        }
        if (n && (u16)(quadros - t0) >= n)
            break;
        if (!n && (teclas() & BOTOES))
            break;
        if (!n)
            semente_base++;
        HALT();
    }
    dos_char_em(dos_col, ' ');
}

static void tela_dos(void)
{
    SMS_displayOff();
    SMS_loadBGPalette(paleta_fundo);
    mapa_limpa();
    vram_escreve(0, pool_px[0], 32);     /* tile 0 preto (pool_px ainda zerado) */
    dos_lin = 0;
    dos_col = 0;
    SMS_displayOn();
    espera_quadros(30);
    dos_escreve("C:\\>", 0);
    dos_cursor(60);
    dos_escreve("OURGAME.EXE", 7);
    dos_cursor(20);
    dos_nova_linha();
    dos_escreve("\n Aguarge o carregamento dos desenhos...", 0);
    dos_cursor(50);
    dos_escreve("\n Carregamento concluido", 0);
    dos_escreve("\n Aperte um botao para iniciar", 0);
    while (teclas() & BOTOES)
        HALT();
    dos_cursor(0);
}

/* ------------------------------------------------------------------ */
/* abertura (doc 05)                                                   */
/* ------------------------------------------------------------------ */

static u8 pular;                         /* botao 2 pula a abertura */

static u8 quer_pular(void)
{
    if (teclas() & PORT_A_KEY_2)
        pular = 1;
    return pular;
}

/* tile 2bpp da ROM (HL) -> tile_tmp em 4bpp, so com os bits de rev_mascara;
   devolve (A) o OU de todos os bytes: 0 se o resultado e todo preto */
static u8 rev_mascara;
static u8 tile_tmp[32];

static u8 mascara_tile(const u8 *t) __naked __sdcccall(1)
{
    (void)t;
    __asm
        ld  de, #_tile_tmp
        ld  a, (_rev_mascara)
        ld  c, a
        ld  b, #0               ; B = OU dos bytes
        ld  a, (hl)
        and a, c
        ld  (de), a
        inc de
        or  a, b
        ld  b, a
        inc hl
        ld  a, (hl)
        and a, c
        ld  (de), a
        inc de
        or  a, b
        ld  b, a
        inc hl
        xor a, a
        ld  (de), a
        inc de
        ld  (de), a
        inc de
        ld  a, (hl)
        and a, c
        ld  (de), a
        inc de
        or  a, b
        ld  b, a
        inc hl
        ld  a, (hl)
        and a, c
        ld  (de), a
        inc de
        or  a, b
        ld  b, a
        inc hl
        xor a, a
        ld  (de), a
        inc de
        ld  (de), a
        inc de
        ld  a, (hl)
        and a, c
        ld  (de), a
        inc de
        or  a, b
        ld  b, a
        inc hl
        ld  a, (hl)
        and a, c
        ld  (de), a
        inc de
        or  a, b
        ld  b, a
        inc hl
        xor a, a
        ld  (de), a
        inc de
        ld  (de), a
        inc de
        ld  a, (hl)
        and a, c
        ld  (de), a
        inc de
        or  a, b
        ld  b, a
        inc hl
        ld  a, (hl)
        and a, c
        ld  (de), a
        inc de
        or  a, b
        ld  b, a
        inc hl
        xor a, a
        ld  (de), a
        inc de
        ld  (de), a
        inc de
        ld  a, (hl)
        and a, c
        ld  (de), a
        inc de
        or  a, b
        ld  b, a
        inc hl
        ld  a, (hl)
        and a, c
        ld  (de), a
        inc de
        or  a, b
        ld  b, a
        inc hl
        xor a, a
        ld  (de), a
        inc de
        ld  (de), a
        inc de
        ld  a, (hl)
        and a, c
        ld  (de), a
        inc de
        or  a, b
        ld  b, a
        inc hl
        ld  a, (hl)
        and a, c
        ld  (de), a
        inc de
        or  a, b
        ld  b, a
        inc hl
        xor a, a
        ld  (de), a
        inc de
        ld  (de), a
        inc de
        ld  a, (hl)
        and a, c
        ld  (de), a
        inc de
        or  a, b
        ld  b, a
        inc hl
        ld  a, (hl)
        and a, c
        ld  (de), a
        inc de
        or  a, b
        ld  b, a
        inc hl
        xor a, a
        ld  (de), a
        inc de
        ld  (de), a
        inc de
        ld  a, (hl)
        and a, c
        ld  (de), a
        inc de
        or  a, b
        ld  b, a
        inc hl
        ld  a, (hl)
        and a, c
        ld  (de), a
        inc de
        or  a, b
        ld  b, a
        inc hl
        xor a, a
        ld  (de), a
        inc de
        ld  (de), a
        inc de
        ld  a, b
        ret
    __endasm;
}

/* Revela os titulos ate a coluna x (inclusive) na coluna de celulas de x,
   fileiras cy0..cy1: cada celula recebe o tile final mascarado (so os pixels
   a esquerda da frente), numa celula da reserva. O banco dos titulos ja
   esta mapeado. */
static void revela_ate(u8 x, u8 cy0, u8 cy1)
{
    u8 cy, p, k;
    u16 cel;
    rev_mascara = (u8)(0xFF00 >> ((x & 7) + 1));
    for (cy = cy0; cy <= cy1; cy++) {
        cel = ((u16)cy << 5) | (x >> 3);
        k = mascara_tile(&tiles_titulos[mapa_titulos[cel] << 4]);
        p = celula[cel];
        if (!p) {
            if (!k)
                continue;
            p = pool_aloca(cel, 0);
            if (!p)
                continue;
        }
        p--;
        memcpy(pool_px[p], tile_tmp, 32);
        vram_escreve((T_POOL + p) << 5, tile_tmp, 32);
    }
}

/* a celula volta a mostrar o tile final dos titulos */
static void celula_final(u8 cx, u8 cy)
{
    u16 cel = ((u16)cy << 5) | cx;
    u8 p = celula[cel];
    if (p) {
        pool_usado[p - 1] = 0;
        celula[cel] = 0;
    }
    mapa_poe(cx, cy, mapa_titulos[cel]);
}

static void fecha_coluna(u8 cx, u8 cy0, u8 cy1)
{
    u8 cy;
    for (cy = cy0; cy <= cy1; cy++)
        celula_final(cx, cy);
}

static volatile u8 cortina_a;

static void cortina_linha(void)
{
    u8 v = SMS_getVCount();
    if (v + 1 >= cortina_a && v + 1 < 192 - cortina_a)
        SMS_displayOn();
    else
        SMS_displayOff();
}

static void cortina_quadro(void)
{
    isr_quadro();
    if (cortina_a)
        SMS_displayOff();
}

static void cortina(void)
{
    u8 a;
    SMS_setLineInterruptHandler(cortina_linha);
    SMS_setLineCounter(3);                   /* interrupcao a cada 4 linhas */
    cortina_a = 0;
    SMS_setFrameInterruptHandler(cortina_quadro);
    SMS_enableLineInterrupt();
    for (a = 4; a <= 96; a += 4) {
        cortina_a = a;
        espera_quadros(1);
    }
    espera_quadros(1);
    SMS_disableLineInterrupt();
    SMS_setFrameInterruptHandler(isr_quadro);
    SMS_displayOff();
}

static void abertura(void)
{
    int x, k;
    u8 c, c_ant;
    u16 t0;

    pular = 0;
    bipe_curto = 1;
    tela_carrega(TELA_TITULOS, 0);
    SMS_displayOn();
    powered_up = 0;

    /* 1. a nave escreve ETE LAURO GOMES com o laser */
    c_ant = 0xFF;
    for (x = 38; x <= 212 && !quer_pular(); x++) {
        t0 = quadros;
        c = x >> 3;
        if (c != c_ant) {
            if (c_ant != 0xFF)
                fecha_coluna(c_ant, 1, 4);
            c_ant = c;
        }
        objeto(OBJ_NAVE, OBJ_NAVE, x - 6, 40);
        sat_atualiza();
        draw_laser(x, 35, 11, -1, 1);
        if (((x + 1) & 7) == 0)
            revela_ate(x, 1, 4);
        revela_ate(x + 1, 1, 4);
        espera_ate(t0, 4);
    }
    if (!pular) {
        fecha_coluna(c_ant, 1, 4);
        fecha_coluna(c_ant + 1, 1, 4);
    }

    /* 2. nave e inimigo voltam juntos ate o meio */
    for (k = 206; k >= 122 && !quer_pular(); k--) {
        objeto(OBJ_NAVE, OBJ_NAVE, k, 40);
        objeto(OBJ_INIMIGO, OBJ_INIMIGO, k, 60);
        sat_atualiza();
        espera_quadros(1);
    }

    /* 3. o inimigo atira na nave, que explode */
    if (!pular) {
        draw_laser(128, 58, 39, -1, 1);
        circ_explosion(128, 48, OBJ_NAVE);
        obj_vis[OBJ_INIMIGO] = 0;
        sat_atualiza();
    }

    /* 4. o inimigo revela "30 anos", com som */
    c_ant = 0xFF;
    for (x = 8; x <= 251 && !quer_pular(); x++) {
        t0 = quadros;
        c = x >> 3;
        if (c != c_ant) {
            if (c_ant != 0xFF)
                fecha_coluna(c_ant, 15, 23);
            c_ant = c;
        }
        objeto(OBJ_INIMIGO, OBJ_INIMIGO, x - 6, 100);
        sat_atualiza();
        revela_ate(x, 15, 23);
        /* chuvisco na frente, de baixo para cima, com um bipe a cada 4 */
        for (k = 185; k >= 120; k--) {
            putpixel(x + 1, k, rnd8() & 3);
            if ((k & 3) == 0)
                bipe();
        }
        espera_ate(t0, 3);
    }
    if (!pular) {
        fecha_coluna(c_ant, 15, 23);
        obj_vis[OBJ_INIMIGO] = 0;
        sat_atualiza();
        nosound();
        espera_botao();

        /* 6. cortina */
        cortina();

        /* 7. creditos */
        tela_carrega(TELA_CREDITOS, 1);
        SMS_displayOn();
        espera_botao();
    }
    nosound();
    bipe_curto = 0;

    /* 8. titulo */
    tela_carrega(TELA_TITULO, 1);
    SMS_displayOn();
    espera_botao();
}

/* ------------------------------------------------------------------ */
/* menus (doc 06)                                                      */
/* ------------------------------------------------------------------ */

static const u8 velos[3] = { 4, 2, 1 };  /* 60, 30 e 10 ms: quadros de 60 Hz */
static u8 velocidade = 2, dificuldade;

static void personagens(void)
{
    tela_carrega(TELA_PERSONAGENS, 1);
    SMS_displayOn();
    espera_botao();
}

/* cursor (seta) entre n opcoes; devolve a escolhida */
static u8 escolhe(u8 n, u8 atual, u8 x, const u8 *ys)
{
    u16 k, ant = 0xFFFF;
    while (teclas() & BOTOES)
        HALT();
    for (;;) {
        objeto(3, OBJ_SETA, x, ys[atual]);
        sat_atualiza();
        k = teclas();
        if ((k & PORT_A_KEY_UP) && !(ant & PORT_A_KEY_UP) && atual > 0)
            atual--;
        if ((k & PORT_A_KEY_DOWN) && !(ant & PORT_A_KEY_DOWN) && atual < n - 1)
            atual++;
        if (k & PORT_A_KEY_1)
            break;
        ant = k;
        semente_base++;
        HALT();
    }
    return atual;
}

static const u8 ys_vel[3] = { 47, 67, 87 };
static const u8 ys_dif[2] = { 74, 114 };

static void level(void)
{
    u8 c;
    tela_carrega(TELA_DIFICULDADE, 1);
    fileiras(TELA_DIFICULDADE, 17, 21, 0);
    SMS_displayOn();
    c = escolhe(2, 0, 2, ys_dif);
    dificuldade = c;
    fileiras(TELA_DIFICULDADE, 17, 21, 1);
    espera_quadros(30);
}

static void speed(void)
{
    u8 c;
    tela_carrega(TELA_VELOCIDADE, 1);
    fileiras(TELA_VELOCIDADE, 17, 21, 0);
    SMS_displayOn();
    c = escolhe(3, 1, 0, ys_vel);
    velocidade = velos[c];
    fileiras(TELA_VELOCIDADE, 17, 21, 1);
    espera_botao();
    level();
}

static void story(void)
{
    tela_carrega(TELA_INSTRUCOES, 1);
    SMS_displayOn();
    espera_botao();
}

/* ------------------------------------------------------------------ */
/* jogo (doc 08)                                                       */
/* ------------------------------------------------------------------ */

u32 score, record = 5000;                /* globais: os testes leem e mudam */
char r_name[4] = "ROB";
s8 lives;
u8 enemy_count;
static u8 hit_enemy, score_changed, br_record;
static int enemy_center;
static u8 enemy_frac;
static u8 dr_oneup, dr_powerup, dr_bonus;
static int oneup_x, oneup_y, pup_x, pup_y, bonus_x, bonus_y;
static s8 vidas_na_tela;

/* tiles do HUD carregados em tempo de execucao */
#define F_DIG    (T_FONTES)               /* 0-9 e espaco: preto sobre vermelho */
#define F_ICONE  (T_FONTES + 11)          /* 4 tiles da vida */
#define F_LETRA  (T_FONTES + 15)          /* LETRAS: cor 5 sobre vermelho */
static const char LETRAS[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ 0123456789.!@";
#define N_LETRAS 40
#define F_VERMELHO (F_LETRA + 26)         /* o espaco do conjunto de letras */

static u8 letra_idx(char ch)
{
    u8 i;
    for (i = 0; i < N_LETRAS; i++)
        if (LETRAS[i] == ch)
            return i;
    return 26;
}

static void hud(void)
{
    u8 i;
    tela_carrega(TELA_HUD, 1);
    for (i = 0; i < 10; i++)
        glifo_tile(F_DIG + i, GLIFO8('0' + i), 0, 2);
    glifo_tile(F_DIG + 10, GLIFO8(' '), 0, 2);
    SMS_load2bppTiles(icone_vida, F_ICONE, 4 * 16);
    for (i = 0; i < N_LETRAS; i++)
        glifo_tile(F_LETRA + i, GLIFO8(LETRAS[i]), COR_NOME, 2);
    recorte(8, 8, 239, 159);
    vidas_na_tela = -1;
    SMS_displayOn();
}

static void mostra_vidas(void)
{
    u8 i, cx;
    if (vidas_na_tela == lives)
        return;
    vidas_na_tela = lives;
    for (i = 0; i < 5; i++) {
        cx = 20 + i * 2;
        if ((s8)i < lives) {
            mapa_poe(cx, 20, F_ICONE);
            mapa_poe(cx + 1, 20, F_ICONE + 1);
            mapa_poe(cx, 21, F_ICONE + 2);
            mapa_poe(cx + 1, 21, F_ICONE + 3);
        } else {
            mapa_poe(cx, 20, F_VERMELHO);
            mapa_poe(cx + 1, 20, F_VERMELHO);
            mapa_poe(cx, 21, F_VERMELHO);
            mapa_poe(cx + 1, 21, F_VERMELHO);
        }
    }
}

static void escreve_numero(u8 cx, u8 cy, u32 v)
{
    s8 i;
    u8 d[7];
    for (i = 6; i >= 0; i--) {
        d[i] = (u8)(v % 10);
        v /= 10;
    }
    for (i = 0; i < 7; i++)
        mapa_poe(cx + i, cy, F_DIG + d[i]);
}

static void escreve_nome(void)
{
    u8 i;
    for (i = 0; i < 3; i++)
        mapa_poe(19 + i, 23, F_LETRA + letra_idx(r_name[i] ? r_name[i] : ' '));
}

static void placar(void)
{
    if (score > record) {
        br_record = 1;
        record = score;
        r_name[0] = 'H';
        r_name[1] = 'I';
        r_name[2] = ' ';
        r_name[3] = 0;
    }
    /* setcolor(powered_up * 2 + 1): verde ou amarelo */
    SMS_setBGPaletteColor(COR_NOME, cga[powered_up * 2 + 1]);
    escreve_nome();
    escreve_numero(10, 22, score);
    escreve_numero(10, 23, record);
}

static void pausa(void)
{
    static const char txt[] = "PAUSA";
    u8 i;
    SMS_resetPauseRequest();
    nosound();
    for (i = 0; i < 5; i++)
        mapa_poe(23 + i, 22, F_LETRA + letra_idx(txt[i]));
    while (!SMS_queryPauseRequested())
        HALT();
    SMS_resetPauseRequest();
    for (i = 0; i < 5; i++)
        mapa_poe(23 + i, 22, F_VERMELHO);
}

/* posicao do inimigo: enemy_x e float no original (doc 08 e 09) */
static void posiciona_inimigo(void)
{
    s8 v = cosseno[enemy_y];
    enemy_x = enemy_center + (v >> 1);
    enemy_frac = v & 1;
    if (enemy_x < 11) {
        enemy_x = 11;
        enemy_frac = 0;
    }
    if (enemy_x > 224 || (enemy_x == 224 && enemy_frac)) {
        enemy_x = 224;
        enemy_frac = 0;
    }
}

/* abs((int)(a - enemy_x)), com a truncagem do float */
static int dist_inimigo(int a)
{
    int d = a - enemy_x;
    if (enemy_frac && d > 0)
        d--;
    return iabs(d);
}

static void item_objeto(void)
{
    /* so um item cai de cada vez */
    if (dr_oneup)
        objeto(2, OBJ_VIDA, oneup_x, oneup_y);
    else if (dr_powerup)
        objeto(2, OBJ_POWERUP, pup_x, pup_y);
    else if (dr_bonus)
        objeto(2, OBJ_BONUS, bonus_x, bonus_y);
    else
        obj_vis[2] = 0;
}

static int check_collision(void)
{
    int y = enemy_y;
    if (dr_bonus && bonus_y < enemy_y && bonus_y < pup_y && bonus_y < oneup_y)
        y = bonus_y;
    if (dr_powerup && pup_y < enemy_y && pup_y < bonus_y && pup_y < oneup_y)
        y = pup_y;
    if (dr_oneup && oneup_y < enemy_y && oneup_y < pup_y && oneup_y < bonus_y)
        y = oneup_y;
    return y;
}

/* dispara; devolve 1=inimigo 2=power up 3=bonus 4=vida extra 0=nada */
static u8 shoot(void)
{
    int dist[4], dist2[4];
    u8 k;

    dist[0] = dist_inimigo(ship_x);
    dist[1] = iabs(ship_x - pup_x);
    dist[2] = iabs(ship_x - bonus_x);
    dist[3] = iabs(ship_x - oneup_x);
    dist2[0] = dist_inimigo(ship_x - 5);
    dist2[1] = iabs(ship_x - 5 - pup_x);
    dist2[2] = iabs(ship_x - 5 - bonus_x);
    dist2[3] = iabs(ship_x - 5 - oneup_x);

    if (draw_laser(ship_x + 7, 144, check_collision(), -1, 1))
        for (k = 0; k < 4; k++) {
            if (dist[k] <= 8)
                return k + 1;
            if (powered_up && dist2[k] <= 8)
                return k + 1;
        }
    return 0;
}

static void sorteia_item(u8 *dr, int *x, int *y, u16 chance)
{
    if (tc_rand() % 1000 < chance / (dificuldade + 1) && !dr_powerup && !dr_bonus && !dr_oneup) {
        *dr = 1;
        *y = 14;
        do
            *x = tc_rand() % 214 + 10;
        while (*x == enemy_center);
    }
}

/* um item descendo (o XOR do original: desenha em y+1, some em 128) */
static void desce_item(u8 *dr, int *y)
{
    if (*dr == 1 && *y < 128)
        (*y)++;
    if (*dr == 1 && *y >= 128) {
        *dr = 0;
        *y = 14;
    }
}

static void partida(void)
{
    u8 saved_power, laser_hit, shot_result;
    u16 k, t0;

    hud();
    powered_up = 0;
    score = 0;
    enemy_count = dr_powerup = dr_bonus = dr_oneup = 0;
    oneup_y = pup_y = bonus_y = 14;
    ship_x = 152;
    objeto(OBJ_NAVE, OBJ_NAVE, ship_x, 144);
    obj_vis[OBJ_INIMIGO] = 0;
    obj_vis[2] = 0;
    sat_atualiza();
    lives = 5;
    br_record = 0;

    do {
        tc_srand(semente_base + segundos);
        enemy_center = tc_rand() % 214 + 10;
        hit_enemy = 0;
        sorteia_item(&dr_oneup, &oneup_x, &oneup_y, 100);
        sorteia_item(&dr_powerup, &pup_x, &pup_y, 200);
        sorteia_item(&dr_bonus, &bonus_x, &bonus_y, 200);

        for (enemy_y = 10; enemy_y <= 128 && hit_enemy == 0; enemy_y++) {
            t0 = quadros;
            if (SMS_queryPauseRequested())
                pausa();

            /* inimigo desce oscilando */
            posiciona_inimigo();
            objeto(OBJ_INIMIGO, OBJ_INIMIGO, enemy_x, enemy_y);

            /* itens caindo (antes do tiro do inimigo no original vem o
               tiro; a ordem do desenho nao muda o getpixel aqui) */
            /* no modo dificil o inimigo atira */
            if (dificuldade != 0 && tc_rand() % 1000 < 50 && enemy_y <= 112) {
                item_objeto();
                sat_atualiza();
                saved_power = powered_up;
                powered_up = 0;
                laser_hit = draw_laser(enemy_x + 7, enemy_y + 16, 150, 1, 1);
                powered_up = saved_power;
                if (laser_hit && dist_inimigo(ship_x) < 8) {
                    circ_explosion(ship_x + 8, 152, OBJ_NAVE);
                    lives--;
                    ship_x = 152;
                    if (lives != 0)
                        objeto(OBJ_NAVE, OBJ_NAVE, ship_x, 144);
                }
            }

            desce_item(&dr_oneup, &oneup_y);
            desce_item(&dr_powerup, &pup_y);
            desce_item(&dr_bonus, &bonus_y);
            item_objeto();

            /* controle: direcional = SHIFTs, botao 1 = ALT */
            k = teclas();
            if ((k & PORT_A_KEY_LEFT) && !(k & PORT_A_KEY_RIGHT)) {
                if (ship_x > 10)
                    ship_x--;
            } else if ((k & PORT_A_KEY_RIGHT) && !(k & PORT_A_KEY_LEFT)) {
                if (ship_x < 224)
                    ship_x++;
            }
            if (obj_vis[OBJ_NAVE])
                obj_x[OBJ_NAVE] = ship_x;
            sat_atualiza();

            score_changed = 0;
            if (k & PORT_A_KEY_1) {
                shot_result = shoot();
                switch (shot_result) {
                case 1:
                    score_changed = 1;
                    circ_explosion(enemy_x + 8, enemy_y + 8, OBJ_INIMIGO);
                    score += 100;
                    enemy_count++;
                    hit_enemy = 1;
                    break;
                case 2:
                    if (dr_powerup == 1) {
                        score_changed = 1;
                        circ_explosion(pup_x + 8, pup_y + 8, 2);
                        score += 50;
                        powered_up = 1;
                        dr_powerup = 0;
                    }
                    break;
                case 3:
                    if (dr_bonus == 1) {
                        score_changed = 1;
                        circ_explosion(bonus_x + 8, bonus_y + 8, 2);
                        dr_bonus = 0;
                        score += 1000;
                    }
                    break;
                case 4:
                    if (dr_oneup == 1) {
                        score_changed = 1;
                        circ_explosion(oneup_x + 8, oneup_y + 8, 2);
                        dr_oneup = 0;
                        score += 500;
                        lives += 3;
                    }
                    break;
                }
                item_objeto();
                sat_atualiza();
            }

            if (lives > 5)
                lives = 5;
            mostra_vidas();
            if (score_changed)
                placar();

            espera_ate(t0, velocidade);
        }

        /* inimigo chegou ao fim da tela */
        if (hit_enemy == 0) {
            powered_up = 0;
            lives--;
            obj_vis[OBJ_INIMIGO] = 0;
            sat_atualiza();
        }
    } while (lives > 0 && enemy_count < 50);
}

/* ---- fim de jogo */

static const char LETRAS_NOME[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ 0123456789.!@";

static void aplica_sobreposicao(u8 id, u8 y0, u8 y1)
{
    u8 x, y;
    u16 t;
    const u16 *m = tela_mapa[id];
    SMS_mapROMBank(tela_banco[id]);
    for (y = y0; y <= y1; y++)
        for (x = 0; x < 32; x++)
            if ((t = m[y * 32 + x]) != 0)
                mapa_poe(x, y, t);
}

static void entra_nome(void)
{
    static const char ENTRE[] = "Entre seu nome :";
    u8 i, pos = 0, sel[3], aceso = 1;
    u16 k, ant = 0xFFFF, t0;

    /* "Entre seu nome :" em vermelho, em (24, 136); letras em amarelo */
    for (i = 0; i < 16; i++) {
        glifo_tile(T_POOL + N_LETRAS + i, GLIFO8(ENTRE[i]), 2, 0);
        mapa_poe(3 + i, 17, T_POOL + N_LETRAS + i);
    }
    for (i = 0; i < N_LETRAS; i++)
        glifo_tile(T_POOL + i, GLIFO8(LETRAS_NOME[i]), 3, 0);
    for (i = 0; i < 3; i++)
        sel[i] = 0;
    while (teclas() & BOTOES)
        HALT();
    t0 = quadros;
    for (;;) {
        for (i = 0; i < 3; i++)
            mapa_poe(19 + i, 17, (i == pos && !aceso) ? 0 : T_POOL + sel[i]);
        if ((u16)(quadros - t0) >= 12) {
            t0 = quadros;
            aceso = !aceso;
        }
        k = teclas();
        if ((k & PORT_A_KEY_UP) && !(ant & PORT_A_KEY_UP))
            sel[pos] = sel[pos] == 0 ? N_LETRAS - 1 : sel[pos] - 1;
        if ((k & PORT_A_KEY_DOWN) && !(ant & PORT_A_KEY_DOWN))
            sel[pos] = sel[pos] == N_LETRAS - 1 ? 0 : sel[pos] + 1;
        if (((k & PORT_A_KEY_RIGHT) && !(ant & PORT_A_KEY_RIGHT)) ||
            ((k & PORT_A_KEY_1) && !(ant & PORT_A_KEY_1))) {
            if (pos == 2 && (k & PORT_A_KEY_1))
                break;
            if (pos < 2)
                pos++;
        }
        if (((k & PORT_A_KEY_LEFT) && !(ant & PORT_A_KEY_LEFT)) ||
            ((k & PORT_A_KEY_2) && !(ant & PORT_A_KEY_2)))
            if (pos > 0)
                pos--;
        if (k != ant)
            aceso = 1;
        ant = k;
        HALT();
    }
    for (i = 0; i < 3; i++) {
        mapa_poe(19 + i, 17, T_POOL + sel[i]);
        r_name[i] = LETRAS_NOME[sel[i]];
    }
    r_name[3] = 0;
}

static void fim_de_jogo(void)
{
    u8 id = enemy_count == 50 ? TELA_PARABENS : TELA_GAMEOVER;
    nosound();
    SMS_load2bppTiles(tela_tiles[id], tela_ntiles[TELA_HUD], tela_ntiles[id] * 16);
    aplica_sobreposicao(id, 0, 16);
    if (br_record)
        entra_nome();
    aplica_sobreposicao(id, 18, 23);
    espera_botao();
}

/* ------------------------------------------------------------------ */

void main(void)
{
    SMS_setFrameInterruptHandler(isr_quadro);
    SMS_setSpriteMode(SPRITEMODE_TALL);
    SMS_useFirstHalfTilesforSprites(0);
    SMS_setBackdropColor(0);
    SMS_loadSpritePalette(paleta_spr);
    SMS_loadBGPalette(paleta_fundo);
    SMS_loadTiles(sprites, T_SPR, sizeof(sprites));
    silencio();
    esconde_sprites();

    tela_dos();
    abertura();
    personagens();
    for (;;) {
        speed();
        story();
        partida();
        fim_de_jogo();
    }
}
