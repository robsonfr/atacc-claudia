/*
 * ATAC-C para MSX 1
 *
 * Port do ATAC-C (1994, Robson dos Santos Franca, Ricardo S. Silva e
 * Roger Alvarenga - ETE Lauro Gomes) a partir do codigo reconstruido em
 * src/ourgame.c. As regras, os textos e a sequencia de telas seguem o
 * original de DOS; o que muda e a parte de video, som e teclado:
 *
 *   - SCREEN 2 (256x192) no lugar da CGA 320x200. A area de jogo mantem as
 *     coordenadas originais (10,10)-(240,160).
 *   - nave, inimigo e itens viram sprites de hardware (2 ou 3 sprites de
 *     uma cor cada, ver gera_tabelas.py); laser e explosoes sao desenhados
 *     no bitmap, como no original.
 *   - a colisao do laser continua sendo "pixel aceso no caminho", agora
 *     olhando o bitmap e as mascaras dos sprites.
 *   - setas ou joystick movem a nave; ESPACO ou botao atira.
 *   - som pelo PSG, com as mesmas frequencias aleatorias de 300 a 800 Hz.
 *   - ponto flutuante trocado por inteiros e tabelas.
 *
 * Compilar: make   (SDCC 4.x; gera atacc.rom, cartucho de 32 KB)
 */

#include <string.h>
#include "tabelas.h"

typedef unsigned char u8;
typedef signed char   s8;
typedef unsigned int  u16;
typedef unsigned long u32;

/* ------------------------------------------------------------------ */
/* hardware                                                           */
/* ------------------------------------------------------------------ */

__sfr __at 0x98 VDP_DADO;
__sfr __at 0x99 VDP_CTRL;
__sfr __at 0xA0 PSG_REG;
__sfr __at 0xA1 PSG_DADO;

#define JIFFY   (*(volatile u16 *)0xFC9E)
#define CGTABL  (*(u8 **)0x0004)

#define DI()    __asm di __endasm
#define EI()    __asm ei __endasm
#define HALT()  __asm halt __endasm

#define PADROES 0x0000
#define CORES   0x2000
#define NOMES   0x1800
#define SPR_ATR 0x1B00
#define SPR_PAD 0x3800

/* cores do jogo (indices da paleta CGA 0) -> cores do MSX */
#define PRETO    0
#define VERDE    1
#define VERMELHO 2
#define AMARELO  3
static const u8 bit_x[8]     = { 0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01 };
static const u8 mascara_e[8] = { 0xFF, 0x7F, 0x3F, 0x1F, 0x0F, 0x07, 0x03, 0x01 };
static const u8 mascara_d[8] = { 0x80, 0xC0, 0xE0, 0xF0, 0xF8, 0xFC, 0xFE, 0xFF };

static void vdp_reg(u8 r, u8 v)
{
    VDP_CTRL = v;
    VDP_CTRL = 0x80 | r;
}

static void vdp_escreve_em(u16 a)
{
    VDP_CTRL = a & 0xFF;
    VDP_CTRL = 0x40 | (a >> 8);
}

static void vram_preenche(u16 a, u8 v, u16 n)
{
    DI();
    vdp_escreve_em(a);
    while (n--)
        VDP_DADO = v;
    EI();
}

static void vram_copia(u16 a, const u8 *src, u16 n)
{
    DI();
    vdp_escreve_em(a);
    while (n--)
        VDP_DADO = *src++;
    EI();
}

/* ---- BIOS */

/* chamadas a BIOS: parametro em A, resultado em A (convencao sdcccall 1) */
#define CHAMADA_BIOS(nome, endereco)            \
static u8 nome(u8 a) __naked                    \
{                                               \
    (void)a;                                    \
    __asm                                       \
        push    ix                              \
        push    iy                              \
        call    endereco                        \
        pop     iy                              \
        pop     ix                              \
        ret                                     \
    __endasm;                                   \
}

CHAMADA_BIOS(bios_chget,  0x009F)
CHAMADA_BIOS(bios_gtstck, 0x00D5)
CHAMADA_BIOS(bios_gttrig, 0x00D8)
CHAMADA_BIOS(bios_kilbuf, 0x0156)

static u8 tecla_disponivel(void) __naked
{
    __asm
        push    ix
        push    iy
        call    0x009C
        pop     iy
        pop     ix
        ld      a, #0
        ret     z
        inc     a
        ret
    __endasm;
}

/* ---- numeros aleatorios: xorshift de 16 bits (o rand() do SDCC e lento) */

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

static u8 cor_atual = AMARELO;          /* setcolor() */

static u16 endereco(u8 x, u8 y)
{
    return ((u16)(y & 0xF8) << 5) | (x & 0xF8) | (y & 7);
}

