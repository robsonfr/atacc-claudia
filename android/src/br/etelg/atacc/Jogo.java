package br.etelg.atacc;

/**
 * O ATAC-C, traduzido para Java a partir de src/ourgame.c (o codigo
 * reconstruido do OURGAME.EXE) quase linha a linha. Os nomes seguem a
 * engenharia reversa feita pelo Robson; as variaveis float continuam
 * float, como no original.
 *
 * Diferencas em relacao ao DOS:
 *  - depois de "Aperte qualquer tecla p/ recomecar..." o jogo volta a
 *    escolha da velocidade (como a opcao -l da versao do Robson), em vez de
 *    sair para o DOS;
 *  - na abertura, tocar na tela acelera a animacao (no PC levava mais de
 *    um minuto e nao dava para pular).
 */
public final class Jogo implements Runnable {
    // deslocamentos dos desenhos em buffer[] (ATAC-C.BMP)
    static final int SHIP = 0, ENEMY = 70, POWERUP = 140, ONEUP = 210, BONUS = 280;
    static final double DEG_TO_RAD = 57.29577951308232;

    private final Bgi g;
    private final Pc pc;
    private final byte[] buffer;

    // variaveis globais inicializadas
    static final int[] velos = {60, 30, 10};
    float record = 5000;
    char[] r_name = {'R', 'O', 'B'};

    int shot_result;
    byte[] subtitulo = new byte[305 * 65];
    int ship_x;
    int difficulty;
    int laser_hit;
    int lives;
    int bonus_x;
    float bonus_y;
    int hit_ship;
    int hit_enemy;
    int dr_oneup;
    int enemy_count;
    int dr_bonus;
    int score_changed;
    float unused_f;
    int br_record;
    int velocity;
    int enemy_center;
    float enemy_y;
    int powered_up;
    int unused_i;
    int pup_x;
    float pup_y;
    int dr_powerup;
    int saved_power;
    float enemy_x;
    int e_y;
    int oneup_x;
    float oneup_y;
    int[] tset;
    byte[] titulo = new byte[220 * 25];
    float score;

    public Jogo(Bgi g, Pc pc, byte[] desenhos) {
        this.g = g;
        this.pc = pc;
        this.buffer = desenhos;
    }

    // ---------------------------------------------------------------- C

    /** rand() e srand() do Turbo C 2.0 */
    private long semente = 1;

    void srand(long s) {
        semente = s & 0xFFFFFFFFL;
    }

    int rand() {
        semente = (semente * 0x015A4E35L + 1) & 0xFFFFFFFFL;
        return (int) (semente >> 16) & 0x7FFF;
    }

    private static String fmt07(float v) {
        String s = String.valueOf(Math.round(v));
        while (s.length() < 7) s = "0" + s;
        return s;
    }

    private String nome() {
        int n = 0;
        while (n < 3 && r_name[n] != 0) n++;
        return new String(r_name, 0, n);
    }

    private void putimage(float x, float y, int desenho, int op) {
        g.putimage((int) x, (int) y, buffer, desenho, op);
    }

    // ---------------------------------------------------------------- main

    @Override
    public void run() {
        g.printf("\n Aguarge o carregamento dos desenhos...");
        g.printf("\n Carregamento concluido");
        g.printf("\n Aperte qualquer tecla para iniciar");
        wait_key();

        g.initgraph();
        pc.podeAcelerar(true);
        intro();
        outro();
        pc.podeAcelerar(false);
        instructions();
        for (;;) {
            g.setcolor(3);          // no recomeco a cor ainda e a do "Aperte qualquer tecla"
            speed();
            story();
            hud();
            partida();
        }
    }

