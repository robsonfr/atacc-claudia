/*
 * ATAC-C  (c) 1994
 * Robson dos Santos Franca, Ricardo S. Silva e Roger Alvarenga
 * ETE Lauro Gomes - 30 anos - turma 2o. O, area de PD
 *
 * Codigo-fonte RECONSTRUIDO a partir de OURGAME.EXE (12/10/1994).
 * Compilador original: Turbo C 2.0, modelo MEDIUM (codigo far, dados near),
 * graficos BGI em CGA 320x200, 4 cores.
 *
 * Os nomes de funcoes e variaveis foram inventados na reconstrucao; a
 * logica, as constantes, os textos e a ordem das chamadas seguem o binario.
 * Comentarios "[EXE xxxx]" indicam o deslocamento da rotina no segmento de
 * codigo do jogo (segmento 0456h do executavel).
 *
 * Para compilar no Turbo C 2.0:
 *     tcc -mm ourgame.c graphics.lib
 * (CGA.BGI e os arquivos .CHR precisam estar no diretorio do jogo)
 */

#include <graphics.h>
#include <conio.h>
#include <dos.h>
#include <io.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>

/* ---- desenhos: ATAC-C.BMP sao 5 blocos de getimage() de 16x16 (70 bytes) */
#define TAM_DESENHO 70
#define NAVE        (desenhos + 0 * TAM_DESENHO)
#define INIMIGO     (desenhos + 1 * TAM_DESENHO)
#define POWERUP     (desenhos + 2 * TAM_DESENHO)
#define VIDAEXTRA   (desenhos + 3 * TAM_DESENHO)
#define BONUS       (desenhos + 4 * TAM_DESENHO)

/* ---- variaveis globais inicializadas */
int   tempos[3] = { 60, 30, 10 };     /* delay por velocidade: lento/medio/rapido */
float record    = 5000;               /* recorde inicial */
char  nome[4]   = "ROB";              /* iniciais do recordista */

/* ---- variaveis globais */
int   resultado;                      /* o que o tiro acertou (0..4) */
char  img_30anos[305][65];            /* pixels do texto "30 anos" */
int   gd, gm;                         /* driver e modo grafico */
char  teclas;                         /* estado de SHIFT/ALT lido da BIOS */
int   nave_x;
int   dificuldade;                    /* 0 = facil, 1 = dificil */
int   atingido;                       /* tiro do inimigo acertou algo */
int   vidas;                          /* naves que ainda podem descer (max 5) */
int   bonus_x;     float bonus_y;
int   nao_usada1;
int   abatido;                        /* inimigo da vez foi destruido */
char  texto[12];                      /* score/record formatados */
int   vida_on;                        /* item "vida extra" caindo */
int   i;
char  digitado[40];                   /* nome digitado no recorde */
int   abatidos;                       /* inimigos destruidos (50 = vitoria) */
int   bonus_on;
int   pontuou;                        /* score mudou neste quadro */
float nao_usada2;
int   novo_record;                    /* tambem usada como contador */
int   velocidade;                     /* delay do laco principal, em ms */
int   inimigo_base;                   /* coluna em torno da qual o inimigo oscila */
float inimigo_y;
int   tiro_duplo;                     /* ganho com o (P) */
int   nao_usada3;
int   power_x;     float power_y;
int   power_on;
int   guarda;
float inimigo_x;
int   iy;                             /* inimigo_y como inteiro */
int   vida_x;      float vida_y;
struct textsettingstype ts;
char  img_ete[220][25];               /* pixels do texto "ETE LAURO GOMES" */
float score;
int   arquivo;
char  desenhos[5 * TAM_DESENHO];

/* ---- prototipos */
int captura_textos(void);
int abertura(void);
int personagens(void);
int velocidade_jogo(void);
int escolhe_dificuldade(void);
int instrucoes(void);
int tela(void);
int espera_tecla(void);
int centra(char far *s, int y, int fonte, int tamanho);
int alvo(void);
int laser(int x, int y_ini, int y_fim, int passo, int som);
int continua(int passo, int y, int y_fim);
int explosao(int x, int y);
int tiro(void);