/* pixel.s */
u8 px, py, pc, pm, pn;
const u8 *pbuf;
void pset_rapido(void);
u8 ponto_aceso(void);
void grupo(void);
void linha_buf(void);

static void putpixel(int x, int y, u8 c)
{
    if ((u16)x > 255 || (u16)y > 191)
        return;
    px = x;
    py = y;
    pc = c;
    pset_rapido();
}

static u8 getpixel(int x, int y)
{
    if ((u16)x > 255 || (u16)y > 191)
        return 0;
    px = x;
    py = y;
    return ponto_aceso();
}

/* bar(): retangulo cheio, como no BGI */
/* buffers estaticos: o SDCC gera codigo lento para vetores na pilha */
static u8 buf_linha[34];

static void bar_cor(int x1, int y1, int x2, int y2, u8 c)
{
    u8 y, b1, b2;

    if (x1 < 0) x1 = 0;
    if (y1 < 0) y1 = 0;
    if (x2 > 255) x2 = 255;
    if (y2 > 191) y2 = 191;
    if (x1 > x2 || y1 > y2)
        return;
    b1 = (u8)x1 >> 3;
    b2 = (u8)x2 >> 3;
    memset(buf_linha, 0xFF, b2 - b1 + 1);
    buf_linha[0] &= mascara_e[x1 & 7];
    buf_linha[b2 - b1] &= mascara_d[x2 & 7];
    px = x1;
    pc = c;
    pbuf = buf_linha;
    pn = b2 - b1 + 1;
    for (y = y1; ; y++) {
        py = y;
        linha_buf();
        if (y == (u8)y2)
            break;
    }
}

/* line(): o jogo so usa linhas horizontais e verticais */
static void line(int x1, int y1, int x2, int y2)
{
    int t;
    if (x1 > x2) { t = x1; x1 = x2; x2 = t; }
    if (y1 > y2) { t = y1; y1 = y2; y2 = t; }
    bar_cor(x1, y1, x2, y2, cor_atual);
}

/* ---- sprites: tabela-sombra de atributos, enviada ao VDP de uma vez */

#define SLOT_NAVE    0       /* 3 sprites */
#define SLOT_INIMIGO 3       /* 2 sprites */
#define SLOT_ITEM    5       /* 2 sprites */
#define MAX_SLOTS    13
static u8 sat[MAX_SLOTS * 4 + 1];

static void sprites_envia(void)
{
    vram_copia(SPR_ATR, sat, sizeof(sat));
}

static void sprites_esconde(void)
{
    u8 i;
    for (i = 0; i < MAX_SLOTS; i++)
        sat[i * 4] = 0xC0;              /* abaixo da tela visivel */
    sat[MAX_SLOTS * 4] = 0xD0;          /* fim da lista */
    sprites_envia();
}

static void objeto(u8 slot, u8 tipo, int x, int y)
{
    u8 i, n, p;
    n = spr_ncamadas[tipo];
    p = spr_primeira[tipo];
    for (i = 0; i < n; i++, slot++, p++) {
        sat[slot * 4 + 0] = (u8)(y - 1);
        sat[slot * 4 + 1] = (u8)x;
        sat[slot * 4 + 2] = p * 4;
        sat[slot * 4 + 3] = spr_cor[p];
    }
}

static void esconde_objeto(u8 slot, u8 tipo)
{
    u8 i;
    for (i = 0; i < spr_ncamadas[tipo]; i++)
        sat[(slot + i) * 4] = 0xC0;
}

/* pixel do desenho original (16x16) na posicao (px, py) relativa ao objeto */
static u8 objeto_aceso(u8 tipo, int ox, int oy, int x, int y)
{
    x -= ox;
    y -= oy;
    if (x < 0 || x > 15 || y < 0 || y > 15)
        return 0;
    return (spr_mascara[tipo * 16 + y] & (0x8000 >> x)) != 0;
}

/* ---- texto: fonte 8x8 da BIOS, avanco de 6 pixels */

#define LARG_CHAR 6
static u8 tam_x = 1, tam_y = 1;         /* settextstyle() */

static u8 fonte_bit(char ch, u8 col, u8 lin)
{
    return CGTABL[(u8)ch * 8 + lin] & bit_x[col];
}

/* desenha uma linha de pixels: buf[] com os bits alinhados a partir de x & ~7 */
static void linha_bits(int x, int y, const u8 *buf, u8 n)
{
    if ((u16)y > 191 || (u16)x > 255)
        return;
    px = x;
    py = y;
    pc = cor_atual;
    pbuf = buf;
    pn = n;
    linha_buf();
}

/* monta cada linha de pixels do texto inteiro num buffer e grava so os
   bytes acesos (fundo transparente, como no BGI) */