    private void partida() {
        powered_up = (int) (score = hit_ship = enemy_count = dr_powerup = dr_bonus = dr_oneup = 0);
        ship_x = 152;
        putimage(ship_x, 144, SHIP, Bgi.XOR_PUT);
        lives = 5;
        g.setfillstyle(Bgi.SOLID_FILL, 2);
        br_record = 0;

        do {
            // ---- novo inimigo (e talvez um item)
            srand(pc.time());
            enemy_center = rand() % 214 + 10;
            unused_i = hit_enemy = 0;
            unused_f = 10;

            if (rand() % 1000 < 100 / (difficulty + 1) && dr_powerup == 0 && dr_bonus == 0 && dr_oneup == 0) {
                dr_oneup = 1;
                oneup_y = 14;
                do oneup_x = rand() % 214 + 10; while (oneup_x == enemy_center);
            }
            if (rand() % 1000 < 200 / (difficulty + 1) && dr_powerup == 0 && dr_bonus == 0 && dr_oneup == 0) {
                dr_powerup = 1;
                pup_y = 14;
                do pup_x = rand() % 214 + 10; while (pup_x == enemy_center);
            }
            if (rand() % 1000 < 200 / (difficulty + 1) && dr_powerup == 0 && dr_bonus == 0 && dr_oneup == 0) {
                dr_bonus = 1;
                bonus_y = 14;
                do bonus_x = rand() % 214 + 10; while (bonus_x == enemy_center);
            }

            for (enemy_y = 10; enemy_y <= 128 && hit_enemy == 0; enemy_y += 1.0f) {
                // ---- inimigo desce oscilando
                e_y = (int) enemy_y;
                if (e_y > 10)
                    putimage(enemy_x, e_y - 1, ENEMY, Bgi.XOR_PUT);
                enemy_x = (float) (Math.cos(enemy_y * 4.0 / DEG_TO_RAD) * 20.0 + enemy_center);
                if (enemy_x < 11) enemy_x = 11;
                if (enemy_x > 224) enemy_x = 224;
                putimage(enemy_x, e_y, ENEMY, Bgi.XOR_PUT);

                // ---- no modo dificil o inimigo atira
                if (difficulty != 0 && rand() % 1000 < 50 && e_y <= 112) {
                    saved_power = powered_up;
                    powered_up = 0;
                    laser_hit = draw_laser((int) (enemy_x + 7.0), e_y + 16, 150, 1, 1);
                    powered_up = saved_power;
                    if (laser_hit != 0 && Math.abs((int) (ship_x - enemy_x)) < 8) {
                        circ_explosion(ship_x + 8, 152);
                        lives--;
                        ship_x = 152;
                        if (lives != 0)
                            putimage(ship_x, 144, SHIP, Bgi.XOR_PUT);
                    }
                }

                // ---- itens caindo
                if (dr_oneup == 1 && oneup_y < 128) {
                    if (oneup_y > 14)
                        putimage(oneup_x, oneup_y, ONEUP, Bgi.XOR_PUT);
                    oneup_y += 1.0f;
                    putimage(oneup_x, oneup_y, ONEUP, Bgi.XOR_PUT);
                }
                if (dr_oneup == 1 && oneup_y >= 128) {
                    dr_oneup = 0;
                    putimage(oneup_x, oneup_y, ONEUP, Bgi.XOR_PUT);
                    oneup_y = 14;
                }
                if (dr_powerup == 1 && pup_y < 128) {
                    if (pup_y > 14)
                        putimage(pup_x, pup_y, POWERUP, Bgi.XOR_PUT);
                    pup_y += 1.0f;
                    putimage(pup_x, pup_y, POWERUP, Bgi.XOR_PUT);
                }
                if (dr_powerup == 1 && pup_y >= 128) {
                    dr_powerup = 0;
                    putimage(pup_x, pup_y, POWERUP, Bgi.XOR_PUT);
                    pup_y = 14;
                }
                if (dr_bonus == 1 && bonus_y < 128) {
                    if (bonus_y > 14)
                        putimage(bonus_x, bonus_y, BONUS, Bgi.XOR_PUT);
                    bonus_y += 1.0f;
                    putimage(bonus_x, bonus_y, BONUS, Bgi.XOR_PUT);
                }
                if (dr_bonus == 1 && bonus_y >= 128) {
                    dr_bonus = 0;
                    putimage(bonus_x, bonus_y, BONUS, Bgi.XOR_PUT);
                    bonus_y = 14;
                }

                // ---- teclado: estado de SHIFT/ALT
                int keys = pc.estadoTeclado() & 0x0F;
                switch (keys) {
                    case 2:                                     // SHIFT esquerdo
                        if (ship_x > 10) {
                            putimage(ship_x, 144, SHIP, Bgi.XOR_PUT);
                            ship_x--;
                            putimage(ship_x, 144, SHIP, Bgi.XOR_PUT);
                        }
                        break;
                    case 1:                                     // SHIFT direito
                        if (ship_x < 224) {
                            putimage(ship_x, 144, SHIP, Bgi.XOR_PUT);
                            ship_x++;
                            putimage(ship_x, 144, SHIP, Bgi.XOR_PUT);
                        }
                        break;
                }

                score_changed = 0;
                if ((keys & 8) != 0) {                          // ALT: atira
                    shot_result = shoot();
                    switch (shot_result) {
                        case 1:                                 // inimigo
                            score_changed = 1;
                            circ_explosion((int) (enemy_x + 8.0), e_y + 8);
                            score += 100.0f;
                            enemy_count++;
                            hit_enemy = 1;
                            break;
                        case 2:                                 // power up
                            if (dr_powerup == 1) {
                                score_changed = 1;
                                circ_explosion(pup_x + 8, (int) (pup_y + 8.0));
                                score += 50.0f;
                                powered_up = 1;
                                dr_powerup = 0;
                            }
                            break;
                        case 3:                                 // bonus
                            if (dr_bonus == 1) {
                                score_changed = 1;
                                circ_explosion(bonus_x + 8, (int) (bonus_y + 8.0));
                                dr_bonus = 0;
                                score += 1000.0f;
                            }
                            break;
                        case 4:                                 // vida extra
                            if (dr_oneup == 1) {
                                score_changed = 1;
                                circ_explosion(oneup_x + 8, (int) (oneup_y + 8.0));
                                dr_oneup = 0;
                                score += 500.0f;
                                lives += 3;
                            }
                            break;
                    }
                }

                // ---- indicador de vidas
                if (lives > 5) lives = 5;
                g.bar(170, 162, 260, 178);
                for (int i = 0; i < lives; i++)
                    putimage(i * 16 + 170, 162, ONEUP, Bgi.OR_PUT);

                // ---- placar
                if (score_changed != 0) {
                    if (score > record) {
                        g.bar(190, 191, 218, 199);
                        br_record = 1;
                        record = score;
                        r_name = new char[] {'H', 'I', ' '};
                    }
                    g.setcolor(powered_up * 2 + 1);
                    g.outtextxy(190, 191, nome());
                    g.bar(100, 180, 180, 190);
                    g.setcolor(0);
                    g.outtextxy(100, 180, fmt07(score));
                    g.bar(100, 191, 180, 199);
                    g.outtextxy(100, 191, fmt07(record));
                }

                pc.delay(velocity);
            }

            // ---- inimigo chegou ao fim da tela
            if (hit_enemy == 0) {
                powered_up = 0;
                lives--;
                putimage(enemy_x, 128, ENEMY, Bgi.XOR_PUT);
            }
        } while (lives > 0 && enemy_count < 50);

        // ---- fim de jogo
        tset = g.gettextsettings();
        g.settextjustify(Bgi.CENTER_TEXT, Bgi.CENTER_TEXT);
        g.setcolor(2);
        g.settextstyle(Bgi.TRIPLEX_FONT, Bgi.HORIZ_DIR, 4);
        if (enemy_count == 50)
            g.outtextxy(125, 75, "PARABENS !");
        else
            g.outtextxy(125, 75, "GAME OVER");
        g.settextjustify(tset[3], tset[4]);
        g.settextstyle(Bgi.DEFAULT_FONT, Bgi.HORIZ_DIR, 1);

        if (br_record != 0) {
            g.outtextxy(24, 136, "Entre seu nome :");
            String letra = pc.gets();
            char[] n = new char[3];
            for (br_record = 0; br_record < 3; br_record++)
                n[br_record] = br_record < letra.length() ? letra.charAt(br_record) : 0;
            r_name = n;
        }
        g.setcolor(1);
        puttextcentered("Aperte qualquer tecla p/ recomecar...", 150, Bgi.SMALL_FONT, 3);
        wait_key();
    }