/* [EXE 0006] */
main()
{
    printf("\n Aguarge o carregamento dos desenhos...");
    /* Abre em modo TEXTO (padrao do Turbo C). O byte 91 do arquivo vale 1Ah
       (Ctrl-Z), e em modo texto read() para ali: so os primeiros 91 bytes
       sao lidos. Com O_BINARY os 350 bytes seriam carregados. */
    arquivo = open("ATAC-C.BMP", O_RDONLY);
    read(arquivo, desenhos, 350);
    close(arquivo);
    printf("\n Carregamento concluido");
    printf("\n Aperte qualquer tecla para iniciar");
    espera_tecla();

    gd = CGA;
    gm = CGAC0;
    initgraph(&gd, &gm, "");
    captura_textos();
    abertura();
    personagens();
    velocidade_jogo();
    instrucoes();
    tela();

    tiro_duplo = score = nao_usada1 = abatidos = power_on = bonus_on = vida_on = 0;
    nave_x = 152;
    putimage(nave_x, 144, NAVE, XOR_PUT);
    vidas = 5;
    setfillstyle(SOLID_FILL, 2);
    novo_record = 0;

    do {
        /* ---- novo inimigo (e talvez um item) */
        srand(time(NULL));
        inimigo_base = rand() % 214 + 10;
        nao_usada3 = abatido = 0;
        nao_usada2 = 10;

        if (rand() % 1000 < 100 / (dificuldade + 1) && !power_on && !bonus_on && !vida_on) {
            vida_on = 1;
            vida_y = 14;
            do vida_x = rand() % 214 + 10; while (vida_x == inimigo_base);
        }
        if (rand() % 1000 < 200 / (dificuldade + 1) && !power_on && !bonus_on && !vida_on) {
            power_on = 1;
            power_y = 14;
            do power_x = rand() % 214 + 10; while (power_x == inimigo_base);
        }
        if (rand() % 1000 < 200 / (dificuldade + 1) && !power_on && !bonus_on && !vida_on) {
            bonus_on = 1;
            bonus_y = 14;
            do bonus_x = rand() % 214 + 10; while (bonus_x == inimigo_base);
        }
        inimigo_y = 10;

        do {
            /* ---- inimigo desce oscilando */
            iy = inimigo_y;
            if (iy > 10)
                putimage(inimigo_x, iy - 1, INIMIGO, XOR_PUT);
            inimigo_x = cos(inimigo_y * 4.0 / 57.29577951308232) * 20.0 + inimigo_base;
            if (inimigo_x < 11)  inimigo_x = 11;
            if (inimigo_x > 224) inimigo_x = 224;
            putimage(inimigo_x, iy, INIMIGO, XOR_PUT);

            /* ---- no modo dificil o inimigo atira */
            if (dificuldade != 0 && rand() % 1000 < 50 && iy <= 112) {
                guarda = tiro_duplo;
                tiro_duplo = 0;
                atingido = laser(inimigo_x + 7.0, iy + 16, 150, 1, 1);
                tiro_duplo = guarda;
                if (atingido && abs(nave_x - inimigo_x) < 8) {
                    explosao(nave_x + 8, 152);
                    vidas--;
                    nave_x = 152;
                    if (vidas != 0)
                        putimage(nave_x, 144, NAVE, XOR_PUT);
                }
            }

            /* ---- itens caindo */
            if (vida_on == 1 && vida_y < 128) {
                if (vida_y > 14)
                    putimage(vida_x, vida_y, VIDAEXTRA, XOR_PUT);
                vida_y += 1.0;
                putimage(vida_x, vida_y, VIDAEXTRA, XOR_PUT);
            }
            if (vida_on == 1 && vida_y >= 128) {
                vida_on = 0;
                putimage(vida_x, vida_y, VIDAEXTRA, XOR_PUT);
                vida_y = 14;
            }
            if (power_on == 1 && power_y < 128) {
                if (power_y > 14)
                    putimage(power_x, power_y, POWERUP, XOR_PUT);
                power_y += 1.0;
                putimage(power_x, power_y, POWERUP, XOR_PUT);
            }
            if (power_on == 1 && power_y >= 128) {
                power_on = 0;
                putimage(power_x, power_y, POWERUP, XOR_PUT);
                power_y = 14;
            }
            if (bonus_on == 1 && bonus_y < 128) {
                if (bonus_y > 14)
                    putimage(bonus_x, bonus_y, BONUS, XOR_PUT);
                bonus_y += 1.0;
                putimage(bonus_x, bonus_y, BONUS, XOR_PUT);
            }
            if (bonus_on == 1 && bonus_y >= 128) {
                bonus_on = 0;
                putimage(bonus_x, bonus_y, BONUS, XOR_PUT);
                bonus_y = 14;
            }

            /* ---- teclado: estado de SHIFT/ALT direto da BIOS (0040:0017) */
            teclas = peekb(0x40, 0x17) & 0x0F;
            switch (teclas) {
            case 2:                                 /* SHIFT esquerdo */
                if (nave_x > 10) {
                    putimage(nave_x, 144, NAVE, XOR_PUT);
                    nave_x--;
                    putimage(nave_x, 144, NAVE, XOR_PUT);
                }
                break;
            case 1:                                 /* SHIFT direito */
                if (nave_x < 224) {
                    putimage(nave_x, 144, NAVE, XOR_PUT);
                    nave_x++;
                    putimage(nave_x, 144, NAVE, XOR_PUT);
                }
                break;
            }

            pontuou = 0;
            if (teclas & 8) {                       /* ALT: atira */
                resultado = tiro();
                switch (resultado) {
                case 1:                             /* inimigo */
                    pontuou = 1;
                    explosao(inimigo_x + 8.0, iy + 8);
                    score += 100.0;
                    abatidos++;
                    abatido = 1;
                    break;
                case 2:                             /* power up */
                    if (power_on == 1) {
                        pontuou = 1;
                        explosao(power_x + 8, power_y + 8.0);
                        score += 50.0;
                        tiro_duplo = 1;
                        power_on = 0;
                    }
                    break;
                case 3:                             /* bonus */
                    if (bonus_on == 1) {
                        pontuou = 1;
                        explosao(bonus_x + 8, bonus_y + 8.0);
                        bonus_on = 0;
                        score += 1000.0;
                    }
                    break;
                case 4:                             /* vida extra */
                    if (vida_on == 1) {
                        pontuou = 1;
                        explosao(vida_x + 8, vida_y + 8.0);
                        vida_on = 0;
                        score += 500.0;
                        vidas += 3;
                    }
                    break;
                }
            }

            /* ---- indicador de vidas */
            if (vidas > 5) vidas = 5;
            bar(170, 162, 260, 178);
            for (i = 0; i < vidas; i++)
                putimage(i * 16 + 170, 162, VIDAEXTRA, OR_PUT);

            /* ---- placar */
            if (pontuou) {
                if (score > record) {
                    bar(190, 191, 218, 199);
                    novo_record = 1;
                    record = score;
                    nome[0] = 'H';
                    nome[1] = 'I';
                    nome[2] = ' ';
                    nome[3] = 0;
                }
                setcolor(tiro_duplo * 2 + 1);
                outtextxy(190, 191, nome);
                sprintf(texto, "%07.0f", score);
                bar(100, 180, 180, 190);
                setcolor(0);
                outtextxy(100, 180, texto);
                bar(100, 191, 180, 199);
                sprintf(texto, "%07.0f", record);
                outtextxy(100, 191, texto);
            }

            delay(velocidade);
            inimigo_y += 1.0;
        } while (!(inimigo_y > 128) && abatido == 0);

        /* ---- inimigo chegou ao fim da tela */
        if (abatido == 0) {
            tiro_duplo = 0;
            vidas--;
            putimage(inimigo_x, 128, INIMIGO, XOR_PUT);
        }
    } while (vidas > 0 && abatidos < 50);

    /* ---- fim de jogo */
    gettextsettings(&ts);
    settextjustify(CENTER_TEXT, CENTER_TEXT);
    setcolor(2);
    settextstyle(TRIPLEX_FONT, HORIZ_DIR, 4);
    if (abatidos == 50)
        outtextxy(125, 75, "PARABENS !");
    else
        outtextxy(125, 75, "GAME OVER");
    settextjustify(ts.horiz, ts.vert);
    settextstyle(DEFAULT_FONT, HORIZ_DIR, 1);

    if (novo_record) {
        outtextxy(24, 136, "Entre seu nome :");
        printf("\x1b[18;20f");          /* posiciona o cursor (requer ANSI.SYS) */
        gets(digitado);
        for (novo_record = 0; novo_record < 3; novo_record++)
            nome[novo_record] = digitado[novo_record];
    }
    setcolor(1);
    centra("Aperte qualquer tecla p/ recomecar...", 150, SMALL_FONT, 3);
    espera_tecla();
    /* main termina aqui: o EXE nao recomeca nem chama closegraph() */
}