static void outtextxy(int x, int y, const char *s)
{
    static u8 lin, rep, col, g, o;
    static u16 b;
    static const char *p;
    u8 *buf = buf_linha;

    for (lin = 0; lin < 8; lin++) {
        memset(buf, 0, sizeof(buf_linha));
        b = x & 7;
        for (p = s; *p && b < 256; p++, b += LARG_CHAR * tam_x) {
            g = CGTABL[(u8)*p * 8 + lin] & 0xFC;
            if (!g)
                continue;
            if (tam_x == 1) {
                o = b & 7;
                buf[b >> 3] |= g >> o;
                if (o > 2)
                    buf[(b >> 3) + 1] |= g << (8 - o);
            } else {
                o = 0;
                for (col = 0; col < LARG_CHAR; col++)
                    for (rep = 0; rep < tam_x; rep++, o++)
                        if (g & bit_x[col])
                            buf[(b + o) >> 3] |= bit_x[(b + o) & 7];
            }
        }
        for (rep = 0; rep < tam_y; rep++)
            linha_bits(x, y + lin * tam_y + rep, buf, (b + 7) >> 3);
    }
}

/* texto na vertical, lido de baixo para cima (VERT_DIR do BGI) */
static void outtext_vertical(int x, int y_base, const char *s)
{
    u8 col, lin;
    for (; *s; s++, y_base -= LARG_CHAR)
        for (lin = 0; lin < 8; lin++)
            for (col = 0; col < LARG_CHAR; col++)
                if (fonte_bit(*s, col, lin))
                    putpixel(x + lin, y_base - col, cor_atual);
}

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
    if (fonte == 0)
        tam_y = tamanho;
    else
        tam_y = (tamanho * 6 + 4) / 8;
    if (tam_y < 1) tam_y = 1;
    tam_x = tam_y;
}

/* coluna x de um texto ampliado comecando em ox: bit 7 = linha 0 da fonte
   (usado nas revelacoes da abertura) */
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
        if (fonte_bit(s[c], col, lin))
            bits |= 0x80 >> lin;
    return bits;
}

/* ------------------------------------------------------------------ */
/* tela, som e tempo                                                  */
/* ------------------------------------------------------------------ */

static void cleardevice(void)
{
    sprites_esconde();
    vram_preenche(PADROES, 0x00, 6144);
    vram_preenche(CORES, 0x11, 6144);
}

static void inicia_video(void)
{
    u16 i;

    DI();
    vdp_reg(0, 0x02);           /* modo grafico II */
    vdp_reg(1, 0xE2);           /* 16 KB, tela ligada, interrupcao, sprites 16x16 */
    vdp_reg(2, 0x06);           /* nomes em 0x1800 */
    vdp_reg(3, 0xFF);           /* cores em 0x2000 */
    vdp_reg(4, 0x03);           /* padroes em 0x0000 */
    vdp_reg(5, 0x36);           /* atributos de sprite em 0x1B00 */
    vdp_reg(6, 0x07);           /* padroes de sprite em 0x3800 */
    vdp_reg(7, 0x01);           /* borda preta */
    vdp_escreve_em(NOMES);
    for (i = 0; i < 768; i++)
        VDP_DADO = (u8)i;
    EI();
    vram_copia(SPR_PAD, spr_padroes, sizeof(spr_padroes));
    cleardevice();
}

static void psg(u8 r, u8 v)
{
    DI();
    PSG_REG = r;
    PSG_DADO = v;
    EI();
}

/* sound(rand() % 500 + 300): tom aleatorio entre 300 e 800 Hz */
static void som_aleatorio(void)
{
    u16 periodo = 140 + (rand() & 0xFF);       /* 111861 / periodo = 280 a 800 Hz */
    psg(0, periodo & 0xFF);
    psg(1, periodo >> 8);
    psg(8, 12);
}

static void nosound(void)
{
    psg(8, 0);
}

static void inicia_som(void)
{
    psg(7, 0xBE);               /* so o tom do canal A; portas A entrada, B saida */
    nosound();
}

static u8 botao(void)
{
    return bios_gttrig(0) || bios_gttrig(1);
}

static u8 direcao(void)
{
    u8 d = bios_gtstck(0);
    if (!d)
        d = bios_gtstck(1);
    return d;
}

/* espera uma tecla (ou o botao do joystick) */
static void espera_tecla(void)
{
    bios_kilbuf(0);
    while (botao())
        HALT();
    for (;;) {
        if (tecla_disponivel()) {
            bios_chget(0);
            return;
        }
        if (botao()) {
            while (botao())
                HALT();
            return;
        }
        HALT();
    }
}

static u8 getch(void)
{
    bios_kilbuf(0);
    return bios_chget(0);
}

/* ------------------------------------------------------------------ */
/* jogo                                                               */
/* ------------------------------------------------------------------ */

