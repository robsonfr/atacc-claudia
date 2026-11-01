/*
 * ATAC-C para ZX Spectrum 128 (com AY)
 *
 * Port do ATAC-C (1994, Robson dos Santos Franca, Ricardo S. Silva e
 * Roger Alvarenga - ETE Lauro Gomes) a partir do codigo reconstruido em
 * src/ourgame.c e do port de MSX. Regras, textos e sequencia de telas sao
 * os do original de DOS. No Spectrum:
 *
 *   - tela de 256x192; a area de jogo foi alinhada as celulas de cor:
 *     (8,8)-(239,159) em vez de (10,10)-(240,160);
 *   - nave, inimigo e itens sao desenhados em XOR no bitmap, como no
 *     original, e pintam as celulas por onde passam com a cor do objeto
 *     (verde, vermelho, amarelo: as cores da paleta CGA do jogo);
 *   - o laser acerta por "pixel aceso no caminho", como no original;
 *   - bipes no canal A do AY-3-8912;
 *   - CAPS SHIFT e SYMBOL SHIFT fazem o papel dos SHIFTs esquerdo e direito
 *     do PC; ESPACO faz o do ALT. Tambem: O/P, 5/8/0 (cursor), 6/7/0
 *     (Sinclair) e joystick Kempston.
 *
 * Compilar: make   (SDCC 4.x; gera atacc.tap)
 */

#include <string.h>
#include "dados.h"

typedef unsigned char u8;
typedef signed char   s8;
typedef unsigned int  u16;

/* ------------------------------------------------------------------ */
/* hardware                                                           */
/* ------------------------------------------------------------------ */

__sfr __banked __at 0xFFFD AY_REG;
__sfr __banked __at 0xBFFD AY_DADO;
__sfr __at 0xFE BORDA;
__sfr __at 0x1F KEMPSTON;
__sfr __banked __at 0xFEFE KB0;     /* CAPS Z X C V */
__sfr __banked __at 0xFDFE KB1;     /* A S D F G */
__sfr __banked __at 0xFBFE KB2;     /* Q W E R T */
__sfr __banked __at 0xF7FE KB3;     /* 1 2 3 4 5 */
__sfr __banked __at 0xEFFE KB4;     /* 0 9 8 7 6 */
__sfr __banked __at 0xDFFE KB5;     /* P O I U Y */
__sfr __banked __at 0xBFFE KB6;     /* ENTER L K J H */
__sfr __banked __at 0x7FFE KB7;     /* SPACE SYM M N B */

volatile u16 quadros;               /* incrementado pela interrupcao (crt0.s) */

#define HALT() __asm halt __endasm

#define ATRIB ((u8 *)0x5800)

/* atributos: brilho + papel + tinta */
#define A_JOGO     0x47             /* papel preto, tinta branca */
#define A_MOLDURA  0x50             /* papel vermelho, tinta preta */
#define A_VERDE    0x44
#define A_VERMELHO 0x42
#define A_AMARELO  0x46
#define A_BRANCO   0x47

/* ------------------------------------------------------------------ */
/* numeros aleatorios (xorshift de 16 bits)                           */
/* ------------------------------------------------------------------ */

static u16 semente = 1;

static void srand(u16 s)
{
    semente = s ? s : 1;
}

static u16 rand(void)
{
    semente ^= semente << 7;
    semente ^= semente >> 9;
    semente ^= semente << 8;
    return semente & 0x7FFF;
}

static int abs(int v)
{
    return v < 0 ? -v : v;
}

/* ------------------------------------------------------------------ */
/* graficos                                                           */
/* ------------------------------------------------------------------ */

static u8 *linha[192];              /* endereco do inicio de cada linha */
static const u8 bit_x[8]     = { 0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01 };
static const u8 mascara_e[8] = { 0xFF, 0x7F, 0x3F, 0x1F, 0x0F, 0x07, 0x03, 0x01 };
static const u8 mascara_d[8] = { 0x80, 0xC0, 0xE0, 0xF0, 0xF8, 0xFC, 0xFE, 0xFF };

static void inicia_video(void)
{
    u8 y;
    for (y = 0; y < 192; y++)
        linha[y] = (u8 *)(0x4000 | ((u16)(y & 0xC0) << 5) | ((u16)(y & 7) << 8) | ((y & 0x38) << 2));
    BORDA = 0;
}

static void cleardevice(void)
{
    memset((u8 *)0x4000, 0, 6144);
    memset(ATRIB, A_JOGO, 768);
}

/* acende (c != 0) ou apaga o pixel */
static void putpixel(int x, int y, u8 c)
{
    u8 *p;
    if ((u16)x > 255 || (u16)y > 191)
        return;
    p = linha[y] + ((u8)x >> 3);
    if (c)
        *p |= bit_x[x & 7];
    else
        *p &= ~bit_x[x & 7];
}

static u8 getpixel(int x, int y)
{
    if ((u16)x > 255 || (u16)y > 191)
        return 0;
    return linha[y][(u8)x >> 3] & bit_x[x & 7];
}