/* [EXE 0BB9] tela "Personagens e valores" */
personagens()
{
    centra("Personagens e valores :", 10, DEFAULT_FONT, 1);
    putimage(10, 40, NAVE, COPY_PUT);
    outtextxy(40, 40, "Sua Nave");
    putimage(10, 60, INIMIGO, COPY_PUT);
    outtextxy(40, 60, "O Inimigo: 100 pontos");
    putimage(10, 80, POWERUP, COPY_PUT);
    outtextxy(40, 85, "Power Up: 50 pontos + poder de fogo");
    putimage(10, 100, VIDAEXTRA, COPY_PUT);
    outtextxy(40, 105, "Vida Extra: Mais uma vida");
    putimage(10, 120, BONUS, COPY_PUT);
    outtextxy(40, 125, "Bonus: 1000 pontos");
    centra("Pressione qualquer tecla...", 160, SANS_SERIF_FONT, 1);
    espera_tecla();
    cleardevice();
}

/* [EXE 0CDA] escreve o texto centralizado na horizontal; devolve a largura */
int centra(char far *s, int y, int fonte, int tamanho)
{
    int largura, x;

    settextstyle(fonte, HORIZ_DIR, tamanho);
    largura = textwidth(s);
    x = (getmaxx() - largura) / 2;
    outtextxy(x, y, s);
    return largura;
}