static const u8 tempos[3] = { 4, 2, 1 };   /* 60, 30 e 10 ms no original, em quadros */
u32 record;                     /* global para os testes no emulador */
static char nome[4];

static u32 score;
static u8  velocidade, dificuldade;
int nave_x;                     /* globais para os testes no emulador */
static u8  nave_visivel;
static int vidas, abatidos, abatido, pontuou, novo_record, tiro_duplo;
static int inimigo_base;
int inimigo_x, inimigo_y;
static u8  inimigo_visivel;
static u8  vida_on, power_on, bonus_on;
static int vida_x, vida_y, power_x, power_y, bonus_x, bonus_y;
static char texto[12];

/* centraliza um texto (a funcao centra() do original) */
static int centra(const char *s, int y, u8 fonte, u8 tamanho)
{
    int largura;
    settextstyle(fonte, tamanho);
    while ((largura = textwidth(s)) > 256 && tam_x > 1)
        tam_x--;
    outtextxy((256 - largura) / 2, y, s);
    return largura;
}

/* sprintf(texto, "%07.0f", v) */
static void formata(u32 v)
{
    s8 i;
    for (i = 6; i >= 0; i--) {
        texto[i] = '0' + (u8)(v % 10);
        v /= 10;
    }
    texto[7] = 0;
}

/* ---- pixel aceso: bitmap ou qualquer objeto visivel */

static u8 aceso(int x, int y)
{
    if (getpixel(x, y))
        return 1;
    if (nave_visivel && objeto_aceso(NAVE, nave_x, 144, x, y))
        return 1;
    if (inimigo_visivel && objeto_aceso(INIMIGO, inimigo_x, inimigo_y, x, y))
        return 1;
    if (vida_on && objeto_aceso(VIDAEXTRA, vida_x, vida_y, x, y))
        return 1;
    if (power_on && objeto_aceso(POWERUP, power_x, power_y, x, y))
        return 1;
    if (bonus_on && objeto_aceso(BONUS, bonus_x, bonus_y, x, y))
        return 1;
    return 0;
}

static u8 continua(int passo, int y, int y_fim)
{
    if (passo < 0)
        return y >= y_fim;
    return y <= y_fim;
}

static u8 laser_pausa = 1;      /* pausa a cada 16 linhas para o raio ser visto */

/* raio laser vertical; devolve 1 se passou por algum pixel aceso */
static u8 laser(int x, int y_ini, int y_fim, int passo, u8 som)
{
    int y;
    u8 k, acertou = 0, n = 0;

    for (y = y_ini + 8; continua(passo, y, y_fim); y += passo) {
        for (k = 0; k < 2; k++) {
            if (tiro_duplo) {
                if (aceso(nave_x + 3, y) || aceso(nave_x + 12, y))
                    acertou = 1;
                putpixel(nave_x + 3, y, rand() & 3);
                putpixel(nave_x + 12, y, rand() & 3);
            }
            if (continua(-passo, y, y_ini)) {
                if (aceso(x + k, y))
                    acertou = 1;
                putpixel(x + k, y, rand() & 3);
            }
            if (som)
                som_aleatorio();
        }
        if (laser_pausa && (++n & 15) == 0)
            HALT();
    }
    nosound();

    k = cor_atual;
    cor_atual = PRETO;
    line(x, y_ini, x, y_fim);
    line(x + 1, y_ini, x + 1, y_fim);
    if (tiro_duplo) {
        line(nave_x + 3, y_ini + 8, nave_x + 3, y_fim);
        line(nave_x + 12, y_ini + 8, nave_x + 12, y_fim);
    }
    cor_atual = k;
    return acertou;
}

/* explosao circular centrada em (x, y) */
static void explosao(int x, int y)
{
    u8 r, j;

    for (r = 0; r <= 8; r++) {
        for (j = 0; j < 15; j++) {
            if (r > 2)
                putpixel(x + exp_dx[(r - 2) * 15 + j], y + exp_dy[(r - 2) * 15 + j], PRETO);
            putpixel(x + exp_dx[r * 15 + j], y + exp_dy[r * 15 + j], rand() & 3);
        }
        HALT();
    }
    for (r = 6; r <= 8; r++)
        for (j = 0; j < 15; j++)
            putpixel(x + exp_dx[r * 15 + j], y + exp_dy[r * 15 + j], PRETO);

    for (r = 0; r <= 8; r++) {
        for (j = 0; j < 4; j++)
            bar_cor(x - r, y - r, x + r, y + r, rand() & 3);
        bar_cor(x - r, y - r, x + r, y + r, PRETO);
    }
    /* o original terminava com setcolor(16) por engano; aqui nao ha esse efeito */
}