/* retangulo no bitmap com o padrao pat (0xFF acende, 0 apaga) */
static void bits_ret(int x1, int y1, int x2, int y2, u8 pat)
{
    u8 y, b, b1, b2, m;
    u8 *p;
    if (x1 < 0) x1 = 0;
    if (y1 < 0) y1 = 0;
    if (x2 > 255) x2 = 255;
    if (y2 > 191) y2 = 191;
    if (x1 > x2 || y1 > y2)
        return;
    b1 = (u8)x1 >> 3;
    b2 = (u8)x2 >> 3;
    for (y = y1; ; y++) {
        p = linha[y] + b1;
        for (b = b1; b <= b2; b++, p++) {
            m = 0xFF;
            if (b == b1) m &= mascara_e[x1 & 7];
            if (b == b2) m &= mascara_d[x2 & 7];
            *p = (*p & ~m) | (pat & m);
        }
        if (y == (u8)y2)
            break;
    }
}

/* pinta as celulas de cor que cobrem o retangulo de pixels */
static void pinta(int x1, int y1, int x2, int y2, u8 a)
{
    u8 cx, cy;
    if (x1 < 0) x1 = 0;
    if (y1 < 0) y1 = 0;
    if (x2 > 255) x2 = 255;
    if (y2 > 191) y2 = 191;
    if (x1 > x2 || y1 > y2)
        return;
    for (cy = (u8)y1 >> 3; cy <= ((u8)y2 >> 3); cy++)
        for (cx = (u8)x1 >> 3; cx <= ((u8)x2 >> 3); cx++)
            ATRIB[cy * 32 + cx] = a;
}

static void line(int x1, int y1, int x2, int y2, u8 c)
{
    int t;
    if (x1 > x2) { t = x1; x1 = x2; x2 = t; }
    if (y1 > y2) { t = y1; y1 = y2; y2 = t; }
    bits_ret(x1, y1, x2, y2, c ? 0xFF : 0);
}

/* ---- sprites em XOR: SPRITES + n*384 + (x&7)*48 */

#define NAVE      0
#define INIMIGO   1
#define POWERUP   2
#define VIDAEXTRA 3
#define BONUS     4

static void spr_xor(u8 n, int x, int y)
{
    const u8 *s = sprites + n * 384 + (x & 7) * 48;
    u8 r, *p;
    for (r = 0; r < 16; r++, s += 3) {
        if ((u16)(y + r) > 191)
            continue;
        p = linha[y + r] + ((u8)x >> 3);
        p[0] ^= s[0];
        p[1] ^= s[1];
        if (((u8)x >> 3) < 31)
            p[2] ^= s[2];
    }
}

/* ---- texto: fonte 6x8 do C-BIOS, ampliada */

#define LARG_CHAR 6
static u8 tam_x = 1, tam_y = 1;
static u8 buf_linha[34];

static u8 comprimento(const char *s)
{
    u8 n = 0;
    while (*s++) n++;
    return n;
}

static int textwidth(const char *s)
{
    return comprimento(s) * LARG_CHAR * tam_x;
}

static int textheight(void)
{
    return 8 * tam_y;
}

/* settextstyle(): tamanho aproximado das fontes vetoriais do BGI */
static void settextstyle(u8 fonte, u8 tamanho)
{
    tam_y = fonte == 0 ? tamanho : (tamanho * 6 + 4) / 8;
    if (tam_y < 1) tam_y = 1;
    tam_x = tam_y;
}

/* escreve o texto acendendo pixels; a cor vem dos atributos */
static void outtextxy(int x, int y, const char *s)
{
    static u8 lin, rep, col, g, o, i, n;
    static u16 b;
    static const char *p;
    u8 *q;
    int xx, yy;

    for (lin = 0; lin < 8; lin++) {
        memset(buf_linha, 0, sizeof(buf_linha));
        b = x & 7;
        for (p = s; *p && b < 256; p++, b += LARG_CHAR * tam_x) {
            g = fonte[((u8)*p - 32) * 8 + lin] & 0xFC;
            if (!g)
                continue;
            if (tam_x == 1) {
                o = b & 7;
                buf_linha[b >> 3] |= g >> o;
                if (o > 2)
                    buf_linha[(b >> 3) + 1] |= g << (8 - o);
            } else {
                o = 0;
                for (col = 0; col < LARG_CHAR; col++)
                    for (rep = 0; rep < tam_x; rep++, o++)
                        if (g & bit_x[col])
                            buf_linha[(b + o) >> 3] |= bit_x[(b + o) & 7];
            }
        }
        n = (b + 7) >> 3;
        for (rep = 0; rep < tam_y; rep++) {
            yy = y + lin * tam_y + rep;
            if ((u16)yy > 191)
                continue;
            q = linha[yy] + ((u8)x >> 3);
            xx = x >> 3;
            for (i = 0; i < n && xx < 32; i++, xx++)
                q[i] |= buf_linha[i];
        }
    }
}