    // ---------------------------------------------------------------- telas

    /** [EXE 0BB9] tela "Personagens e valores" */
    void instructions() {
        puttextcentered("Personagens e valores :", 10, Bgi.DEFAULT_FONT, 1);
        putimage(10, 40, SHIP, Bgi.COPY_PUT);
        g.outtextxy(40, 40, "Sua Nave");
        putimage(10, 60, ENEMY, Bgi.COPY_PUT);
        g.outtextxy(40, 60, "O Inimigo: 100 pontos");
        putimage(10, 80, POWERUP, Bgi.COPY_PUT);
        g.outtextxy(40, 85, "Power Up: 50 pontos + poder de fogo");
        putimage(10, 100, ONEUP, Bgi.COPY_PUT);
        g.outtextxy(40, 105, "Vida Extra: Mais uma vida");
        putimage(10, 120, BONUS, Bgi.COPY_PUT);
        g.outtextxy(40, 125, "Bonus: 1000 pontos");
        puttextcentered("Pressione qualquer tecla...", 160, Bgi.SANS_SERIF_FONT, 1);
        wait_key();
        g.cleardevice();
    }

    /** [EXE 0CDA] escreve o texto centralizado na horizontal; devolve a largura */
    int puttextcentered(String texto, int y, int fonte, int tamanho) {
        g.settextstyle(fonte, Bgi.HORIZ_DIR, tamanho);
        int largura = g.textwidth(texto);
        int x = (g.getmaxx() - largura) / 2;
        g.outtextxy(x, y, texto);
        return largura;
    }