/* altura ate onde o tiro do jogador sobe: o objeto mais alto */
static int alvo(void)
{
    int y = inimigo_y;
    if (bonus_on && bonus_y < inimigo_y && bonus_y < power_y && bonus_y < vida_y)
        y = bonus_y;
    if (power_on && power_y < inimigo_y && power_y < bonus_y && power_y < vida_y)
        y = power_y;
    if (vida_on && vida_y < inimigo_y && vida_y < power_y && vida_y < bonus_y)
        y = vida_y;
    return y;
}

/* dispara; devolve 1=inimigo 2=power up 3=bonus 4=vida extra 0=nada */
static u8 tiro(void)
{
    int dist[4], dist2[4];
    u8 k;

    dist[0]  = abs((nave_x + 8) - (inimigo_x + 8));
    dist[1]  = abs((nave_x + 8) - (power_x + 8));
    dist[2]  = abs((nave_x + 8) - (bonus_x + 8));
    dist[3]  = abs((nave_x + 8) - (vida_x + 8));
    dist2[0] = abs((nave_x + 3) - (inimigo_x + 8));
    dist2[1] = abs((nave_x + 3) - (power_x + 8));
    dist2[2] = abs((nave_x + 3) - (bonus_x + 8));
    dist2[3] = abs((nave_x + 3) - (vida_x + 8));

    if (laser(nave_x + 7, 144, alvo(), -1, 1))
        for (k = 0; k < 4; k++) {
            if (dist[k] <= 8)
                return k + 1;
            if (tiro_duplo && dist2[k] <= 8)
                return k + 1;
        }
    return 0;
}

/* ---- telas */

static void personagens(void)
{
    cor_atual = AMARELO;
    centra("Personagens e valores :", 10, 0, 1);
    objeto(0, NAVE, 10, 40);
    objeto(3, INIMIGO, 10, 60);
    objeto(5, POWERUP, 10, 80);
    objeto(7, VIDAEXTRA, 10, 100);
    objeto(9, BONUS, 10, 120);
    sprites_envia();
    settextstyle(0, 1);
    outtextxy(40, 44, "Sua Nave");
    outtextxy(40, 64, "O Inimigo: 100 pontos");
    outtextxy(40, 84, "Power Up: 50 pontos + poder de fogo");
    outtextxy(40, 104, "Vida Extra: Mais uma vida");
    outtextxy(40, 124, "Bonus: 1000 pontos");
    centra("Pressione qualquer tecla...", 160, 3, 1);
    espera_tecla();
    cleardevice();
}

#define ETE_X  38
#define ETE_Y  11
#define ANOS_X 23
#define ANOS_Y 120

