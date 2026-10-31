package br.etelg.atacc;

/**
 * Emulacao das rotinas do BGI (graphics.lib do Turbo C 2.0) usadas pelo
 * ATAC-C, num framebuffer CGA de 320x200 com 4 cores (paleta 0).
 *
 * O texto usa as fontes originais: a fonte padrao 8x8 vem do driver
 * CGA.BGI e as vetoriais dos arquivos .CHR. As escalas e o posicionamento
 * foram calibrados com capturas do OURGAME.EXE rodando no DOSBox.
 */
public final class Bgi {
    public static final int LARGURA = 320, ALTURA = 200;

    // constantes do graphics.h
    public static final int DEFAULT_FONT = 0, TRIPLEX_FONT = 1, SMALL_FONT = 2,
            SANS_SERIF_FONT = 3, GOTHIC_FONT = 4;
    public static final int HORIZ_DIR = 0, VERT_DIR = 1;
    public static final int LEFT_TEXT = 0, CENTER_TEXT = 1, RIGHT_TEXT = 2,
            BOTTOM_TEXT = 0, TOP_TEXT = 2;
    public static final int COPY_PUT = 0, XOR_PUT = 1, OR_PUT = 2, AND_PUT = 3, NOT_PUT = 4;
    public static final int SOLID_FILL = 1;

    /** cores CGA: 0-3 = paleta grafica 0 (alta intensidade); 7 = cinza do modo texto */
    public static final int[] PALETA = {
        0xFF000000, 0xFF55FF55, 0xFFFF5555, 0xFFFFFF55,
        0xFF000000, 0xFF000000, 0xFF000000, 0xFFAAAAAA
    };

    /** escala das fontes vetoriais por tamanho (1 a 10): numerador/denominador */
    private static final int[][] ESCALA = {
        {1, 1}, {3, 5}, {2, 3}, {3, 4}, {1, 1}, {4, 3}, {5, 3}, {2, 1}, {5, 2}, {3, 1}, {4, 1}
    };

    /** indices de cor por pixel; a camada Android desenha este vetor */
    public final byte[] pix = new byte[LARGURA * ALTURA];
    public volatile boolean modoGrafico;

    private final byte[] fontePadrao;          // 128 x 8 bytes

