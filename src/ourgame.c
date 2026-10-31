/*
 * ATAC-C  (c) 1994
 * Robson dos Santos Franca, Ricardo S. Silva e Roger Alvarenga
 * ETE Lauro Gomes - 30 anos - turma 2o. O, area de PD
 *
 * Codigo-fonte RECONSTRUIDO a partir de OURGAME.EXE (12/10/1994).
 * Compilador original: Turbo C 2.0, modelo MEDIUM (codigo far, dados near),
 * graficos BGI em CGA 320x200, 4 cores.
 *
 * Os nomes de funcoes e variaveis vem da engenharia reversa feita por
 * Robson com o IDA Pro Free (os que faltavam foram dados nesta
 * reconstrucao); a logica, as constantes, os textos e a ordem das chamadas
 * seguem o binario.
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

/* ---- desenhos: ATAC-C.BMP sao 5 blocos de getimage() de 16x16 (70 bytes),
        lidos em buffer[]; cada constante e o deslocamento de um desenho */
#define SHIP     0
#define ENEMY    70
#define POWERUP  140
#define ONEUP    210
#define BONUS    280

#define DEG_TO_RAD 57.29577951308232  /* 180/pi: graus / DEG_TO_RAD = radianos */

/* ---- variaveis globais inicializadas */
int   velos[3] = { 60, 30, 10 };      /* delay por velocidade: lento/medio/rapido */
float record   = 5000;                /* recorde inicial */
char  r_name[4] = "ROB";              /* iniciais do recordista */

/* ---- variaveis globais (na ordem em que aparecem na memoria do EXE) */
int   shot_result;                    /* o que o tiro acertou (0..4) */
char  subtitulo[305 * 65];            /* pixels do texto "30 anos" */
int   g1, g2;                         /* driver e modo grafico */
char  keys;                           /* estado de SHIFT/ALT lido da BIOS */
int   ship_x;
int   difficulty;                     /* 0 = facil, 1 = dificil */
int   laser_hit;                      /* tiro do inimigo acertou algo */
int   lives;                          /* naves que ainda podem descer (max 5) */
int   bonus_x;     float bonus_y;
int   hit_ship;                       /* so e zerada; nunca e lida */
int   hit_enemy;                      /* inimigo da vez foi destruido */
char  sscore[12];                     /* score e record formatados */
int   dr_oneup;                       /* item "vida extra" caindo */
int   i;
char  letra[40];                      /* nome digitado no recorde */
int   enemy_count;                    /* inimigos destruidos (50 = vitoria) */
int   dr_bonus;
int   score_changed;                  /* score mudou nesta volta do laco */
float unused_f;                       /* recebe 10.0 a cada onda; nunca e lida */
int   br_record;                      /* bateu o recorde; tambem usada como contador */
int   velocity;                       /* delay do laco principal, em ms */
int   enemy_center;                   /* coluna em torno da qual o inimigo oscila */
float enemy_y;
int   powered_up;                     /* tiro duplo, ganho com o (P) */
int   unused_i;                       /* so e zerada; nunca e lida */
int   pup_x;       float pup_y;
int   dr_powerup;
int   saved_power;
float enemy_x;
int   e_y;                            /* enemy_y como inteiro */
int   oneup_x;     float oneup_y;
struct textsettingstype tset;
char  titulo[220 * 25];               /* pixels do texto "ETE LAURO GOMES" */
float score;
int   handle;
char  buffer[350];

/* ---- prototipos */
int intro(void);
int outro(void);
int instructions(void);
int speed(void);
int level(void);
int story(void);
int hud(void);
int wait_key(void);
int puttextcentered(char far *texto, int y, int fonte, int tamanho);
int check_collision(void);
int draw_laser(int x, int y_ini, int y_fim, int passo, int som);
int comp_cond(int passo, int y, int y_fim);
int circ_explosion(int x, int y);
int shoot(void);