static void abertura(void)
{
    int x, k, h, a;
    u8 bits, i;

    cleardevice();
    laser_pausa = 0;

    /* a nave cruza a tela "escrevendo" ETE LAURO GOMES com o laser */
    for (x = 24; x <= 212; x += 2) {
        objeto(SLOT_NAVE, NAVE, x, 40);
        sprites_envia();
        nave_x = x;
        cor_atual = AMARELO;
        laser(x + 7, 35, 11, -1, 1);
        settextstyle(1, 3);
        for (k = 0; k < 2; k++) {
            bits = coluna_texto("ETE LAURO GOMES", ETE_X, x + 7 + k);
            for (h = 15; h >= 0; h--) {
                /* ruido na cor do texto: no MSX 1 cada grupo de 8 pixels
                   tem uma cor so, e um ruido colorido mancharia as letras */
                putpixel(x + 7 + k, h + ETE_Y, (rand() & 1) ? AMARELO : PRETO);
                putpixel(x + 7 + k, h + ETE_Y, (bits & (0x80 >> (h >> 1))) ? AMARELO : PRETO);
            }
        }
    }

    /* redesenha o texto: o laser deixa cores trocadas nos grupos de 8 pixels */
    cor_atual = AMARELO;
    outtextxy(ETE_X, ETE_Y, "ETE LAURO GOMES");

    /* nave e inimigo voltam juntos ate o meio */
    for (k = 212; k >= 152; k--) {
        objeto(SLOT_NAVE, NAVE, k, 40);
        objeto(SLOT_INIMIGO, INIMIGO, k, 60);
        sprites_envia();
        HALT();
    }
    nave_visivel = 1;
    nave_x = 152;
    laser_pausa = 1;
    laser(160, 58, 39, -1, 1);
    explosao(160, 48);
    esconde_objeto(SLOT_INIMIGO, INIMIGO);
    sprites_envia();
    nave_visivel = 0;

    /* o inimigo cruza a tela revelando "30 anos", com som */
    settextstyle(4, 7);
    for (x = 0; x < 236; x += 2) {
        objeto(SLOT_INIMIGO, INIMIGO, x, 100);
        sprites_envia();
        for (k = 0; k < 2; k++) {
            bits = coluna_texto("30 anos", ANOS_X, x + 7 + k);
            h = 0x01;                       /* bit da linha 7 da fonte */
            i = 5;                          /* 5 pixels por linha da fonte */
            for (a = 39; a >= 0; a--) {
                putpixel(x + 7 + k, a + ANOS_Y, (rand() & 1) ? VERMELHO : PRETO);
                putpixel(x + 7 + k, a + ANOS_Y, (bits & h) ? VERMELHO : PRETO);
                if (--i == 0) {
                    i = 5;
                    h <<= 1;
                }
            }
            som_aleatorio();
        }
    }
    nosound();
    esconde_objeto(SLOT_INIMIGO, INIMIGO);
    sprites_envia();
    cor_atual = VERMELHO;
    outtextxy(ANOS_X, ANOS_Y, "30 anos");
    espera_tecla();

    /* fecha a tela como uma cortina */
    sprites_esconde();
    cor_atual = PRETO;
    for (a = 0; a < 96; a++) {
        line(0, a, 255, a);
        line(0, 191 - a, 255, 191 - a);
    }

    cor_atual = AMARELO;
    centra("Robson dos Santos Franca", 40, 4, 2);
    h = textheight();
    a = h + 46;
    centra("Ricardo S. Silva", a, 4, 2);
    centra("e Roger Alvarenga", a + h + 4, 4, 2);
    centra("APRESENTAM ...", 150, 1, 3);
    espera_tecla();
    cleardevice();

    cor_atual = VERMELHO;
    centra("ATAC-C", 20, 1, 5);
    x = textheight();
    line(10, x + 23, 245, x + 23);
    line(10, x + 26, 245, x + 26);
    settextstyle(0, 1);
    h = textheight();
    cor_atual = AMARELO;
    outtextxy(5, 80, "ATAC-C(c) Todos os direitos reservados...");
    outtextxy(5, h + 82, "... a turma 2o. O da area de PD e");
    outtextxy(5, h * 2 + 84, " a ETE LAURO GOMES pelos seus 30 anos");
    centra("Pressione uma tecla para seguir...", 150, 0, 1);
    espera_tecla();
    cleardevice();
}

static void instrucoes(void)
{
    cleardevice();
    cor_atual = VERDE;
    settextstyle(0, 1);
    centra("Instrucoes", 4, 0, 1);
    outtextxy(2,  16, "Seu objetivo e' destruir as naves");
    outtextxy(2,  24, "inimigas que sobrevoam sobre voce.");
    outtextxy(2,  32, ".Para isso voce dispoe de um canhao");
    outtextxy(2,  40, " de longo alcance. Aperte <ESPACO> p/");
    outtextxy(2,  48, "atirar. Utilize tambem as SETAS");
    outtextxy(2,  56, "para se mover. Se destruir o");
    outtextxy(2,  64, "(P) obtera mais dois tiros extras.");
    outtextxy(2,  72, "Ha', entretanto, um porem... se 5 ");
    outtextxy(2,  80, "naves descerem para o fim da tela...");
    outtextxy(2,  88, "GAME OVER!! Tem um indicador abaixo ");
    outtextxy(2,  96, "que indica as naves que desceram,so");
    outtextxy(2, 104, "que ao contrario... Assim se tem 2 ");
    outtextxy(2, 112, "naves significa que 3 ja desceram...");
    outtextxy(2, 120, "De vez em quando esse simbolo cai na");
    outtextxy(2, 128, "tela. Se destrui-lo, voce \"ganha\" 3 vi-");
    outtextxy(2, 136, "das extras. Tem tambem um (B) que da ");
    outtextxy(2, 144, "1000 pontos se voce destrui-lo");
    outtextxy(53, 156, "B O A   S O R T E   ! ! !");
    centra("Pressione qualquer tecla para comecar...", 172, 0, 1);
    espera_tecla();
}

static void escolhe_dificuldade(void)
{
    u8 c;

    cleardevice();
    cor_atual = AMARELO;
    centra("Escolha a dificuldade", 20, 4, 4);
    settextstyle(0, 1);
    outtextxy(20, 60, "1. Facil");
    outtextxy(20, 100, "2. Dificil");
    c = getch();
    if (c == '1' || c == '2')
        dificuldade = c - '1';
    else
        dificuldade = 0;
    centra("Pressione qualquer tecla", 140, 1, 1);
}