/* [EXE 0D28] desenha os textos da abertura e guarda seus pixels */
captura_textos()
{
    int x, y;

    cleardevice();
    settextstyle(TRIPLEX_FONT, HORIZ_DIR, 3);
    outtextxy(40, 10, "ETE LAURO GOMES");
    for (x = 0; x < 220; x++)
        for (y = 0; y < 25; y++)
            img_ete[x][y] = getpixel(x + 40, y + 10);
    cleardevice();

    setcolor(2);
    settextstyle(GOTHIC_FONT, HORIZ_DIR, 8);
    outtextxy(20, 100, "30 anos");
    for (x = 0; x < 305; x++)
        for (y = 0; y < 65; y++) {
            img_30anos[x][y] = getpixel(x + 10, y + 120);
            putpixel(x + 10, y + 120, 3 - img_30anos[x][y]);
        }
    cleardevice();
}

/* [EXE 0E36] abertura animada */
abertura()
{
    int x, y;
    int k, h, a;

    cleardevice();

    /* a nave cruza a tela "desenhando" ETE LAURO GOMES com o laser */
    for (x = 0; x < 219; x++) {
        if (x > 0)
            putimage(x + 39, 40, NAVE, XOR_PUT);
        putimage(x + 40, 40, NAVE, XOR_PUT);
        setcolor(3);
        laser(x + 47, 35, 11, -1, 1);
        for (h = 25; h > 0; h--) {
            for (k = 0; k < 2; k++)
                for (y = 0; y < 2; y++)
                    putpixel(x + y + 47, h + 10, rand() % 4);
            for (y = 0; y < 2; y++)
                putpixel(x + y + 47, h + 10, img_ete[x][h]);
        }
    }
    putimage(258, 40, NAVE, XOR_PUT);

    /* nave e inimigo voltam juntos ate o meio */
    for (k = 258; k >= 152; k--) {
        if (k < 258) {
            putimage(k + 1, 40, NAVE, XOR_PUT);
            putimage(k + 1, 60, INIMIGO, XOR_PUT);
        }
        putimage(k, 40, NAVE, XOR_PUT);
        putimage(k, 60, INIMIGO, XOR_PUT);
    }
    laser(160, 58, 39, -1, 1);
    explosao(160, 48);
    putimage(152, 60, INIMIGO, XOR_PUT);

    /* o inimigo cruza a tela revelando "30 anos", com som */
    for (y = 0; y < 304; y++) {
        if (y > 0)
            putimage(y + 2, 100, INIMIGO, XOR_PUT);
        putimage(y + 3, 100, INIMIGO, XOR_PUT);
        for (x = 65; x >= 0; x--) {         /* x = 65 passa do fim da linha */
            for (k = 0; k < 5; k++) {
                putpixel(y + 10, x + 120, rand() % 3 + 1);
                sound(rand() % 500 + 300);
                delay(1);
                nosound();
            }
            putpixel(y + 10, x + 120, img_30anos[y][x]);
        }
    }
    putimage(306, 100, INIMIGO, XOR_PUT);
    setcolor(3);
    espera_tecla();

    /* fecha a tela como uma cortina */
    setcolor(0);
    line(0, 100, 319, 100);
    for (a = 0; a < 100; a++) {
        line(0, a, 319, a);
        line(0, 200 - a, 319, 200 - a);
    }

    setcolor(3);
    x = centra("Robson dos Santos Franca", 40, GOTHIC_FONT, 2);
    h = textheight("H");
    a = h + 42;
    centra("Ricardo S. Silva", a, GOTHIC_FONT, 2);
    centra("e Roger Alvarenga", a + h + 2, GOTHIC_FONT, 2);
    centra("APRESENTAM ...", 150, TRIPLEX_FONT, 3);
    espera_tecla();
    cleardevice();

    setcolor(2);
    centra("ATAC-C", 20, TRIPLEX_FONT, 5);
    x = textheight("H");
    line(10, x + 23, 300, x + 23);
    line(10, x + 26, 300, x + 26);
    settextstyle(DEFAULT_FONT, HORIZ_DIR, 1);
    h = textheight("H");
    setcolor(3);
    outtextxy(5, 80, "ATAC-C(c) Todos os direitos reservados...");
    outtextxy(5, h + 82, "... a turma 2o. O da area de PD e");
    outtextxy(5, h * 2 + 84, " a ETE LAURO GOMES pelos seus 30 anos");
    centra("Pressione uma tecla para seguir...", 150, DEFAULT_FONT, 1);
    espera_tecla();
    cleardevice();
}