    /**
     * Caracteres 20h a 3Fh da fonte padrao. No PC o BGI os tira da ROM do
     * BIOS (F000:FA6E); como a ROM nao faz parte do jogo, foram redesenhados
     * aqui no mesmo estilo das letras, que vem do CGA.BGI.
     */
    private static final byte[] FONTE_20_3F = {
        (byte) 0x00, (byte) 0x00, (byte) 0x00, (byte) 0x00, (byte) 0x00, (byte) 0x00, (byte) 0x00, (byte) 0x00,
        (byte) 0x30, (byte) 0x78, (byte) 0x78, (byte) 0x30, (byte) 0x30, (byte) 0x00, (byte) 0x30, (byte) 0x00,
        (byte) 0x6c, (byte) 0x6c, (byte) 0x6c, (byte) 0x00, (byte) 0x00, (byte) 0x00, (byte) 0x00, (byte) 0x00,
        (byte) 0x6c, (byte) 0x6c, (byte) 0xfe, (byte) 0x6c, (byte) 0xfe, (byte) 0x6c, (byte) 0x6c, (byte) 0x00,
        (byte) 0x30, (byte) 0x7c, (byte) 0xc0, (byte) 0x78, (byte) 0x0c, (byte) 0xf8, (byte) 0x30, (byte) 0x00,
        (byte) 0x00, (byte) 0xc6, (byte) 0xcc, (byte) 0x18, (byte) 0x30, (byte) 0x66, (byte) 0xc6, (byte) 0x00,
        (byte) 0x38, (byte) 0x6c, (byte) 0x38, (byte) 0x76, (byte) 0xdc, (byte) 0xcc, (byte) 0x76, (byte) 0x00,
        (byte) 0x60, (byte) 0x60, (byte) 0xc0, (byte) 0x00, (byte) 0x00, (byte) 0x00, (byte) 0x00, (byte) 0x00,
        (byte) 0x18, (byte) 0x30, (byte) 0x60, (byte) 0x60, (byte) 0x60, (byte) 0x30, (byte) 0x18, (byte) 0x00,
        (byte) 0x60, (byte) 0x30, (byte) 0x18, (byte) 0x18, (byte) 0x18, (byte) 0x30, (byte) 0x60, (byte) 0x00,
        (byte) 0x00, (byte) 0x66, (byte) 0x3c, (byte) 0xff, (byte) 0x3c, (byte) 0x66, (byte) 0x00, (byte) 0x00,
        (byte) 0x00, (byte) 0x30, (byte) 0x30, (byte) 0xfc, (byte) 0x30, (byte) 0x30, (byte) 0x00, (byte) 0x00,
        (byte) 0x00, (byte) 0x00, (byte) 0x00, (byte) 0x00, (byte) 0x00, (byte) 0x30, (byte) 0x30, (byte) 0x60,
        (byte) 0x00, (byte) 0x00, (byte) 0x00, (byte) 0xfc, (byte) 0x00, (byte) 0x00, (byte) 0x00, (byte) 0x00,
        (byte) 0x00, (byte) 0x00, (byte) 0x00, (byte) 0x00, (byte) 0x00, (byte) 0x30, (byte) 0x30, (byte) 0x00,
        (byte) 0x06, (byte) 0x0c, (byte) 0x18, (byte) 0x30, (byte) 0x60, (byte) 0xc0, (byte) 0x80, (byte) 0x00,
        (byte) 0x7c, (byte) 0xc6, (byte) 0xc6, (byte) 0xc6, (byte) 0xc6, (byte) 0xc6, (byte) 0x7c, (byte) 0x00,
        (byte) 0x30, (byte) 0x70, (byte) 0x30, (byte) 0x30, (byte) 0x30, (byte) 0x30, (byte) 0xfc, (byte) 0x00,
        (byte) 0x78, (byte) 0xcc, (byte) 0x0c, (byte) 0x38, (byte) 0x60, (byte) 0xcc, (byte) 0xfc, (byte) 0x00,
        (byte) 0x78, (byte) 0xcc, (byte) 0x0c, (byte) 0x38, (byte) 0x0c, (byte) 0xcc, (byte) 0x78, (byte) 0x00,
        (byte) 0x1c, (byte) 0x3c, (byte) 0x6c, (byte) 0xcc, (byte) 0xfe, (byte) 0x0c, (byte) 0x1e, (byte) 0x00,
        (byte) 0xfc, (byte) 0xc0, (byte) 0xf8, (byte) 0x0c, (byte) 0x0c, (byte) 0xcc, (byte) 0x78, (byte) 0x00,
        (byte) 0x38, (byte) 0x60, (byte) 0xc0, (byte) 0xf8, (byte) 0xcc, (byte) 0xcc, (byte) 0x78, (byte) 0x00,
        (byte) 0xfc, (byte) 0xcc, (byte) 0x0c, (byte) 0x18, (byte) 0x30, (byte) 0x30, (byte) 0x30, (byte) 0x00,
        (byte) 0x78, (byte) 0xcc, (byte) 0xcc, (byte) 0x78, (byte) 0xcc, (byte) 0xcc, (byte) 0x78, (byte) 0x00,
        (byte) 0x78, (byte) 0xcc, (byte) 0xcc, (byte) 0x7c, (byte) 0x0c, (byte) 0x18, (byte) 0x70, (byte) 0x00,
        (byte) 0x00, (byte) 0x30, (byte) 0x30, (byte) 0x00, (byte) 0x00, (byte) 0x30, (byte) 0x30, (byte) 0x00,
        (byte) 0x00, (byte) 0x30, (byte) 0x30, (byte) 0x00, (byte) 0x00, (byte) 0x30, (byte) 0x30, (byte) 0x60,
        (byte) 0x18, (byte) 0x30, (byte) 0x60, (byte) 0xc0, (byte) 0x60, (byte) 0x30, (byte) 0x18, (byte) 0x00,
        (byte) 0x00, (byte) 0x00, (byte) 0xfc, (byte) 0x00, (byte) 0x00, (byte) 0xfc, (byte) 0x00, (byte) 0x00,
        (byte) 0x60, (byte) 0x30, (byte) 0x18, (byte) 0x0c, (byte) 0x18, (byte) 0x30, (byte) 0x60, (byte) 0x00,
        (byte) 0x78, (byte) 0xcc, (byte) 0x0c, (byte) 0x18, (byte) 0x30, (byte) 0x00, (byte) 0x30, (byte) 0x00
    };
    private final FonteChr[] fontes = new FonteChr[5];

    private int cor = 3, corPreench = 3;
    private int fonte, direcao, tamanho = 1, justH = LEFT_TEXT, justV = TOP_TEXT;
    private int cursorLin, cursorCol;          // modo texto

    public Bgi(byte[] cgaBgi, byte[] trip, byte[] litt, byte[] sans, byte[] goth) {
        // caracteres 40h a 7Fh: tabela do driver CGA.BGI; 20h a 3Fh: ROM do BIOS
        fontePadrao = new byte[1024];
        System.arraycopy(cgaBgi, 0xB7D + 0x200, fontePadrao, 0x200, 0x200);
        System.arraycopy(FONTE_20_3F, 0, fontePadrao, 0x100, 0x100);
        fontes[TRIPLEX_FONT] = new FonteChr(trip);
        fontes[SMALL_FONT] = new FonteChr(litt);
        fontes[SANS_SERIF_FONT] = new FonteChr(sans);
        fontes[GOTHIC_FONT] = new FonteChr(goth);
    }