    /** [EXE 0D28] desenha os textos da abertura e guarda seus pixels */
    void intro() {
        g.cleardevice();
        g.settextstyle(Bgi.TRIPLEX_FONT, Bgi.HORIZ_DIR, 3);
        g.outtextxy(40, 10, "ETE LAURO GOMES");
        for (int x = 0; x < 220; x++)
            for (int y = 0; y < 25; y++)
                titulo[x * 25 + y] = (byte) g.getpixel(x + 40, y + 10);
        g.cleardevice();

        g.setcolor(2);
        g.settextstyle(Bgi.GOTHIC_FONT, Bgi.HORIZ_DIR, 8);
        g.outtextxy(20, 100, "30 anos");
        for (int x = 0; x < 305; x++)
            for (int y = 0; y < 65; y++) {
                subtitulo[x * 65 + y] = (byte) g.getpixel(x + 10, y + 120);
                g.putpixel(x + 10, y + 120, 3 - subtitulo[x * 65 + y]);
            }
        g.cleardevice();
    }

    /** [EXE 0E36] abertura animada */
    void outro() {
        int x, y, k, h, a;

        g.cleardevice();

        // a nave cruza a tela "desenhando" ETE LAURO GOMES com o laser
        for (x = 0; x < 219; x++) {
            if (x > 0)
                putimage(x + 39, 40, SHIP, Bgi.XOR_PUT);
            putimage(x + 40, 40, SHIP, Bgi.XOR_PUT);
            g.setcolor(3);
            draw_laser(x + 47, 35, 11, -1, 1);
            for (h = 25; h > 0; h--) {
                for (k = 0; k < 2; k++)
                    for (y = 0; y < 2; y++)
                        g.putpixel(x + y + 47, h + 10, rand() % 4);
                for (y = 0; y < 2; y++)
                    g.putpixel(x + y + 47, h + 10, titulo[x * 25 + h]);
            }
        }
        putimage(258, 40, SHIP, Bgi.XOR_PUT);

        // nave e inimigo voltam juntos ate o meio
        for (k = 258; k >= 152; k--) {
            if (k < 258) {
                putimage(k + 1, 40, SHIP, Bgi.XOR_PUT);
                putimage(k + 1, 60, ENEMY, Bgi.XOR_PUT);
            }
            putimage(k, 40, SHIP, Bgi.XOR_PUT);
            putimage(k, 60, ENEMY, Bgi.XOR_PUT);
        }
        draw_laser(160, 58, 39, -1, 1);
        circ_explosion(160, 48);
        putimage(152, 60, ENEMY, Bgi.XOR_PUT);

        // o inimigo cruza a tela revelando "30 anos", com som
        for (y = 0; y < 304; y++) {
            if (y > 0)
                putimage(y + 2, 100, ENEMY, Bgi.XOR_PUT);
            putimage(y + 3, 100, ENEMY, Bgi.XOR_PUT);
            for (x = 65; x >= 0; x--) {         // x = 65 le o inicio da coluna seguinte
                for (k = 0; k < 5; k++) {
                    g.putpixel(y + 10, x + 120, rand() % 3 + 1);
                    pc.sound(rand() % 500 + 300);
                    pc.delay(1);
                    pc.nosound();
                }
                int i = y * 65 + x;
                g.putpixel(y + 10, x + 120, i < subtitulo.length ? subtitulo[i] : 0);
            }
        }
        putimage(306, 100, ENEMY, Bgi.XOR_PUT);
        g.setcolor(3);
        wait_key();

        // fecha a tela como uma cortina
        g.setcolor(0);
        g.line(0, 100, 319, 100);
        for (a = 0; a < 100; a++) {
            g.line(0, a, 319, a);
            g.line(0, 200 - a, 319, 200 - a);
        }

        g.setcolor(3);
        x = puttextcentered("Robson dos Santos Franca", 40, Bgi.GOTHIC_FONT, 2);
        h = g.textheight("H");
        a = h + 42;
        puttextcentered("Ricardo S. Silva", a, Bgi.GOTHIC_FONT, 2);
        puttextcentered("e Roger Alvarenga", a + h + 2, Bgi.GOTHIC_FONT, 2);
        puttextcentered("APRESENTAM ...", 150, Bgi.TRIPLEX_FONT, 3);
        wait_key();
        g.cleardevice();

        g.setcolor(2);
        puttextcentered("ATAC-C", 20, Bgi.TRIPLEX_FONT, 5);
        x = g.textheight("H");
        g.line(10, x + 23, 300, x + 23);
        g.line(10, x + 26, 300, x + 26);
        g.settextstyle(Bgi.DEFAULT_FONT, Bgi.HORIZ_DIR, 1);
        h = g.textheight("H");
        g.setcolor(3);
        g.outtextxy(5, 80, "ATAC-C(c) Todos os direitos reservados...");
        g.outtextxy(5, h + 82, "... a turma 2o. O da area de PD e");
        g.outtextxy(5, h * 2 + 84, " a ETE LAURO GOMES pelos seus 30 anos");
        puttextcentered("Pressione uma tecla para seguir...", 150, Bgi.DEFAULT_FONT, 1);
        wait_key();
        g.cleardevice();
    }