/* [EXE 0006] */
main()
{
    printf("\n Aguarge o carregamento dos desenhos...");
    /* Abre em modo TEXTO (padrao do Turbo C). O byte 91 do arquivo vale 1Ah
       (Ctrl-Z), e em modo texto read() devolve 91; mas a leitura do DOS ja
       pos os 350 bytes no buffer, e o valor devolvido nao e usado: os
       desenhos ficam completos (confirmado rodando o EXE no DOSBox). */
    handle = open("ATAC-C.BMP", O_RDONLY);
    read(handle, buffer, 350);
    close(handle);
    printf("\n Carregamento concluido");
    printf("\n Aperte qualquer tecla para iniciar");
    wait_key();

    g1 = CGA;
    g2 = CGAC0;
    initgraph(&g1, &g2, "");
    intro();
    outro();
    instructions();
    speed();
    story();
    hud();

    powered_up = score = hit_ship = enemy_count = dr_powerup = dr_bonus = dr_oneup = 0;
    ship_x = 152;
    putimage(ship_x, 144, &buffer[SHIP], XOR_PUT);
    lives = 5;
    setfillstyle(SOLID_FILL, 2);
    br_record = 0;

    do {
        /* ---- novo inimigo (e talvez um item) */
        srand(time(NULL));
        enemy_center = rand() % 214 + 10;
        unused_i = hit_enemy = 0;
        unused_f = 10;

        if (rand() % 1000 < 100 / (difficulty + 1) && !dr_powerup && !dr_bonus && !dr_oneup) {
            dr_oneup = 1;
            oneup_y = 14;
            do oneup_x = rand() % 214 + 10; while (oneup_x == enemy_center);
        }
        if (rand() % 1000 < 200 / (difficulty + 1) && !dr_powerup && !dr_bonus && !dr_oneup) {
            dr_powerup = 1;
            pup_y = 14;
            do pup_x = rand() % 214 + 10; while (pup_x == enemy_center);
        }
        if (rand() % 1000 < 200 / (difficulty + 1) && !dr_powerup && !dr_bonus && !dr_oneup) {
            dr_bonus = 1;
            bonus_y = 14;
            do bonus_x = rand() % 214 + 10; while (bonus_x == enemy_center);
        }
        /* no EXE o teste fica no fim do laco e a primeira volta salta direto
           para ele: e um for, nao um do-while */
        for (enemy_y = 10; enemy_y <= 128 && hit_enemy == 0; enemy_y += 1.0) {
            /* ---- inimigo desce oscilando */
            e_y = enemy_y;
            if (e_y > 10)
                putimage(enemy_x, e_y - 1, &buffer[ENEMY], XOR_PUT);
            enemy_x = cos(enemy_y * 4.0 / DEG_TO_RAD) * 20.0 + enemy_center;
            if (enemy_x < 11)  enemy_x = 11;
            if (enemy_x > 224) enemy_x = 224;
            putimage(enemy_x, e_y, &buffer[ENEMY], XOR_PUT);

            /* ---- no modo dificil o inimigo atira */
            if (difficulty != 0 && rand() % 1000 < 50 && e_y <= 112) {
                saved_power = powered_up;
                powered_up = 0;
                /* e_y + 16: no EXE e "add ax, 10h" */
                laser_hit = draw_laser(enemy_x + 7.0, e_y + 16, 150, 1, 1);
                powered_up = saved_power;
                if (laser_hit && abs(ship_x - enemy_x) < 8) {
                    circ_explosion(ship_x + 8, 152);
                    lives--;
                    ship_x = 152;
                    if (lives != 0)
                        putimage(ship_x, 144, &buffer[SHIP], XOR_PUT);
                }
            }

            /* ---- itens caindo */
            if (dr_oneup == 1 && oneup_y < 128) {
                if (oneup_y > 14)
                    putimage(oneup_x, oneup_y, &buffer[ONEUP], XOR_PUT);
                oneup_y += 1.0;
                putimage(oneup_x, oneup_y, &buffer[ONEUP], XOR_PUT);
            }
            if (dr_oneup == 1 && oneup_y >= 128) {
                dr_oneup = 0;
                putimage(oneup_x, oneup_y, &buffer[ONEUP], XOR_PUT);
                oneup_y = 14;
            }
            if (dr_powerup == 1 && pup_y < 128) {
                if (pup_y > 14)
                    putimage(pup_x, pup_y, &buffer[POWERUP], XOR_PUT);
                pup_y += 1.0;
                putimage(pup_x, pup_y, &buffer[POWERUP], XOR_PUT);
            }
            if (dr_powerup == 1 && pup_y >= 128) {
                dr_powerup = 0;
                putimage(pup_x, pup_y, &buffer[POWERUP], XOR_PUT);
                pup_y = 14;
            }
            if (dr_bonus == 1 && bonus_y < 128) {
                if (bonus_y > 14)
                    putimage(bonus_x, bonus_y, &buffer[BONUS], XOR_PUT);
                bonus_y += 1.0;
                putimage(bonus_x, bonus_y, &buffer[BONUS], XOR_PUT);
            }
            if (dr_bonus == 1 && bonus_y >= 128) {
                dr_bonus = 0;
                putimage(bonus_x, bonus_y, &buffer[BONUS], XOR_PUT);
                bonus_y = 14;
            }

            /* ---- teclado: estado de SHIFT/ALT direto da BIOS (0040:0017) */
            keys = peekb(0x40, 0x17) & 0x0F;
            switch (keys) {
            case 2:                                 /* SHIFT esquerdo */
                if (ship_x > 10) {
                    putimage(ship_x, 144, &buffer[SHIP], XOR_PUT);
                    ship_x--;
                    putimage(ship_x, 144, &buffer[SHIP], XOR_PUT);
                }
                break;
            case 1:                                 /* SHIFT direito */
                if (ship_x < 224) {
                    putimage(ship_x, 144, &buffer[SHIP], XOR_PUT);
                    ship_x++;
                    putimage(ship_x, 144, &buffer[SHIP], XOR_PUT);
                }
                break;
            }

            score_changed = 0;
            if (keys & 8) {                       /* ALT: atira */
                shot_result = shoot();
                switch (shot_result) {
                case 1:                             /* inimigo */
                    score_changed = 1;
                    circ_explosion(enemy_x + 8.0, e_y + 8);
                    score += 100.0;
                    enemy_count++;
                    hit_enemy = 1;
                    break;
                case 2:                             /* power up */
                    if (dr_powerup == 1) {
                        score_changed = 1;
                        circ_explosion(pup_x + 8, pup_y + 8.0);
                        score += 50.0;
                        powered_up = 1;
                        dr_powerup = 0;
                    }
                    break;
                case 3:                             /* bonus */
                    if (dr_bonus == 1) {
                        score_changed = 1;
                        circ_explosion(bonus_x + 8, bonus_y + 8.0);
                        dr_bonus = 0;
                        score += 1000.0;
                    }
                    break;
                case 4:                             /* vida extra */
                    if (dr_oneup == 1) {
                        score_changed = 1;
                        circ_explosion(oneup_x + 8, oneup_y + 8.0);
                        dr_oneup = 0;
                        score += 500.0;
                        lives += 3;
                    }
                    break;
                }
            }

            /* ---- indicador de vidas */
            if (lives > 5) lives = 5;          /* existe no EXE */
            bar(170, 162, 260, 178);
            for (i = 0; i < lives; i++)
                putimage(i * 16 + 170, 162, &buffer[ONEUP], OR_PUT);

            /* ---- placar */
            if (score_changed) {
                if (score > record) {
                    bar(190, 191, 218, 199);
                    br_record = 1;
                    record = score;
                    r_name[0] = 'H';
                    r_name[1] = 'I';
                    r_name[2] = ' ';
                    r_name[3] = 0;
                }
                setcolor(powered_up * 2 + 1);
                outtextxy(190, 191, r_name);
                sprintf(sscore, "%07.0f", score);
                bar(100, 180, 180, 190);
                setcolor(0);
                outtextxy(100, 180, sscore);
                bar(100, 191, 180, 199);
                sprintf(sscore, "%07.0f", record);
                outtextxy(100, 191, sscore);
            }

            delay(velocity);
        }

        /* ---- inimigo chegou ao fim da tela */
        if (hit_enemy == 0) {
            powered_up = 0;
            lives--;
            putimage(enemy_x, 128, &buffer[ENEMY], XOR_PUT);
        }
    } while (lives > 0 && enemy_count < 50);

    /* ---- fim de jogo */
    gettextsettings(&tset);
    settextjustify(CENTER_TEXT, CENTER_TEXT);
    setcolor(2);
    settextstyle(TRIPLEX_FONT, HORIZ_DIR, 4);
    if (enemy_count == 50)
        outtextxy(125, 75, "PARABENS !");
    else
        outtextxy(125, 75, "GAME OVER");
    settextjustify(tset.horiz, tset.vert);
    settextstyle(DEFAULT_FONT, HORIZ_DIR, 1);

    if (br_record) {
        outtextxy(24, 136, "Entre seu nome :");
        printf("\x1b[18;20f");          /* posiciona o cursor (requer ANSI.SYS) */
        gets(letra);
        for (br_record = 0; br_record < 3; br_record++)
            r_name[br_record] = letra[br_record];
    }
    setcolor(1);
    puttextcentered("Aperte qualquer tecla p/ recomecar...", 150, SMALL_FONT, 3);
    wait_key();
    /* main termina aqui: o EXE nao recomeca nem chama closegraph() */
}