/* texto colorido: pinta as celulas que ele ocupa e escreve */
static void texto_cor(int x, int y, const char *s, u8 a)
{
    pinta(x, y, x + textwidth(s) - 1, y + textheight() - 1, a);
    outtextxy(x, y, s);
}

/* texto na vertical, lido de baixo para cima (VERT_DIR do BGI) */
static void outtext_vertical(int x, int y_base, const char *s)
{
    u8 col, lin;
    for (; *s; s++, y_base -= LARG_CHAR)
        for (lin = 0; lin < 8; lin++)
            for (col = 0; col < LARG_CHAR; col++)
                if (fonte[((u8)*s - 32) * 8 + lin] & bit_x[col])
                    putpixel(x + lin, y_base - col, 1);
}

/* coluna x de um texto ampliado comecando em ox: bit 7 = linha 0 da fonte */
static u8 coluna_texto(const char *s, int ox, int x)
{
    u8 c, col, lin, bits = 0;
    x -= ox;
    if (x < 0)
        return 0;
    c = x / (LARG_CHAR * tam_x);
    if (c >= comprimento(s))
        return 0;
    col = (x % (LARG_CHAR * tam_x)) / tam_x;
    for (lin = 0; lin < 8; lin++)
        if (fonte[((u8)s[c] - 32) * 8 + lin] & bit_x[col])
            bits |= 0x80 >> lin;
    return bits;
}

/* ------------------------------------------------------------------ */
/* som (AY) e tempo                                                   */
/* ------------------------------------------------------------------ */

static void ay(u8 r, u8 v)
{
    AY_REG = r;
    AY_DADO = v;
}

/* sound(rand() % 500 + 300): periodo = 1773400 / (16 * f) */
static void som_aleatorio(void)
{
    u16 periodo = 138 + rand() % 232;
    ay(0, periodo & 0xFF);
    ay(1, periodo >> 8);
    ay(8, 13);
}

static void nosound(void)
{
    ay(8, 0);
}

static void inicia_som(void)
{
    ay(7, 0x3E);                    /* so o tom do canal A */
    nosound();
}

static void espera_quadros(u8 n)
{
    u16 t = quadros;
    while ((u16)(quadros - t) < n)
        HALT();
}

/* ------------------------------------------------------------------ */
/* teclado e joysticks                                                */
/* ------------------------------------------------------------------ */

static const char mapa[40] = {
    0,  'Z', 'X', 'C', 'V',  'A', 'S', 'D', 'F', 'G',
    'Q', 'W', 'E', 'R', 'T', '1', '2', '3', '4', '5',
    '0', '9', '8', '7', '6', 'P', 'O', 'I', 'U', 'Y',
    13,  'L', 'K', 'J', 'H', ' ', 0,   'M', 'N', 'B'
};

static u8 le_linha(u8 n)
{
    switch (n) {
    case 0: return KB0;
    case 1: return KB1;
    case 2: return KB2;
    case 3: return KB3;
    case 4: return KB4;
    case 5: return KB5;
    case 6: return KB6;
    default: return KB7;
    }
}

static u8 kempston(void)
{
    u8 k = KEMPSTON;
    return (k & 0xE0) ? 0 : k;      /* sem interface o valor e lixo */
}

static u8 alguma(void)
{
    u8 n;
    for (n = 0; n < 8; n++)
        if ((le_linha(n) & 0x1F) != 0x1F)
            return 1;
    return (kempston() & 0x10) != 0;
}

/* espera soltar tudo, espera uma tecla e devolve o ASCII (8 = apagar) */
static u8 getch(void)
{
    u8 n, b, v, caps;
    while (alguma())
        HALT();
    espera_quadros(2);
    while (!alguma()) {
        semente++;                  /* o tempo do jogador mistura a semente */
        HALT();
    }
    espera_quadros(1);
    caps = !(KB0 & 1);
    for (n = 0; n < 8; n++) {
        v = le_linha(n);
        for (b = 0; b < 5; b++)
            if (!(v & (1 << b)) && mapa[n * 5 + b]) {
                if (caps && mapa[n * 5 + b] == '0')
                    return 8;       /* CAPS + 0 = DELETE */
                return mapa[n * 5 + b];
            }
    }
    return 0;                       /* so SHIFT ou o botao do joystick */
}

static void espera_tecla(void)
{
    getch();
}

/* estado dos "SHIFTs" e do "ALT" (peekb(0x40, 0x17) do original) */
#define K_DIREITA  1
#define K_ESQUERDA 2
#define K_FOGO     8

static u8 estado_teclado(void)
{
    u8 k = 0, j = kempston(), r4 = KB4;
    if (!(KB0 & 0x01) || !(KB5 & 0x02) || !(KB3 & 0x10) || !(r4 & 0x10) || (j & 0x02))
        k |= K_ESQUERDA;            /* CAPS, O, 5, 6, Kempston */
    if (!(KB7 & 0x02) || !(KB5 & 0x01) || !(r4 & 0x04) || !(r4 & 0x08) || (j & 0x01))
        k |= K_DIREITA;             /* SYMBOL, P, 8, 7, Kempston */
    if (!(KB7 & 0x01) || !(KB7 & 0x04) || !(r4 & 0x01) || (j & 0x10))
        k |= K_FOGO;                /* ESPACO, M, 0, Kempston */
    return k;
}