    /** [EXE 12FF] espera uma tecla; Ctrl-C encerra o jogo */
    void wait_key() {
        int c = pc.getch();
        if (c == 0)
            c = pc.getch();
        if (c == 3) {
            g.closegraph();
            pc.sair();
        }
    }

    /** [EXE 132B] moldura da area de jogo */
    void hud() {
        g.cleardevice();
        g.setfillstyle(Bgi.SOLID_FILL, 2);
        g.bar(0, 0, 319, 199);
        g.setfillstyle(Bgi.SOLID_FILL, 0);
        g.bar(10, 10, 240, 160);
        g.setcolor(0);
        g.settextstyle(Bgi.TRIPLEX_FONT, Bgi.VERT_DIR, 2);
        g.outtextxy(270, 0, "ETE LAURO GOMES");
        g.settextstyle(Bgi.GOTHIC_FONT, Bgi.VERT_DIR, 2);
        g.outtextxy(290, 0, "30 anos");
        g.settextstyle(Bgi.DEFAULT_FONT, Bgi.HORIZ_DIR, 1);
        g.outtextxy(20, 180, "SCORE :");
        g.outtextxy(20, 191, "RECORD:");
    }

    /** [EXE 1415] altura ate onde o tiro do jogador sobe: o objeto mais alto */
    int check_collision() {
        int y = (int) enemy_y;
        if (dr_bonus != 0 && bonus_y < enemy_y && bonus_y < pup_y && bonus_y < oneup_y)
            y = (int) bonus_y;
        if (dr_powerup != 0 && pup_y < enemy_y && pup_y < bonus_y && pup_y < oneup_y)
            y = (int) pup_y;
        if (dr_oneup != 0 && oneup_y < enemy_y && oneup_y < pup_y && oneup_y < bonus_y)
            y = (int) oneup_y;
        return y;
    }