/* [EXE 0BB9] tela "Personagens e valores" */
instructions()
{
    puttextcentered("Personagens e valores :", 10, DEFAULT_FONT, 1);
    putimage(10, 40, &buffer[SHIP], COPY_PUT);
    outtextxy(40, 40, "Sua Nave");
    putimage(10, 60, &buffer[ENEMY], COPY_PUT);
    outtextxy(40, 60, "O Inimigo: 100 pontos");
    putimage(10, 80, &buffer[POWERUP], COPY_PUT);
    outtextxy(40, 85, "Power Up: 50 pontos + poder de fogo");
    putimage(10, 100, &buffer[ONEUP], COPY_PUT);
    outtextxy(40, 105, "Vida Extra: Mais uma vida");
    putimage(10, 120, &buffer[BONUS], COPY_PUT);
    outtextxy(40, 125, "Bonus: 1000 pontos");
    puttextcentered("Pressione qualquer tecla...", 160, SANS_SERIF_FONT, 1);
    wait_key();
    cleardevice();
}

/* [EXE 0CDA] escreve o texto centralizado na horizontal; devolve a largura */
int puttextcentered(char far *s, int y, int fonte, int tamanho)
{
    int largura, x;

    settextstyle(fonte, HORIZ_DIR, tamanho);
    largura = textwidth(s);
    x = (getmaxx() - largura) / 2;
    outtextxy(x, y, s);
    return largura;
}