/* ------------------------------------------------------------------ */
/* jogo                                                               */
/* ------------------------------------------------------------------ */

static const u8 tempos[3] = { 3, 2, 1 };   /* 60, 30 e 10 ms no original, em quadros de 50 Hz */
u16 record;                          /* global: o teste pode baixar o recorde */
static char nome[4];

static u16 score;
static u8 velocidade, dificuldade;
int ship_x;                          /* globais: o teste le estas posicoes */
int enemy_x, enemy_y;
static s8 lives;
static u8 enemy_count, hit_enemy, score_changed, br_record, powered_up;
static int enemy_center;
static u8 dr_oneup, dr_powerup, dr_bonus;
static int oneup_x, oneup_y, pup_x, pup_y, bonus_x, bonus_y;
static char texto[12];
static u8 laser_pausa = 1;

/* ---- cores dos objetos: pinta as celulas sob cada objeto visivel */

#define N_OBJ 4
static int obj_x[N_OBJ], obj_y[N_OBJ], obj_ax[N_OBJ], obj_ay[N_OBJ];
static u8 obj_vis[N_OBJ], obj_ant[N_OBJ];
static const u8 obj_cor[N_OBJ] = { A_AMARELO, A_VERMELHO, A_VERDE, 0 };

/* devolve as celulas de cor a cor da area de jogo e pinta os objetos */
static void colore(u8 nave_vis, u8 inim_vis)
{
    u8 i, a;
    obj_vis[0] = dr_oneup | dr_powerup | dr_bonus;
    obj_x[0] = dr_oneup ? oneup_x : dr_powerup ? pup_x : bonus_x;
    obj_y[0] = dr_oneup ? oneup_y : dr_powerup ? pup_y : bonus_y;
    obj_vis[1] = inim_vis;
    obj_x[1] = enemy_x;
    obj_y[1] = enemy_y;
    obj_vis[2] = nave_vis;
    obj_x[2] = ship_x;
    obj_y[2] = 144;
    for (i = 0; i < 3; i++)
        if (obj_ant[i])
            pinta(obj_ax[i], obj_ay[i], obj_ax[i] + 15, obj_ay[i] + 15, A_JOGO);
    for (i = 0; i < 3; i++) {
        obj_ant[i] = obj_vis[i];
        if (!obj_vis[i])
            continue;
        a = obj_cor[i];
        obj_ax[i] = obj_x[i];
        obj_ay[i] = obj_y[i];
        pinta(obj_x[i], obj_y[i], obj_x[i] + 15, obj_y[i] + 15, a);
    }
}

/* centraliza um texto (puttextcentered do original) */
static int puttextcentered(const char *s, int y, u8 fonte, u8 tamanho, u8 a)
{
    int largura;
    settextstyle(fonte, tamanho);
    while ((largura = textwidth(s)) > 256 && tam_x > 1)
        tam_x--;
    texto_cor((256 - largura) / 2, y, s, a);
    return largura;
}

static void formata(u16 v)
{
    s8 i;
    for (i = 6; i >= 0; i--) {
        texto[i] = '0' + (u8)(v % 10);
        v /= 10;
    }
    texto[7] = 0;
}

static u8 comp_cond(int passo, int y, int y_fim)
{
    if (passo < 0)
        return y >= y_fim;
    return y <= y_fim;
}

/* raio laser vertical; devolve 1 se passou por algum pixel aceso */
static u8 draw_laser(int x, int y_ini, int y_fim, int passo, u8 som)
{
    int y;
    u8 k, acertou = 0, n = 0;

    for (y = y_ini + 8; comp_cond(passo, y, y_fim); y += passo) {
        for (k = 0; k < 2; k++) {
            if (powered_up) {
                if (getpixel(ship_x + 3, y) || getpixel(ship_x + 12, y))
                    acertou = 1;
                putpixel(ship_x + 3, y, rand() & 1);
                putpixel(ship_x + 12, y, rand() & 1);
            }
            if (comp_cond(-passo, y, y_ini)) {
                if (getpixel(x + k, y))
                    acertou = 1;
                putpixel(x + k, y, rand() & 1);
            }
            if (som)
                som_aleatorio();
        }
        if (laser_pausa && (++n & 7) == 0)
            HALT();
    }
    nosound();
    line(x, y_ini, x + 1, y_fim, 0);
    if (powered_up) {
        line(ship_x + 3, y_ini + 8, ship_x + 3, y_fim, 0);
        line(ship_x + 12, y_ini + 8, ship_x + 12, y_fim, 0);
    }
    return acertou;
}