    // ------------------------------------------------------------ modo texto

    /** printf() antes do initgraph: texto cinza em 40 colunas */
    public void printf(String s) {
        for (int i = 0; i < s.length(); i++) {
            char c = s.charAt(i);
            if (c == '\n') {
                cursorLin++;
                cursorCol = 0;
                continue;
            }
            if (cursorLin >= 25) rolar();
            caractere8x8(cursorCol * 8, cursorLin * 8, c, 1, modoGrafico ? 3 : 7);
            if (++cursorCol >= 40) {
                cursorCol = 0;
                cursorLin++;
            }
        }
    }

    private void rolar() {
        System.arraycopy(pix, 8 * LARGURA, pix, 0, (ALTURA - 8) * LARGURA);
        java.util.Arrays.fill(pix, (ALTURA - 8) * LARGURA, pix.length, (byte) 0);
        cursorLin = 24;
    }

    /** posiciona o cursor do BIOS (usado na entrada do nome) */
    public void cursor(int lin, int col) {
        cursorLin = lin;
        cursorCol = col;
    }

    // ------------------------------------------------------------ modo grafico

    public void initgraph() {
        java.util.Arrays.fill(pix, (byte) 0);
        modoGrafico = true;
        cor = 3;
        corPreench = 3;
        fonte = DEFAULT_FONT;
        direcao = HORIZ_DIR;
        tamanho = 1;
        justH = LEFT_TEXT;
        justV = TOP_TEXT;
    }

    public void closegraph() {
        modoGrafico = false;
        java.util.Arrays.fill(pix, (byte) 0);
        cursorLin = cursorCol = 0;
    }

    public void cleardevice() {
        java.util.Arrays.fill(pix, (byte) 0);
    }

    public int getmaxx() {
        return LARGURA - 1;
    }

    public void setcolor(int c) {
        cor = c & 3;
    }

    public int getcolor() {
        return cor;
    }

    public void setfillstyle(int estilo, int c) {
        corPreench = c & 3;
    }

    public void putpixel(int x, int y, int c) {
        if (x >= 0 && x < LARGURA && y >= 0 && y < ALTURA) pix[y * LARGURA + x] = (byte) (c & 3);
    }

    public int getpixel(int x, int y) {
        if (x >= 0 && x < LARGURA && y >= 0 && y < ALTURA) return pix[y * LARGURA + x];
        return 0;
    }

    public void line(int x1, int y1, int x2, int y2) {
        int dx = Math.abs(x2 - x1), sx = x1 < x2 ? 1 : -1;
        int dy = -Math.abs(y2 - y1), sy = y1 < y2 ? 1 : -1;
        int err = dx + dy;
        for (;;) {
            putpixel(x1, y1, cor);
            if (x1 == x2 && y1 == y2) break;
            int e2 = 2 * err;
            if (e2 >= dy) { err += dy; x1 += sx; }
            if (e2 <= dx) { err += dx; y1 += sy; }
        }
    }

    public void bar(int l, int t, int r, int b) {
        if (l > r) { int k = l; l = r; r = k; }
        if (t > b) { int k = t; t = b; b = k; }
        for (int y = Math.max(t, 0); y <= Math.min(b, ALTURA - 1); y++)
            for (int x = Math.max(l, 0); x <= Math.min(r, LARGURA - 1); x++)
                pix[y * LARGURA + x] = (byte) corPreench;
    }

    /** putimage() de um bloco gravado por getimage() em CGA (2 bits por pixel) */
    public void putimage(int x, int y, byte[] img, int ofs, int op) {
        int w = ((img[ofs] & 0xFF) | ((img[ofs + 1] & 0xFF) << 8)) + 1;
        int h = ((img[ofs + 2] & 0xFF) | ((img[ofs + 3] & 0xFF) << 8)) + 1;
        int porLinha = (w * 2 + 7) / 8;
        for (int j = 0; j < h; j++) {
            int py = y + j;
            if (py < 0 || py >= ALTURA) continue;
            for (int i = 0; i < w; i++) {
                int px = x + i;
                if (px < 0 || px >= LARGURA) continue;
                int b = img[ofs + 4 + j * porLinha + i / 4] & 0xFF;
                int v = (b >> (6 - 2 * (i % 4))) & 3;
                int k = py * LARGURA + px, a = pix[k];
                switch (op) {
                    case XOR_PUT: a ^= v; break;
                    case OR_PUT:  a |= v; break;
                    case AND_PUT: a &= v; break;
                    case NOT_PUT: a = ~v & 3; break;
                    default:      a = v;
                }
                pix[k] = (byte) a;
            }
        }
    }

