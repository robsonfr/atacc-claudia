package br.etelg.atacc;

import java.awt.image.BufferedImage;
import java.io.File;
import java.nio.file.Files;
import java.util.ArrayList;
import java.util.List;
import javax.imageio.ImageIO;

/**
 * Roda o jogo no PC, sem Android, com tempo virtual: delay() so avanca um
 * relogio, as teclas vem de um roteiro e a tela e gravada em PNG nos
 * instantes pedidos. Serve para comparar com capturas do OURGAME.EXE.
 *
 * Uso: java TesteDesktop <dir original/> <roteiro> <dir saida>
 *
 * Roteiro (tempo em segundos virtuais):
 *   12.0 tecla ENTER        (getch recebe 13; tambem 1, 2, 3...)
 *   20.0 segura ESQ|DIR|ALT 21.5   (SHIFT esquerdo/direito ou ALT ate 21.5 s)
 *   30.0 tela nome
 *   40.0 piloto on|off
 *   41.0 nome XYZ           (resposta do gets)
 *   99.0 fim
 */
public final class TesteDesktop implements Pc {
    static final class Evento {
        double t, fim;
        String acao, arg;
    }

    private final List<Evento> eventos = new ArrayList<>();
    private final File saida;
    private final Bgi g;
    private Jogo jogo;
    private double t;            // segundos virtuais
    private boolean piloto;
    private String nome = "ABC";
    private double fimDoTeste = 1e9;

    TesteDesktop(Bgi g, File roteiro, File saida) throws Exception {
        this.g = g;
        this.saida = saida;
        for (String l : Files.readAllLines(roteiro.toPath())) {
            l = l.replaceAll("#.*", "").trim();
            if (l.isEmpty()) continue;
            String[] p = l.split("\\s+");
            Evento e = new Evento();
            e.t = Double.parseDouble(p[0]);
            e.acao = p[1];
            e.arg = p.length > 2 ? p[2] : "";
            e.fim = p.length > 3 ? Double.parseDouble(p[3]) : e.t;
            if (e.acao.equals("fim")) fimDoTeste = e.t;
            eventos.add(e);
        }
        eventos.sort((a, b) -> Double.compare(a.t, b.t));
    }

    static class Fim extends RuntimeException {}

    private void avanca(double novo) {
        for (Evento e : eventos) {
            if (e.t > t && e.t <= novo) {
                if (e.acao.equals("tela")) grava(e.arg);
                else if (e.acao.equals("piloto")) piloto = e.arg.equals("on");
                else if (e.acao.equals("nome")) nome = e.arg;
            }
        }
        t = novo;
        if (t >= fimDoTeste) throw new Fim();
    }

    private void grava(String nomeArq) {
        try {
            BufferedImage im = new BufferedImage(320, 200, BufferedImage.TYPE_INT_RGB);
            for (int i = 0; i < g.pix.length; i++)
                im.setRGB(i % 320, i / 320, Bgi.PALETA[g.pix[i] & 7] & 0xFFFFFF);
            ImageIO.write(im, "png", new File(saida, nomeArq + ".png"));
        } catch (Exception ex) {
            throw new RuntimeException(ex);
        }
    }

    @Override public void delay(int ms) { avanca(t + ms / 1000.0); }

    private int proxTecla;

    /** as teclas sao consumidas em ordem; se o jogo chega atrasado, a tecla
        e entregue na hora em que getch() e chamado */
    @Override public int getch() {
        int n = 0;
        for (Evento e : eventos) {
            if (!e.acao.equals("tecla")) continue;
            if (n++ < proxTecla) continue;
            proxTecla++;
            {
                avanca(Math.max(t, e.t));
                String a = e.arg;
                if (a.equals("ENTER")) return 13;
                if (a.equals("CTRLC")) return 3;
                return a.charAt(0);
            }
        }
        avanca(fimDoTeste);
        return 13;
    }

    @Override public int estadoTeclado() {
        int k = 0;
        for (Evento e : eventos) {
            if (e.acao.equals("segura") && e.t <= t && t < e.fim) {
                if (e.arg.equals("ESQ")) k |= 2;
                if (e.arg.equals("DIR")) k |= 1;
                if (e.arg.equals("ALT")) k |= 8;
            }
        }
        if (piloto && jogo != null) {
            int alvo = (int) jogo.enemy_x;
            if (jogo.ship_x < alvo - 1) k = 1;
            else if (jogo.ship_x > alvo + 1) k = 2;
            else k = 8;
        }
        return k;
    }

    @Override public void sound(int hz) {}
    @Override public void nosound() {}
    @Override public String gets() { return nome; }
    @Override public long time() { return 1000000L + (long) t; }
    @Override public void podeAcelerar(boolean sim) {}
    @Override public void sair() { throw new Fim(); }

    public static void main(String[] a) throws Exception {
        File orig = new File(a[0]);
        Bgi g = new Bgi(ler(orig, "CGA.BGI"), ler(orig, "TRIP.CHR"), ler(orig, "LITT.CHR"),
                ler(orig, "SANS.CHR"), ler(orig, "GOTH.CHR"));
        File saida = new File(a[2]);
        saida.mkdirs();
        TesteDesktop pc = new TesteDesktop(g, new File(a[1]), saida);
        Jogo j = new Jogo(g, pc, ler(orig, "ATAC-C.BMP"));
        pc.jogo = j;
        try {
            j.run();
        } catch (Fim f) {
            System.out.printf("fim em t=%.1f s (score %.0f, vidas %d)%n", pc.t, j.score, j.lives);
        }
    }

    static byte[] ler(File dir, String n) throws Exception {
        return Files.readAllBytes(new File(dir, n).toPath());
    }
}