/* explosao circular centrada em (x, y), com as celulas piscando em cores */
static void circ_explosion(int x, int y)
{
    static const u8 cores[4] = { A_BRANCO, A_VERDE, A_VERMELHO, A_AMARELO };
    u8 r, j;

    for (r = 0; r <= 8; r++) {
        for (j = 0; j < 15; j++) {
            if (r > 2)
                putpixel(x + exp_dx[(r - 2) * 15 + j], y + exp_dy[(r - 2) * 15 + j], 0);
            putpixel(x + exp_dx[r * 15 + j], y + exp_dy[r * 15 + j], rand() & 1);
        }
        pinta(x - 8, y - 8, x + 8, y + 8, cores[rand() & 3]);
        som_aleatorio();
        HALT();
    }
    for (r = 6; r <= 8; r++)
        for (j = 0; j < 15; j++)
            putpixel(x + exp_dx[r * 15 + j], y + exp_dy[r * 15 + j], 0);

    for (r = 0; r <= 8; r++) {
        for (j = 0; j < 4; j++) {
            bits_ret(x - r, y - r, x + r, y + r, rand());
            pinta(x - r, y - r, x + r, y + r, cores[rand() & 3]);
        }
        bits_ret(x - r, y - r, x + r, y + r, 0);
        HALT();
    }
    nosound();
    pinta(x - 8, y - 8, x + 8, y + 8, A_JOGO);
}

/* altura ate onde o tiro do jogador sobe: o objeto mais alto */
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
    int d[4], e[4];
    u8 i;

    d[0] = abs(ship_x - enemy_x);
    d[1] = abs(ship_x - pup_x);
    d[2] = abs(ship_x - bonus_x);
    d[3] = abs(ship_x - oneup_x);
    e[0] = abs((ship_x + 3) - (enemy_x + 8));
    e[1] = abs((ship_x + 3) - (pup_x + 8));
    e[2] = abs((ship_x + 3) - (bonus_x + 8));
    e[3] = abs((ship_x + 3) - (oneup_x + 8));

    if (draw_laser(ship_x + 7, 144, check_collision(), -1, 1))
        for (i = 0; i < 4; i++) {
            if (d[i] <= 8)
                return i + 1;
            if (powered_up && e[i] <= 8)
                return i + 1;
        }
    return 0;
}

/* ---- telas */

static void instructions(void)
{
    puttextcentered("Personagens e valores :", 10, 0, 1, A_AMARELO);
    spr_xor(NAVE, 10, 40);
    spr_xor(INIMIGO, 10, 60);
    pinta(10, 60, 25, 75, A_VERMELHO);
    spr_xor(POWERUP, 10, 80);
    pinta(10, 80, 25, 95, A_AMARELO);
    spr_xor(VIDAEXTRA, 10, 100);
    pinta(10, 100, 25, 115, A_AMARELO);
    spr_xor(BONUS, 10, 120);
    pinta(10, 120, 25, 135, A_AMARELO);
    pinta(10, 40, 25, 55, A_VERDE);
    settextstyle(0, 1);
    texto_cor(40, 44, "Sua Nave", A_AMARELO);
    texto_cor(40, 64, "O Inimigo: 100 pontos", A_AMARELO);
    texto_cor(40, 84, "Power Up: 50 pontos + poder de fogo", A_AMARELO);
    texto_cor(40, 104, "Vida Extra: Mais uma vida", A_AMARELO);
    texto_cor(40, 124, "Bonus: 1000 pontos", A_AMARELO);
    puttextcentered("Pressione qualquer tecla...", 160, 3, 1, A_AMARELO);
    espera_tecla();
    cleardevice();
}

#define ETE_X  38
#define ETE_Y  11
#define ANOS_X 23
#define ANOS_Y 120