static void velocidade_jogo(void)
{
    u8 c;

    cleardevice();
    cor_atual = AMARELO;
    centra("Selecione a velocidade", 20, 1, 1);
    settextstyle(0, 1);
    outtextxy(15, 40, "1. Lento");
    outtextxy(15, 60, "2. Medio");
    outtextxy(15, 80, "3. Rapido");
    c = getch();
    if (c >= '1' && c <= '3')
        velocidade = tempos[c - '1'];
    else
        velocidade = 2;
    centra("Pressione qualquer tecla", 140, 1, 1);
    espera_tecla();
    escolhe_dificuldade();
}

/* moldura da area de jogo */
static void tela(void)
{
    cleardevice();
    bar_cor(0, 0, 255, 191, VERMELHO);
    bar_cor(10, 10, 240, 160, PRETO);
    cor_atual = PRETO;
    settextstyle(0, 1);
    outtext_vertical(244, 104, "ETE LAURO GOMES");
    outtext_vertical(244, 157, "30 anos");
    outtextxy(12, 166, "SCORE :");
    outtextxy(12, 178, "RECORD:");
}

/* indicador de vidas: icones da vida extra, em preto sobre o vermelho */
#define VIDAS_X 168             /* multiplo de 8: cada icone ocupa 2 bytes */
#define VIDAS_Y 163

static void mostra_vidas(void)
{
    u8 i, y;
    bar_cor(VIDAS_X, VIDAS_Y, VIDAS_X + 80, VIDAS_Y + 15, VERMELHO);
    cor_atual = PRETO;
    for (y = 0; y < 16; y++) {
        memset(buf_linha, 0, 10);
        for (i = 0; i < vidas && i < 5; i++) {
            buf_linha[i * 2]     = icone_vida[y] >> 8;
            buf_linha[i * 2 + 1] = icone_vida[y] & 0xFF;
        }
        linha_bits(VIDAS_X, VIDAS_Y + y, buf_linha, 10);
    }
}

static void placar(void)
{
    if (score > record) {
        novo_record = 1;
        record = score;
        nome[0] = 'H';
        nome[1] = 'I';
        nome[2] = ' ';
        nome[3] = 0;
    }
    /* no MSX 1 cada grupo de 8 pixels tem uma cor so: o nome colorido
       precisa de fundo preto */
    cor_atual = tiro_duplo ? AMARELO : VERDE;
    bar_cor(104, 177, 127, 186, PRETO);
    outtextxy(106, 178, nome);
    cor_atual = PRETO;
    formata(score);
    bar_cor(58, 166, 102, 174, VERMELHO);
    outtextxy(60, 166, texto);
    formata(record);
    bar_cor(58, 178, 102, 186, VERMELHO);
    outtextxy(60, 178, texto);
}

static void mostra_nave(void)
{
    if (nave_visivel)
        objeto(SLOT_NAVE, NAVE, nave_x, 144);
    else
        esconde_objeto(SLOT_NAVE, NAVE);
}

/* item caindo: devolve o novo "ligado" */
static u8 cai_item(u8 on, u8 tipo, int x, int *y)
{
    if (on && *y < 128) {
        (*y)++;
        objeto(SLOT_ITEM, tipo, x, *y);
    }
    if (on && *y >= 128) {
        esconde_objeto(SLOT_ITEM, tipo);
        *y = 14;
        return 0;
    }
    return on;
}

static void novo_item(u8 *on, int *x, int *y, int chance)
{
    if (rand() % 1000 < chance / (dificuldade + 1) && !power_on && !bonus_on && !vida_on) {
        *on = 1;
        *y = 14;
        do *x = rand() % 214 + 10; while (*x == inimigo_base);
    }
}