/* [EXE 12FF] espera uma tecla; Ctrl-C encerra o jogo */
espera_tecla()
{
    int c;

    c = getch();
    if (!c)
        c = getch();
    if (c == 3) {
        closegraph();
        exit(0);
    }
}

/* [EXE 132B] moldura da area de jogo */
tela()
{
    cleardevice();
    setfillstyle(SOLID_FILL, 2);
    bar(0, 0, 319, 199);
    setfillstyle(SOLID_FILL, 0);
    bar(10, 10, 240, 160);
    setcolor(0);
    settextstyle(TRIPLEX_FONT, VERT_DIR, 2);
    outtextxy(270, 0, "ETE LAURO GOMES");
    settextstyle(GOTHIC_FONT, VERT_DIR, 2);
    outtextxy(290, 0, "30 anos");
    settextstyle(DEFAULT_FONT, HORIZ_DIR, 1);
    outtextxy(20, 180, "SCORE :");
    outtextxy(20, 191, "RECORD:");
}

/* [EXE 1415] altura ate onde o tiro do jogador sobe: o objeto mais alto */
int alvo()
{
    int y;

    y = inimigo_y;
    if (bonus_on && bonus_y < inimigo_y && bonus_y < power_y && bonus_y < vida_y)
        y = bonus_y;
    if (power_on && power_y < inimigo_y && power_y < bonus_y && power_y < vida_y)
        y = power_y;
    if (vida_on && vida_y < inimigo_y && vida_y < power_y && vida_y < bonus_y)
        y = vida_y;
    return y;
}