static void outro(void)
{
    int x, k, h, a, xa;
    u8 bits, i;

    cleardevice();
    laser_pausa = 0;
    powered_up = 0;
    settextstyle(1, 3);
    pinta(0, ETE_Y, 255, ETE_Y + 15, A_AMARELO);
    pinta(0, 40, 255, 55, A_VERDE);

    /* a nave cruza a tela "escrevendo" ETE LAURO GOMES com o laser */
    xa = -1;
    for (x = 24; x <= 212; x += 2) {
        if (xa >= 0)
            spr_xor(NAVE, xa, 40);
        spr_xor(NAVE, x, 40);
        xa = x;
        ship_x = x;
        draw_laser(x + 7, 35, 11, -1, 1);
        for (k = 0; k < 2; k++) {
            bits = coluna_texto("ETE LAURO GOMES", ETE_X, x + 7 + k);
            for (h = 15; h >= 0; h--) {
                putpixel(x + 7 + k, h + ETE_Y, rand() & 1);
                putpixel(x + 7 + k, h + ETE_Y, bits & (0x80 >> (h >> 1)));
            }
        }
        espera_quadros(3);
    }
    spr_xor(NAVE, xa, 40);

    /* nave e inimigo voltam juntos ate o meio */
    pinta(0, 56, 255, 75, A_VERMELHO);
    spr_xor(NAVE, 212, 40);
    spr_xor(INIMIGO, 212, 60);
    for (k = 211; k >= 152; k--) {
        HALT();
        spr_xor(NAVE, k + 1, 40);
        spr_xor(INIMIGO, k + 1, 60);
        spr_xor(NAVE, k, 40);
        spr_xor(INIMIGO, k, 60);
    }
    ship_x = 152;
    laser_pausa = 1;
    draw_laser(160, 58, 39, -1, 1);
    circ_explosion(160, 48);
    spr_xor(INIMIGO, 152, 60);

    /* o inimigo cruza a tela revelando "30 anos", com som */
    settextstyle(4, 7);
    pinta(0, 96, 255, 115, A_VERMELHO);
    pinta(0, ANOS_Y, 255, ANOS_Y + 39, A_VERMELHO);
    spr_xor(INIMIGO, 0, 100);
    for (x = 0; x < 236; x += 2) {
        for (k = 0; k < 2; k++) {
            bits = coluna_texto("30 anos", ANOS_X, x + 7 + k);
            h = 0x01;
            i = 5;
            for (a = 39; a >= 0; a--) {
                putpixel(x + 7 + k, a + ANOS_Y, rand() & 1);
                putpixel(x + 7 + k, a + ANOS_Y, bits & h);
                if (--i == 0) {
                    i = 5;
                    h <<= 1;
                }
            }
            som_aleatorio();
        }
        espera_quadros(2);
        spr_xor(INIMIGO, x, 100);
        if (x + 2 < 236)
            spr_xor(INIMIGO, x + 2, 100);
    }
    nosound();
    espera_tecla();

    /* fecha a tela como uma cortina */
    for (a = 0; a < 96; a++) {
        line(0, a, 255, a, 0);
        line(0, 191 - a, 255, 191 - a, 0);
        if ((a & 3) == 0)
            HALT();
    }
    memset(ATRIB, A_JOGO, 768);

    h = 16;
    puttextcentered("Robson dos Santos Franca", 40, 4, 2, A_AMARELO);
    a = h + 46;
    puttextcentered("Ricardo S. Silva", a, 4, 2, A_AMARELO);
    puttextcentered("e Roger Alvarenga", a + h + 4, 4, 2, A_AMARELO);
    puttextcentered("APRESENTAM ...", 150, 1, 3, A_AMARELO);
    espera_tecla();
    cleardevice();

    puttextcentered("ATAC-C", 20, 1, 5, A_VERMELHO);
    x = textheight();
    pinta(10, x + 23, 245, x + 26, A_VERMELHO);
    line(10, x + 23, 245, x + 23, 1);
    line(10, x + 26, 245, x + 26, 1);
    settextstyle(0, 1);
    h = textheight();
    texto_cor(5, 80, "ATAC-C(c) Todos os direitos reservados...", A_AMARELO);
    texto_cor(5, h + 82, "... a turma 2o. O da area de PD e", A_AMARELO);
    texto_cor(5, h * 2 + 84, " a ETE LAURO GOMES pelos seus 30 anos", A_AMARELO);
    puttextcentered("Pressione uma tecla para seguir...", 150, 0, 1, A_AMARELO);
    espera_tecla();
    cleardevice();
}

static void story(void)
{
    static const char *const linhas[] = {
        "Seu objetivo e' destruir as naves",
        "inimigas que sobrevoam sobre voce.",
        ".Para isso voce dispoe de um canhao",
        " de longo alcance. Aperte <ESPACO> p/",
        "atirar. Use CAPS SHIFT e SYMBOL",
        "SHIFT para se mover.Se destruir o",
        "(P) obtera mais dois tiros extras.",
        "Ha', entretanto, um porem... se 5 ",
        "naves descerem para o fim da tela...",
        "GAME OVER!! Tem um indicador abaixo ",
        "que indica as naves que desceram,so",
        "que ao contrario... Assim se tem 2 ",
        "naves significa que 3 ja desceram...",
        "De vez em quando esse simbolo cai na",
        "tela. Se destrui-lo, voce \"ganha\" 3 vi-",
        "das extras. Tem tambem um (B) que da ",
        "1000 pontos se voce destrui-lo",
    };
    u8 i;
    cleardevice();
    memset(ATRIB, A_VERDE, 768);
    settextstyle(0, 1);
    puttextcentered("Instrucoes", 4, 0, 1, A_VERDE);
    for (i = 0; i < 17; i++)
        outtextxy(2, 16 + i * 8, linhas[i]);
    outtextxy(53, 156, "B O A   S O R T E   ! ! !");
    puttextcentered("Pressione qualquer tecla para comecar...", 172, 0, 1, A_VERDE);
    espera_tecla();
}