static void jogo(void)
{
    u8 d, resultado, vidas_antes;
    u16 quadro;

    tela();
    tiro_duplo = 0;
    score = 0;
    abatidos = power_on = bonus_on = vida_on = 0;
    vida_y = power_y = bonus_y = 14;
    nave_x = 152;
    nave_visivel = 1;
    vidas = 5;
    novo_record = 0;
    mostra_nave();
    sprites_envia();
    mostra_vidas();
    pontuou = 1;
    placar();

    do {
        /* ---- novo inimigo (e talvez um item) */
        srand(JIFFY);
        inimigo_base = rand() % 214 + 10;
        abatido = 0;
        novo_item(&vida_on, &vida_x, &vida_y, 100);
        novo_item(&power_on, &power_x, &power_y, 200);
        novo_item(&bonus_on, &bonus_x, &bonus_y, 200);
        inimigo_y = 10;
        inimigo_visivel = 1;

        do {
            quadro = JIFFY;
            vidas_antes = vidas;

            /* ---- inimigo desce oscilando */
            inimigo_x = inimigo_base + cos20[inimigo_y % 90];
            if (inimigo_x < 11)  inimigo_x = 11;
            if (inimigo_x > 224) inimigo_x = 224;
            objeto(SLOT_INIMIGO, INIMIGO, inimigo_x, inimigo_y);

            /* ---- itens caindo */
            vida_on  = cai_item(vida_on, VIDAEXTRA, vida_x, &vida_y);
            power_on = cai_item(power_on, POWERUP, power_x, &power_y);
            bonus_on = cai_item(bonus_on, BONUS, bonus_x, &bonus_y);

            /* ---- teclado / joystick */
            d = direcao();
            if (d >= 6 && d <= 8 && nave_x > 10)
                nave_x--;
            if (d >= 2 && d <= 4 && nave_x < 224)
                nave_x++;
            mostra_nave();
            sprites_envia();

            /* ---- no modo dificil o inimigo atira */
            if (dificuldade != 0 && rand() % 1000 < 50 && inimigo_y <= 112) {
                d = tiro_duplo;
                tiro_duplo = 0;
                resultado = laser(inimigo_x + 7, inimigo_y + 16, 150, 1, 1);
                tiro_duplo = d;
                if (resultado && abs(nave_x - inimigo_x) < 8) {
                    nave_visivel = 0;
                    mostra_nave();
                    sprites_envia();
                    explosao(nave_x + 8, 152);
                    vidas--;
                    nave_x = 152;
                    nave_visivel = vidas != 0;
                    mostra_nave();
                    sprites_envia();
                }
            }

            pontuou = 0;
            if (botao()) {
                resultado = tiro();
                switch (resultado) {
                case 1:                             /* inimigo */
                    pontuou = 1;
                    inimigo_visivel = 0;
                    esconde_objeto(SLOT_INIMIGO, INIMIGO);
                    sprites_envia();
                    explosao(inimigo_x + 8, inimigo_y + 8);
                    score += 100;
                    abatidos++;
                    abatido = 1;
                    break;
                case 2:                             /* power up */
                    if (power_on) {
                        pontuou = 1;
                        power_on = 0;
                        esconde_objeto(SLOT_ITEM, POWERUP);
                        sprites_envia();
                        explosao(power_x + 8, power_y + 8);
                        score += 50;
                        tiro_duplo = 1;
                    }
                    break;
                case 3:                             /* bonus */
                    if (bonus_on) {
                        pontuou = 1;
                        bonus_on = 0;
                        esconde_objeto(SLOT_ITEM, BONUS);
                        sprites_envia();
                        explosao(bonus_x + 8, bonus_y + 8);
                        score += 1000;
                    }
                    break;
                case 4:                             /* vida extra */
                    if (vida_on) {
                        pontuou = 1;
                        vida_on = 0;
                        esconde_objeto(SLOT_ITEM, VIDAEXTRA);
                        sprites_envia();
                        explosao(vida_x + 8, vida_y + 8);
                        score += 500;
                        vidas += 3;
                    }
                    break;
                }
            }

            if (vidas > 5) vidas = 5;
            if (vidas != vidas_antes)
                mostra_vidas();
            if (pontuou)
                placar();

            /* ---- ritmo: espera ate completar "velocidade" quadros */
            while ((u16)(JIFFY - quadro) < velocidade)
                HALT();
            inimigo_y++;
        } while (inimigo_y <= 128 && !abatido);

        /* ---- inimigo chegou ao fim da tela */
        inimigo_visivel = 0;
        esconde_objeto(SLOT_INIMIGO, INIMIGO);
        sprites_envia();
        if (!abatido) {
            tiro_duplo = 0;
            vidas--;
            mostra_vidas();
        }
    } while (vidas > 0 && abatidos < 50);
}

static void fim_de_jogo(void)
{
    u8 c, n;

    vida_on = power_on = bonus_on = 0;
    sprites_esconde();
    cor_atual = VERMELHO;
    if (abatidos == 50)
        centra("PARABENS !", 60, 1, 4);
    else
        centra("GAME OVER", 60, 1, 4);
    settextstyle(0, 1);

    if (novo_record) {
        cor_atual = AMARELO;
        outtextxy(24, 120, "Entre seu nome :");
        n = 0;
        bios_kilbuf(0);
        for (;;) {
            bar_cor(126, 120, 146, 128, PRETO);
            texto[n] = 0;
            outtextxy(126, 120, texto);
            c = bios_chget(0);
            if (c == 13)
                break;
            if (c == 8 && n > 0)
                n--;
            else if (c >= ' ' && c < 127 && n < 3)
                texto[n++] = c;
        }
        for (c = 0; c < 3; c++)
            nome[c] = c < n ? texto[c] : ' ';
        nome[3] = 0;
    }
    cor_atual = VERDE;
    centra("Aperte qualquer tecla p/ recomecar...", 150, 2, 1);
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
    srand(JIFFY);

    abertura();
    personagens();
    for (;;) {
        velocidade_jogo();
        instrucoes();
        jogo();
        fim_de_jogo();
    }
}