    /** [EXE 153D] raio laser vertical; devolve 1 se passou por algum pixel aceso */
    int draw_laser(int x, int y_ini, int y_fim, int passo, int som) {
        int y, acertou = 0;
        for (y = y_ini + 8; comp_cond(passo, y, y_fim) != 0; y += passo) {
            for (int k = 0; k < 2; k++) {
                if (powered_up != 0) {
                    if (g.getpixel(ship_x + 3, y) != 0 || g.getpixel(ship_x + 12, y) != 0)
                        acertou = 1;
                    g.putpixel(ship_x + 3, y, rand() % 4);
                    g.putpixel(ship_x + 12, y, rand() % 4);
                }
                if (comp_cond(-passo, y, y_ini) != 0) {
                    if (g.getpixel(x + k, y) != 0)
                        acertou = 1;
                    g.putpixel(x + k, y, rand() % 4);
                }
                if (som != 0) {
                    pc.sound(rand() % 500 + 300);
                    pc.delay(1);
                    pc.nosound();
                }
            }
        }
        y = g.getcolor();
        g.setcolor(0);
        g.line(x, y_ini, x, y_fim);
        g.line(x + 1, y_ini, x + 1, y_fim);
        if (powered_up != 0) {
            g.line(ship_x + 3, y_ini + 8, ship_x + 3, y_fim);
            g.line(ship_x + 12, y_ini + 8, ship_x + 12, y_fim);
        }
        g.setcolor(y);
        return acertou;
    }

    /** [EXE 16EF] condicao de parada do laser */
    int comp_cond(int passo, int y, int y_fim) {
        if (passo < 0)
            return y >= y_fim ? 1 : 0;
        return y <= y_fim ? 1 : 0;
    }

    /** [EXE 171C] explosao circular centrada em (x, y) */
    void circ_explosion(int x, int y) {
        int r, j;
        float x1, y1, x2, y2, ang;

        for (r = 0; r <= 8; r++)
            for (j = 0; j < 15; j++) {
                ang = (float) (j * 24 / DEG_TO_RAD);
                x1 = (float) (Math.cos(ang) * r + x);
                y1 = (float) (Math.sin(ang) * r + y);
                if (r > 2) {
                    x2 = (float) (Math.cos(ang) * (r - 2) + x);
                    y2 = (float) (Math.sin(ang) * (r - 2) + y);
                    g.putpixel((int) x2, (int) y2, 0);
                }
                g.putpixel((int) x1, (int) y1, rand() % 4);
            }
        for (r = 6; r <= 8; r++)
            for (j = 0; j < 15; j++) {
                ang = (float) (j * 24 / DEG_TO_RAD);
                x1 = (float) (Math.cos(ang) * r + x);
                y1 = (float) (Math.sin(ang) * r + y);
                g.putpixel((int) x1, (int) y1, 0);
            }

        // BUG ORIGINAL: j guarda a cor atual, mas e reutilizada como contador;
        // no fim, setcolor() recebe 16 (no BGI, 16 & 3 = 0: preto)
        j = g.getcolor();
        g.setcolor(0);
        g.setfillstyle(Bgi.SOLID_FILL, 0);
        for (r = 0; r <= 8; r++) {
            for (j = 0; j < 16; j++) {
                g.setfillstyle(Bgi.SOLID_FILL, rand() % 4);
                g.bar(x - r, y - r, x + r, y + r);
            }
            g.setfillstyle(Bgi.SOLID_FILL, 0);
            g.bar(x - r, y - r, x + r, y + r);
        }
        g.setcolor(j);
        g.setfillstyle(Bgi.SOLID_FILL, 2);
    }