static void level(void)
{
    u8 c;
    cleardevice();
    memset(ATRIB, A_AMARELO, 768);
    puttextcentered("Escolha a dificuldade", 20, 4, 4, A_AMARELO);
    settextstyle(0, 1);
    outtextxy(20, 60, "1. Facil");
    outtextxy(20, 100, "2. Dificil");
    c = getch();
    if (c == '1' || c == '2')
        dificuldade = c - '1';
    else
        dificuldade = 0;
    puttextcentered("Pressione qualquer tecla", 140, 1, 1, A_AMARELO);
}

static void speed(void)
{
    u8 c;
    cleardevice();
    memset(ATRIB, A_AMARELO, 768);
    puttextcentered("Selecione a velocidade", 20, 1, 1, A_AMARELO);
    settextstyle(0, 1);
    outtextxy(15, 40, "1. Lento");
    outtextxy(15, 60, "2. Medio");
    outtextxy(15, 80, "3. Rapido");
    c = getch();
    if (c >= '1' && c <= '3')
        velocidade = tempos[c - '1'];
    else
        velocidade = 2;
    puttextcentered("Pressione qualquer tecla", 140, 1, 1, A_AMARELO);
    espera_tecla();
    level();
}

/* moldura da area de jogo, alinhada as celulas de cor */
static void hud(void)
{
    cleardevice();
    memset(ATRIB, A_MOLDURA, 768);
    pinta(8, 8, 239, 159, A_JOGO);
    settextstyle(0, 1);
    outtext_vertical(244, 104, "ETE LAURO GOMES");
    outtext_vertical(244, 157, "30 anos");
    outtextxy(12, 166, "SCORE :");
    outtextxy(12, 178, "RECORD:");
}

/* indicador de vidas: icones da vida extra em preto sobre o vermelho */
static void mostra_vidas(void)
{
    u8 i, y;
    bits_ret(168, 163, 248, 178, 0);
    for (y = 0; y < 16; y++)
        for (i = 0; i < lives && i < 5; i++) {
            linha[163 + y][21 + i * 2] = icone_vida[y * 2];
            linha[163 + y][22 + i * 2] = icone_vida[y * 2 + 1];
        }
}

static void placar(void)
{
    if (score > record) {
        br_record = 1;
        record = score;
        nome[0] = 'H';
        nome[1] = 'I';
        nome[2] = ' ';
        nome[3] = 0;
    }
    /* nome: verde, ou amarelo com o tiro duplo (setcolor(powered_up*2+1)) */
    bits_ret(104, 176, 127, 191, 0);
    pinta(104, 176, 127, 191, powered_up ? A_AMARELO : A_VERDE);
    outtextxy(106, 178, nome);
    formata(score);
    bits_ret(58, 166, 102, 174, 0);
    outtextxy(60, 166, texto);
    formata(record);
    bits_ret(58, 178, 102, 186, 0);
    outtextxy(60, 178, texto);
}

static void ship_xor(void)
{
    spr_xor(NAVE, ship_x, 144);
}

static void novo_item(u8 *on, int *x, int *y, u16 chance)
{
    if (rand() % 1000 < chance / (dificuldade + 1) && !dr_powerup && !dr_bonus && !dr_oneup) {
        *on = 1;
        *y = 14;
        do *x = rand() % 214 + 10; while (*x == enemy_center);
    }
}

/* item caindo: igual ao original (desenha a partir de y = 15, some em 128) */
static void cai_item(u8 *on, u8 tipo, int x, int *y)
{
    if (*on && *y < 128) {
        if (*y > 14)
            spr_xor(tipo, x, *y);
        (*y)++;
        spr_xor(tipo, x, *y);
    }
    if (*on && *y >= 128) {
        *on = 0;
        spr_xor(tipo, x, *y);
        *y = 14;
    }
}