/* [EXE 153D] raio laser vertical de y_ini ate y_fim (passo -1 sobe, +1 desce).
   Devolve 1 se encontrou algum pixel aceso pelo caminho. */
int laser(int x, int y_ini, int y_fim, int passo, int som)
{
    int y;
    int acertou, k;

    acertou = 0;
    for (y = y_ini + 8; continua(passo, y, y_fim); y += passo) {
        for (k = 0; k < 2; k++) {
            if (tiro_duplo) {
                if (getpixel(nave_x + 3, y) || getpixel(nave_x + 12, y))
                    acertou = 1;
                putpixel(nave_x + 3, y, rand() % 4);
                putpixel(nave_x + 12, y, rand() % 4);
            }
            if (continua(-passo, y, y_ini)) {
                if (getpixel(x + k, y))
                    acertou = 1;
                putpixel(x + k, y, rand() % 4);
            }
            if (som) {
                sound(rand() % 500 + 300);
                delay(1);
                nosound();
            }
        }
    }

    /* apaga o raio (a variavel y e reaproveitada para guardar a cor) */
    y = getcolor();
    setcolor(0);
    line(x, y_ini, x, y_fim);
    line(x + 1, y_ini, x + 1, y_fim);
    if (tiro_duplo) {
        line(nave_x + 3, y_ini + 8, nave_x + 3, y_fim);
        line(nave_x + 12, y_ini + 8, nave_x + 12, y_fim);
    }
    setcolor(y);
    return acertou;
}

/* [EXE 16EF] condicao de parada do laser */
int continua(int passo, int y, int y_fim)
{
    if (passo < 0)
        return y >= y_fim ? 1 : 0;
    else
        return y <= y_fim ? 1 : 0;
}

/* [EXE 171C] explosao circular centrada em (x, y) */
explosao(int x, int y)
{
    int r, j;
    float x1, y1, x2, y2, ang;

    for (r = 0; r <= 8; r++)
        for (j = 0; j < 15; j++) {
            ang = j * 24 / 57.29577951308232;
            x1 = cos(ang) * r + x;
            y1 = sin(ang) * r + y;
            if (r > 2) {
                x2 = cos(ang) * (r - 2) + x;
                y2 = sin(ang) * (r - 2) + y;
                putpixel(x2, y2, 0);
            }
            putpixel(x1, y1, rand() % 4);
        }
    for (r = 6; r <= 8; r++)
        for (j = 0; j < 15; j++) {
            ang = j * 24 / 57.29577951308232;
            x1 = cos(ang) * r + x;
            y1 = sin(ang) * r + y;
            putpixel(x1, y1, 0);
        }

    /* BUG ORIGINAL: j guarda a cor atual, mas e reutilizada como contador;
       no fim, setcolor() recebe 16 e nao a cor salva. */
    j = getcolor();
    setcolor(0);
    setfillstyle(SOLID_FILL, 0);
    for (r = 0; r <= 8; r++) {
        for (j = 0; j < 16; j++) {
            setfillstyle(SOLID_FILL, rand() % 4);
            bar(x - r, y - r, x + r, y + r);
        }
        setfillstyle(SOLID_FILL, 0);
        bar(x - r, y - r, x + r, y + r);
    }
    setcolor(j);
    setfillstyle(SOLID_FILL, 2);
}