    // ------------------------------------------------------------ texto

    public void settextstyle(int f, int dir, int tam) {
        fonte = f;
        direcao = dir;
        tamanho = Math.max(1, Math.min(10, tam));
    }

    public void settextjustify(int h, int v) {
        justH = h;
        justV = v;
    }

    /** gettextsettings(): {fonte, direcao, tamanho, horiz, vert} */
    public int[] gettextsettings() {
        return new int[] {fonte, direcao, tamanho, justH, justV};
    }

    public int textwidth(String s) {
        if (fonte == DEFAULT_FONT) return s.length() * 8 * tamanho;
        FonteChr f = fontes[fonte];
        int w = 0;
        for (int i = 0; i < s.length(); i++) {
            int c = f.indice(s.charAt(i));
            if (c >= 0) w += f.largura[c];
        }
        return w * ESCALA[tamanho][0] / ESCALA[tamanho][1];
    }

    public int textheight(String s) {
        if (fonte == DEFAULT_FONT) return 8 * tamanho;
        FonteChr f = fontes[fonte];
        return (f.topo - f.descida) * ESCALA[tamanho][0] / ESCALA[tamanho][1];
    }

    public void outtextxy(int x, int y, String s) {
        if (fonte == DEFAULT_FONT) {
            int w = textwidth(s), n = tamanho;
            if (justH == CENTER_TEXT) x -= (w - 1) / 2;
            else if (justH == RIGHT_TEXT) x -= w - 1;
            if (justV == BOTTOM_TEXT) y -= 8 * n;
            else if (justV == CENTER_TEXT) y -= 4 * n;
            // como no BGI, um caractere que nao cabe inteiro na tela nao e desenhado
            for (int i = 0; i < s.length(); i++) {
                int cx = x + i * 8 * n;
                if (cx >= 0 && cx + 8 * n <= LARGURA && y >= 0 && y + 8 * n <= ALTURA)
                    caractere8x8(cx, y, s.charAt(i), n, cor);
            }
            return;
        }
        FonteChr f = fontes[fonte];
        int num = ESCALA[tamanho][0], den = ESCALA[tamanho][1];
        int w = textwidth(s);
        // deslocamento ao longo do texto (desl) e da linha de base (base)
        int desl = justH == CENTER_TEXT ? -(w - 1) / 2 : justH == RIGHT_TEXT ? -(w - 1) : 0;
        int base;
        // TOP_TEXT: no BGI a linha de base fica (topo - descida) abaixo de y,
        // e nao so a altura das maiusculas (medido nas capturas do DOSBox)
        if (justV == TOP_TEXT) base = (f.topo - f.descida) * num / den;
        else if (justV == CENTER_TEXT) base = (f.topo + f.descida) * num / den / 2;
        else base = f.descida * num / den;
        int ox, oy;                             // origem da linha de base
        if (direcao == HORIZ_DIR) {
            ox = x + desl;
            oy = y + base;
        } else {
            // vertical, lido de baixo para cima: no BGI o texto ocupa de
            // y ate y + largura, com a primeira letra embaixo
            ox = x + base;
            oy = y + w + desl;
        }
        int avanco = 0;
        for (int i = 0; i < s.length(); i++) {
            int c = f.indice(s.charAt(i));
            if (c < 0) continue;
            byte[] t = f.tracos[c];
            int px = 0, py = 0;
            for (int k = 0; k < t.length; k += 3) {
                int gx = avanco + t[k + 1] * num / den;
                int gy = t[k + 2] * num / den;
                int sx, sy;
                if (direcao == HORIZ_DIR) {
                    sx = ox + gx;
                    sy = oy - gy;
                } else {
                    sx = ox - gy;
                    sy = oy - gx;
                }
                if (t[k] == 3) line(px, py, sx, sy);
                px = sx;
                py = sy;
            }
            avanco += f.largura[c] * num / den;
        }
    }

    private void caractere8x8(int x, int y, char ch, int n, int c) {
        int code = ch & 0x7F;
        for (int lin = 0; lin < 8; lin++) {
            int b = fontePadrao[code * 8 + lin] & 0xFF;
            for (int col = 0; col < 8; col++) {
                if ((b & (0x80 >> col)) == 0) continue;
                for (int a = 0; a < n; a++)
                    for (int bb = 0; bb < n; bb++) {
                        int px = x + col * n + bb, py = y + lin * n + a;
                        if (px >= 0 && px < LARGURA && py >= 0 && py < ALTURA)
                            pix[py * LARGURA + px] = (byte) c;
                    }
            }
        }
    }
}