static void partida(void)
{
    u8 keys, d, r, vidas_antes, nave_vis, inim_vis;
    u16 quadro;

    hud();
    powered_up = 0;
    score = 0;
    enemy_count = dr_powerup = dr_bonus = dr_oneup = 0;
    oneup_y = pup_y = bonus_y = 14;
    ship_x = 152;
    nave_vis = 1;
    ship_xor();
    lives = 5;
    br_record = 0;
    mostra_vidas();
    placar();

    do {
        srand(quadros);
        enemy_center = rand() % 214 + 10;
        hit_enemy = 0;
        novo_item(&dr_oneup, &oneup_x, &oneup_y, 100);
        novo_item(&dr_powerup, &pup_x, &pup_y, 200);
        novo_item(&dr_bonus, &bonus_x, &bonus_y, 200);
        inim_vis = 0;

        for (enemy_y = 10; enemy_y <= 128 && !hit_enemy; enemy_y++) {
            quadro = quadros;
            vidas_antes = lives;

            /* ---- inimigo desce oscilando */
            if (enemy_y > 10)
                spr_xor(INIMIGO, enemy_x, enemy_y - 1);
            enemy_x = enemy_center + cos20[enemy_y % 90];
            if (enemy_x < 11)  enemy_x = 11;
            if (enemy_x > 224) enemy_x = 224;
            spr_xor(INIMIGO, enemy_x, enemy_y);
            inim_vis = 1;

            /* ---- no modo dificil o inimigo atira */
            if (dificuldade && rand() % 1000 < 50 && enemy_y <= 112) {
                d = powered_up;
                powered_up = 0;
                r = draw_laser(enemy_x + 7, enemy_y + 16, 150, 1, 1);
                powered_up = d;
                if (r && abs(ship_x - enemy_x) < 8) {
                    nave_vis = 0;
                    colore(nave_vis, inim_vis);
                    circ_explosion(ship_x + 8, 152);
                    lives--;
                    ship_x = 152;
                    if (lives) {
                        ship_xor();
                        nave_vis = 1;
                    }
                }
            }

            /* ---- itens caindo */
            cai_item(&dr_oneup, VIDAEXTRA, oneup_x, &oneup_y);
            cai_item(&dr_powerup, POWERUP, pup_x, &pup_y);
            cai_item(&dr_bonus, BONUS, bonus_x, &bonus_y);

            /* ---- teclado */
            keys = estado_teclado();
            if (nave_vis) {
                if (keys == K_ESQUERDA || keys == (K_ESQUERDA | K_FOGO)) {
                    if (ship_x > 10) {
                        ship_xor();
                        ship_x--;
                        ship_xor();
                    }
                } else if (keys == K_DIREITA || keys == (K_DIREITA | K_FOGO)) {
                    if (ship_x < 224) {
                        ship_xor();
                        ship_x++;
                        ship_xor();
                    }
                }
            }
            colore(nave_vis, inim_vis);

            score_changed = 0;
            if ((keys & K_FOGO) && nave_vis) {
                switch (shoot()) {
                case 1:                     /* inimigo */
                    score_changed = 1;
                    inim_vis = 0;
                    colore(nave_vis, inim_vis);
                    circ_explosion(enemy_x + 8, enemy_y + 8);
                    score += 100;
                    enemy_count++;
                    hit_enemy = 1;
                    break;
                case 2:                     /* power up */
                    if (dr_powerup) {
                        score_changed = 1;
                        dr_powerup = 0;
                        colore(nave_vis, inim_vis);
                        circ_explosion(pup_x + 8, pup_y + 8);
                        score += 50;
                        powered_up = 1;
                    }
                    break;
                case 3:                     /* bonus */
                    if (dr_bonus) {
                        score_changed = 1;
                        dr_bonus = 0;
                        colore(nave_vis, inim_vis);
                        circ_explosion(bonus_x + 8, bonus_y + 8);
                        score += 1000;
                    }
                    break;
                case 4:                     /* vida extra */
                    if (dr_oneup) {
                        score_changed = 1;
                        dr_oneup = 0;
                        colore(nave_vis, inim_vis);
                        circ_explosion(oneup_x + 8, oneup_y + 8);
                        score += 500;
                        lives += 3;
                    }
                    break;
                }
                colore(nave_vis, inim_vis);
            }

            if (lives > 5) lives = 5;
            if (lives != vidas_antes)
                mostra_vidas();
            if (score_changed)
                placar();

            while ((u16)(quadros - quadro) < velocidade)
                HALT();
        }

        /* ---- inimigo chegou ao fim da tela */
        if (!hit_enemy) {
            powered_up = 0;
            lives--;
            spr_xor(INIMIGO, enemy_x, 128);
            mostra_vidas();
        }
        colore(nave_vis, 0);
    } while (lives > 0 && enemy_count < 50);
}

static void fim_de_jogo(void)
{
    u8 c, n;

    settextstyle(1, 4);
    if (enemy_count == 50)
        puttextcentered("PARABENS !", 60, 1, 4, A_VERMELHO);
    else
        puttextcentered("GAME OVER", 60, 1, 4, A_VERMELHO);
    settextstyle(0, 1);

    if (br_record) {
        texto_cor(24, 120, "Entre seu nome :", A_AMARELO);
        pinta(126, 120, 146, 127, A_AMARELO);
        n = 0;
        for (;;) {
            bits_ret(126, 120, 146, 127, 0);
            texto[n] = 0;
            outtextxy(126, 120, texto);
            c = getch();
            if (c == 13)
                break;
            if (c == 8 && n > 0)
                n--;
            else if (c >= ' ' && c < 127 && c != 8 && n < 3)
                texto[n++] = c;
        }
        for (c = 0; c < 3; c++)
            nome[c] = c < n ? texto[c] : ' ';
        nome[3] = 0;
    }
    puttextcentered("Aperte qualquer tecla p/ recomecar...", 150, 2, 1, A_VERDE);
    espera_tecla();
}

void main(void)
{
    record = 5000;
    nome[0] = 'R';
    nome[1] = 'O';
    nome[2] = 'B';
    nome[3] = 0;

    inicia_video();
    inicia_som();
    cleardevice();

    outro();
    instructions();
    for (;;) {
        speed();
        story();
        partida();
        fim_de_jogo();
    }
}