/* [EXE 0D28] desenha os textos da abertura e guarda seus pixels */
intro()
{
    int x, y;

    cleardevice();
    settextstyle(TRIPLEX_FONT, HORIZ_DIR, 3);
    outtextxy(40, 10, "ETE LAURO GOMES");
    for (x = 0; x < 220; x++)
        for (y = 0; y < 25; y++)
            titulo[x * 25 + y] = getpixel(x + 40, y + 10);
    cleardevice();

    setcolor(2);
    settextstyle(GOTHIC_FONT, HORIZ_DIR, 8);
    outtextxy(20, 100, "30 anos");
    for (x = 0; x < 305; x++)
        for (y = 0; y < 65; y++) {
            subtitulo[x * 65 + y] = getpixel(x + 10, y + 120);
            putpixel(x + 10, y + 120, 3 - subtitulo[x * 65 + y]);
        }
    cleardevice();
}

/* [EXE 0E36] abertura animada */
outro()
{
    int x, y;
    int k, h, a;

    cleardevice();

    /* a nave cruza a tela "desenhando" ETE LAURO GOMES com o laser */
    for (x = 0; x < 219; x++) {
        if (x > 0)
            putimage(x + 39, 40, &buffer[SHIP], XOR_PUT);
        putimage(x + 40, 40, &buffer[SHIP], XOR_PUT);
        setcolor(3);
        draw_laser(x + 47, 35, 11, -1, 1);
        for (h = 25; h > 0; h--) {
            for (k = 0; k < 2; k++)
                for (y = 0; y < 2; y++)
                    putpixel(x + y + 47, h + 10, rand() % 4);
            for (y = 0; y < 2; y++)
                putpixel(x + y + 47, h + 10, titulo[x * 25 + h]);
        }
    }
    putimage(258, 40, &buffer[SHIP], XOR_PUT);

    /* nave e inimigo voltam juntos ate o meio */
    for (k = 258; k >= 152; k--) {
        if (k < 258) {
            putimage(k + 1, 40, &buffer[SHIP], XOR_PUT);
            putimage(k + 1, 60, &buffer[ENEMY], XOR_PUT);
        }
        putimage(k, 40, &buffer[SHIP], XOR_PUT);
        putimage(k, 60, &buffer[ENEMY], XOR_PUT);
    }
    draw_laser(160, 58, 39, -1, 1);
    circ_explosion(160, 48);
    putimage(152, 60, &buffer[ENEMY], XOR_PUT);

    /* o inimigo cruza a tela revelando "30 anos", com som */
    for (y = 0; y < 304; y++) {
        if (y > 0)
            putimage(y + 2, 100, &buffer[ENEMY], XOR_PUT);
        putimage(y + 3, 100, &buffer[ENEMY], XOR_PUT);
        for (x = 65; x >= 0; x--) {         /* x = 65 passa do fim da linha */
            for (k = 0; k < 5; k++) {
                putpixel(y + 10, x + 120, rand() % 3 + 1);
                sound(rand() % 500 + 300);
                delay(1);
                nosound();
            }
            putpixel(y + 10, x + 120, subtitulo[y * 65 + x]);
        }
    }
    putimage(306, 100, &buffer[ENEMY], XOR_PUT);
    setcolor(3);
    wait_key();

    /* fecha a tela como uma cortina */
    setcolor(0);
    line(0, 100, 319, 100);
    for (a = 0; a < 100; a++) {
        line(0, a, 319, a);
        line(0, 200 - a, 319, 200 - a);
    }

    setcolor(3);
    x = puttextcentered("Robson dos Santos Franca", 40, GOTHIC_FONT, 2);
    h = textheight("H");
    a = h + 42;
    puttextcentered("Ricardo S. Silva", a, GOTHIC_FONT, 2);
    puttextcentered("e Roger Alvarenga", a + h + 2, GOTHIC_FONT, 2);
    puttextcentered("APRESENTAM ...", 150, TRIPLEX_FONT, 3);
    wait_key();
    cleardevice();

    setcolor(2);
    puttextcentered("ATAC-C", 20, TRIPLEX_FONT, 5);
    x = textheight("H");
    line(10, x + 23, 300, x + 23);
    line(10, x + 26, 300, x + 26);
    settextstyle(DEFAULT_FONT, HORIZ_DIR, 1);
    h = textheight("H");
    setcolor(3);
    outtextxy(5, 80, "ATAC-C(c) Todos os direitos reservados...");
    outtextxy(5, h + 82, "... a turma 2o. O da area de PD e");
    outtextxy(5, h * 2 + 84, " a ETE LAURO GOMES pelos seus 30 anos");
    puttextcentered("Pressione uma tecla para seguir...", 150, DEFAULT_FONT, 1);
    wait_key();
    cleardevice();
}