    /** [EXE 1A34] dispara; devolve 1=inimigo 2=power up 3=bonus 4=vida extra 0=nada */
    int shoot() {
        int[] d = new int[4], e = new int[4];
        d[0] = Math.abs((int) ((ship_x + 8) - (enemy_x + 8.0)));
        d[1] = Math.abs((ship_x + 8) - (pup_x + 8));
        d[2] = Math.abs((ship_x + 8) - (bonus_x + 8));
        d[3] = Math.abs((ship_x + 8) - (oneup_x + 8));
        e[0] = Math.abs((int) ((ship_x + 3) - (enemy_x + 8.0)));
        e[1] = Math.abs((ship_x + 3) - (pup_x + 8));
        e[2] = Math.abs((ship_x + 3) - (bonus_x + 8));
        e[3] = Math.abs((ship_x + 3) - (oneup_x + 8));

        int j = check_collision();
        if (draw_laser(ship_x + 7, 144, j, -1, 1) != 0)
            for (int i = 0; i < 4; i++) {
                if (d[i] <= 8)
                    return i + 1;
                if (powered_up != 0 && e[i] <= 8)
                    return i + 1;
            }
        return 0;
    }

    /** [EXE 1B84] tela de instrucoes */
    void story() {
        g.cleardevice();
        tset = g.gettextsettings();
        g.setcolor(1);
        g.settextjustify(Bgi.CENTER_TEXT, Bgi.BOTTOM_TEXT);
        g.settextstyle(Bgi.DEFAULT_FONT, Bgi.HORIZ_DIR, 1);
        g.outtextxy(160, 10, "Instrucoes");
        g.settextjustify(Bgi.LEFT_TEXT, Bgi.BOTTOM_TEXT);
        g.outtextxy(2, 20, "Seu objetivo e' destruir as naves");
        g.outtextxy(2, 28, "inimigas que sobrevoam sobre voce.");
        g.outtextxy(2, 36, ".Para isso voce dispoe de um canhao");
        g.outtextxy(2, 44, " de longo alcance. Aperte <ALT> p/ ");
        g.outtextxy(2, 52, "atirar. Utilize tambem as teclas");
        g.outtextxy(2, 60, "SHIFT para se mover.Se destruir o");
        g.outtextxy(2, 68, "(P) obtera mais dois tiros extras.");
        g.outtextxy(2, 76, "Ha', entretanto, um porem... se 5 ");
        g.outtextxy(2, 84, "naves descerem para o fim da tela...");
        g.outtextxy(2, 92, "GAME OVER!! Tem um indicador abaixo ");
        g.outtextxy(2, 100, "que indica as naves que desceram,so");
        g.outtextxy(2, 108, "que ao contrario... Assim se tem 2 ");
        g.outtextxy(2, 116, "naves significa que 3 ja desceram...");
        g.outtextxy(2, 124, "De vez em quando esse simbolo cai na");
        g.outtextxy(2, 132, "tela. Se destrui-lo, voce \"ganha\" 3 vi-");
        g.outtextxy(2, 140, "das extras. Tem tambem um (B) que da ");
        g.outtextxy(2, 148, "1000 pontos se voce destrui-lo");
        g.outtextxy(42, 156, "B O A   S O R T E   ! ! !");
        g.settextjustify(Bgi.CENTER_TEXT, Bgi.BOTTOM_TEXT);
        g.outtextxy(160, 170, "Pressione qualquer tecla para comecar...");
        wait_key();
        g.settextjustify(tset[3], tset[4]);
    }

    /** [EXE 1D96] escolha da velocidade (e em seguida da dificuldade) */
    void speed() {
        g.cleardevice();
        puttextcentered("Selecione a velocidade", 20, Bgi.TRIPLEX_FONT, 1);
        g.outtextxy(15, 40, "1. Lento");
        g.outtextxy(15, 60, "2. Medio");
        g.outtextxy(15, 80, "3. Rapido");
        int c = pc.getch();
        if (c >= '1' && c <= '3')
            velocity = velos[c - '1'];
        else
            velocity = 30;
        puttextcentered("Pressione qualquer tecla", 140, Bgi.TRIPLEX_FONT, 1);
        wait_key();
        level();
    }

    /** [EXE 1E41] escolha da dificuldade */
    void level() {
        g.cleardevice();
        puttextcentered("Escolha a dificuldade", 20, Bgi.GOTHIC_FONT, 4);
        g.outtextxy(20, 60, "1. Facil");
        g.outtextxy(20, 100, "2. Dificil");
        int c = pc.getch();
        if (c == '1' || c == '2')
            difficulty = c - '1';
        else
            difficulty = 0;
        puttextcentered("Pressione qualquer tecla", 140, Bgi.TRIPLEX_FONT, 1);
    }
}