/* [EXE 1A34] dispara; devolve 1=inimigo 2=power up 3=bonus 4=vida extra 0=nada */
int tiro()
{
    int dist[4], dist2[4];
    int k, y;

    dist[0]  = abs((nave_x + 8) - (inimigo_x + 8.0));
    dist[1]  = abs((nave_x + 8) - (power_x + 8));
    dist[2]  = abs((nave_x + 8) - (bonus_x + 8));
    dist[3]  = abs((nave_x + 8) - (vida_x + 8));
    dist2[0] = abs((nave_x + 3) - (inimigo_x + 8.0));
    dist2[1] = abs((nave_x + 3) - (power_x + 8));
    dist2[2] = abs((nave_x + 3) - (bonus_x + 8));
    dist2[3] = abs((nave_x + 3) - (vida_x + 8));

    y = alvo();
    if (laser(nave_x + 7, 144, y, -1, 1))
        for (k = 0; k < 4; k++) {
            if (dist[k] <= 8)
                return k + 1;
            if (tiro_duplo && dist2[k] <= 8)
                return k + 1;
        }
    return 0;
}

/* [EXE 1B84] tela de instrucoes */
instrucoes()
{
    cleardevice();
    gettextsettings(&ts);
    setcolor(1);
    settextjustify(CENTER_TEXT, BOTTOM_TEXT);
    settextstyle(DEFAULT_FONT, HORIZ_DIR, 1);
    outtextxy(160, 10, "Instrucoes");
    settextjustify(LEFT_TEXT, BOTTOM_TEXT);
    outtextxy(2,  20, "Seu objetivo e' destruir as naves");
    outtextxy(2,  28, "inimigas que sobrevoam sobre voce.");
    outtextxy(2,  36, ".Para isso voce dispoe de um canhao");
    outtextxy(2,  44, " de longo alcance. Aperte <ALT> p/ ");
    outtextxy(2,  52, "atirar. Utilize tambem as teclas");
    outtextxy(2,  60, "SHIFT para se mover.Se destruir o");
    outtextxy(2,  68, "(P) obtera mais dois tiros extras.");
    outtextxy(2,  76, "Ha', entretanto, um porem... se 5 ");
    outtextxy(2,  84, "naves descerem para o fim da tela...");
    outtextxy(2,  92, "GAME OVER!! Tem um indicador abaixo ");
    outtextxy(2, 100, "que indica as naves que desceram,so");
    outtextxy(2, 108, "que ao contrario... Assim se tem 2 ");
    outtextxy(2, 116, "naves significa que 3 ja desceram...");
    outtextxy(2, 124, "De vez em quando esse simbolo cai na");
    outtextxy(2, 132, "tela. Se destrui-lo, voce \"ganha\" 3 vi-");
    outtextxy(2, 140, "das extras. Tem tambem um (B) que da ");
    outtextxy(2, 148, "1000 pontos se voce destrui-lo");
    outtextxy(42, 156, "B O A   S O R T E   ! ! !");
    settextjustify(CENTER_TEXT, BOTTOM_TEXT);
    outtextxy(160, 170, "Pressione qualquer tecla para comecar...");
    espera_tecla();
    settextjustify(ts.horiz, ts.vert);
}

/* [EXE 1D96] escolha da velocidade (e em seguida da dificuldade) */
velocidade_jogo()
{
    int c;

    cleardevice();
    centra("Selecione a velocidade", 20, TRIPLEX_FONT, 1);
    outtextxy(15, 40, "1. Lento");
    outtextxy(15, 60, "2. Medio");
    outtextxy(15, 80, "3. Rapido");
    c = getch();
    if (c >= '1' && c <= '3')
        velocidade = tempos[c - '1'];
    else
        velocidade = 30;
    centra("Pressione qualquer tecla", 140, TRIPLEX_FONT, 1);
    espera_tecla();
    escolhe_dificuldade();
}

/* [EXE 1E41] escolha da dificuldade */
escolhe_dificuldade()
{
    int c;

    cleardevice();
    centra("Escolha a dificuldade", 20, GOTHIC_FONT, 4);
    outtextxy(20, 60, "1. Facil");
    outtextxy(20, 100, "2. Dificil");
    c = getch();
    if (c == '1' || c == '2')
        dificuldade = c - '1';
    else
        dificuldade = 0;
    centra("Pressione qualquer tecla", 140, TRIPLEX_FONT, 1);
}