/* [EXE 12FF] espera uma tecla; Ctrl-C encerra o jogo */
wait_key()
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
hud()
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
int check_collision()
{
    int y;

    y = enemy_y;
    if (dr_bonus && bonus_y < enemy_y && bonus_y < pup_y && bonus_y < oneup_y)
        y = bonus_y;
    if (dr_powerup && pup_y < enemy_y && pup_y < bonus_y && pup_y < oneup_y)
        y = pup_y;
    if (dr_oneup && oneup_y < enemy_y && oneup_y < pup_y && oneup_y < bonus_y)
        y = oneup_y;
    return y;
}

/* [EXE 153D] raio laser vertical de y_ini ate y_fim (passo -1 sobe, +1 desce).
   Devolve 1 se encontrou algum pixel aceso pelo caminho. */
int draw_laser(int x, int y_ini, int y_fim, int passo, int som)
{
    int y;
    int acertou, k;

    acertou = 0;
    for (y = y_ini + 8; comp_cond(passo, y, y_fim); y += passo) {
        for (k = 0; k < 2; k++) {
            if (powered_up) {
                if (getpixel(ship_x + 3, y) || getpixel(ship_x + 12, y))
                    acertou = 1;
                putpixel(ship_x + 3, y, rand() % 4);
                putpixel(ship_x + 12, y, rand() % 4);
            }
            if (comp_cond(-passo, y, y_ini)) {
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
    if (powered_up) {
        line(ship_x + 3, y_ini + 8, ship_x + 3, y_fim);
        line(ship_x + 12, y_ini + 8, ship_x + 12, y_fim);
    }
    setcolor(y);
    return acertou;
}

/* [EXE 16EF] condicao de parada do laser */
int comp_cond(int passo, int y, int y_fim)
{
    if (passo < 0)
        return y >= y_fim ? 1 : 0;
    else
        return y <= y_fim ? 1 : 0;
}

/* [EXE 171C] explosao circular centrada em (x, y) */
circ_explosion(int x, int y)
{
    int r, j;
    float x1, y1, x2, y2, ang;

    for (r = 0; r <= 8; r++)
        for (j = 0; j < 15; j++) {
            ang = j * 24 / DEG_TO_RAD;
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
            ang = j * 24 / DEG_TO_RAD;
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
int shoot()
{
    int dist[4], dist2[4];
    int k, y;

    dist[0]  = abs((ship_x + 8) - (enemy_x + 8.0));
    dist[1]  = abs((ship_x + 8) - (pup_x + 8));
    dist[2]  = abs((ship_x + 8) - (bonus_x + 8));
    dist[3]  = abs((ship_x + 8) - (oneup_x + 8));
    dist2[0] = abs((ship_x + 3) - (enemy_x + 8.0));
    dist2[1] = abs((ship_x + 3) - (pup_x + 8));
    dist2[2] = abs((ship_x + 3) - (bonus_x + 8));
    dist2[3] = abs((ship_x + 3) - (oneup_x + 8));

    y = check_collision();
    if (draw_laser(ship_x + 7, 144, y, -1, 1))
        for (k = 0; k < 4; k++) {
            if (dist[k] <= 8)
                return k + 1;
            if (powered_up && dist2[k] <= 8)
                return k + 1;
        }
    return 0;
}

/* [EXE 1B84] tela de instrucoes */
story()
{
    cleardevice();
    gettextsettings(&tset);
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
    wait_key();
    settextjustify(tset.horiz, tset.vert);
}

/* [EXE 1D96] escolha da velocidade (e em seguida da dificuldade) */
speed()
{
    int c;

    cleardevice();
    puttextcentered("Selecione a velocidade", 20, TRIPLEX_FONT, 1);
    outtextxy(15, 40, "1. Lento");
    outtextxy(15, 60, "2. Medio");
    outtextxy(15, 80, "3. Rapido");
    c = getch();
    if (c >= '1' && c <= '3')
        velocity = velos[c - '1'];
    else
        velocity = 30;
    puttextcentered("Pressione qualquer tecla", 140, TRIPLEX_FONT, 1);
    wait_key();
    level();
}

/* [EXE 1E41] escolha da dificuldade */
level()
{
    int c;

    cleardevice();
    puttextcentered("Escolha a dificuldade", 20, GOTHIC_FONT, 4);
    outtextxy(20, 60, "1. Facil");
    outtextxy(20, 100, "2. Dificil");
    c = getch();
    if (c == '1' || c == '2')
        difficulty = c - '1';
    else
        difficulty = 0;
    puttextcentered("Pressione qualquer tecla", 140, TRIPLEX_FONT, 1);
}
