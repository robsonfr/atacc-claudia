package br.etelg.atacc;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.Context;
import android.content.DialogInterface;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.Rect;
import android.graphics.RectF;
import android.media.AudioFormat;
import android.media.AudioManager;
import android.media.AudioTrack;
import android.os.Bundle;
import android.text.InputFilter;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.View;
import android.view.Window;
import android.view.WindowManager;
import android.widget.EditText;

import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.util.concurrent.LinkedBlockingQueue;
import java.util.concurrent.SynchronousQueue;
import java.util.concurrent.locks.LockSupport;

/**
 * Camada Android do ATAC-C: mostra o framebuffer do Bgi, transforma toques e
 * o teclado em SHIFT/ALT/teclas do PC, toca o "PC speaker" e roda o jogo
 * (Jogo.java) numa thread propria, que chama delay()/getch() como no DOS.
 *
 * Controles na tela (paisagem): a esquerda, dois botoes que fazem o papel
 * do SHIFT esquerdo e direito; a direita, FOGO (ALT) e as teclas 1, 2 e 3
 * dos menus. Tocar na imagem do jogo vale como "qualquer tecla".
 * Teclado fisico: SHIFT, ALT, Ctrl+C e as teclas normais, como no PC; as
 * setas e o ESPACO tambem funcionam.
 */
public final class MainActivity extends Activity implements Pc {
    private Bgi bgi;
    private Tela tela;
    private Thread fio;
    private final Alto falante = new Alto();

    private final LinkedBlockingQueue<Integer> teclas = new LinkedBlockingQueue<Integer>();
    private volatile int estadoToque, estadoFisico;
    private volatile boolean pausado, encerrando, esperandoTecla, acelerar, podeAcelerar;
    private long alvoNs;

    /** sinaliza para a thread do jogo que a atividade acabou */
    static final class Encerrar extends RuntimeException {}

    @Override
    protected void onCreate(Bundle b) {
        super.onCreate(b);
        requestWindowFeature(Window.FEATURE_NO_TITLE);
        getWindow().setFlags(WindowManager.LayoutParams.FLAG_FULLSCREEN | WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON,
                WindowManager.LayoutParams.FLAG_FULLSCREEN | WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        bgi = new Bgi(asset("CGA.BGI"), asset("TRIP.CHR"), asset("LITT.CHR"), asset("SANS.CHR"), asset("GOTH.CHR"));
        tela = new Tela(this);
        setContentView(tela);
        tela.setFocusableInTouchMode(true);
        tela.requestFocus();
        final Jogo jogo = new Jogo(bgi, this, asset("ATAC-C.BMP"));
        fio = new Thread(new Runnable() {
            public void run() {
                try {
                    jogo.run();
                } catch (Encerrar e) {
                    // fim normal
                }
            }
        }, "ATAC-C");
        fio.start();
        falante.inicia();
    }

    private byte[] asset(String nome) {
        try {
            InputStream in = getAssets().open(nome);
            ByteArrayOutputStream out = new ByteArrayOutputStream();
            byte[] buf = new byte[4096];
            int n;
            while ((n = in.read(buf)) > 0) out.write(buf, 0, n);
            in.close();
            return out.toByteArray();
        } catch (Exception e) {
            throw new RuntimeException(e);
        }
    }

    @Override
    protected void onPause() {
        super.onPause();
        pausado = true;
        falante.freq = 0;
    }

    @Override
    protected void onResume() {
        super.onResume();
        pausado = false;
        alvoNs = System.nanoTime();
    }

    @Override
    protected void onDestroy() {
        encerrando = true;
        fio.interrupt();
        falante.para();
        super.onDestroy();
    }

    // ------------------------------------------------------------ Pc

    private void verifica() {
        while (pausado && !encerrando) LockSupport.parkNanos(50000000L);
        if (encerrando) throw new Encerrar();
    }

    /** delay(): mantem a media certa mesmo com delay(1) repetido milhares de vezes */
    public void delay(int ms) {
        verifica();
        if (acelerar && podeAcelerar) return;
        long agora = System.nanoTime();
        if (agora - alvoNs > 100000000L) alvoNs = agora;    // atraso grande: nao tenta compensar
        alvoNs += ms * 1000000L;
        long falta;
        while ((falta = alvoNs - System.nanoTime()) > 0) {
            LockSupport.parkNanos(falta);
            if (encerrando) throw new Encerrar();
        }
    }

    public int getch() {
        verifica();
        acelerar = false;
        teclas.clear();
        esperandoTecla = true;
        try {
            for (;;) {
                Integer k = teclas.poll(100, java.util.concurrent.TimeUnit.MILLISECONDS);
                verifica();
                if (k != null) return k;
            }
        } catch (InterruptedException e) {
            throw new Encerrar();
        } finally {
            esperandoTecla = false;
            alvoNs = System.nanoTime();
        }
    }

    public int estadoTeclado() {
        verifica();
        return estadoToque | estadoFisico;
    }

    public void sound(int hz) {
        falante.freq = hz;
    }

    public void nosound() {
        falante.freq = 0;
    }

    public String gets() {
        final SynchronousQueue<String> resposta = new SynchronousQueue<String>();
        runOnUiThread(new Runnable() {
            public void run() {
                final EditText campo = new EditText(MainActivity.this);
                campo.setFilters(new InputFilter[] {new InputFilter.LengthFilter(3)});
                campo.setSingleLine(true);
                new AlertDialog.Builder(MainActivity.this)
                        .setTitle("Entre seu nome :")
                        .setView(campo)
                        .setCancelable(false)
                        .setPositiveButton("OK", new DialogInterface.OnClickListener() {
                            public void onClick(DialogInterface d, int w) {
                                resposta.offer(campo.getText().toString().toUpperCase());
                            }
                        })
                        .show();
            }
        });
        try {
            String s;
            while ((s = resposta.poll(100, java.util.concurrent.TimeUnit.MILLISECONDS)) == null) verifica();
            alvoNs = System.nanoTime();
            return s;
        } catch (InterruptedException e) {
            throw new Encerrar();
        }
    }

    public long time() {
        return System.currentTimeMillis() / 1000;
    }

    public void podeAcelerar(boolean sim) {
        podeAcelerar = sim;
        acelerar = false;
    }

    public void sair() {
        runOnUiThread(new Runnable() {
            public void run() {
                finish();
            }
        });
        throw new Encerrar();
    }

    // ------------------------------------------------------------ teclado fisico

    @Override
    public boolean onKeyDown(int code, KeyEvent ev) {
        int bit = bitTecla(code);
        if (bit != 0) {
            estadoFisico |= bit;
            if (bit == 8 && code != KeyEvent.KEYCODE_ALT_LEFT && code != KeyEvent.KEYCODE_ALT_RIGHT) tecla(' ');
            return true;
        }
        if (code == KeyEvent.KEYCODE_BACK) return super.onKeyDown(code, ev);
        if (code == KeyEvent.KEYCODE_ENTER || code == KeyEvent.KEYCODE_DPAD_CENTER) {
            tecla(13);
            return true;
        }
        if (ev.isCtrlPressed() && code == KeyEvent.KEYCODE_C) {
            tecla(3);
            return true;
        }
        int c = ev.getUnicodeChar();
        if (c > 0 && c < 128) {
            tecla(c);
            return true;
        }
        return super.onKeyDown(code, ev);
    }

    @Override
    public boolean onKeyUp(int code, KeyEvent ev) {
        int bit = bitTecla(code);
        if (bit != 0) {
            estadoFisico &= ~bit;
            return true;
        }
        return super.onKeyUp(code, ev);
    }

    /** bits de 0040:0017 do BIOS: 1 SHIFT direito, 2 SHIFT esquerdo, 8 ALT */
    private static int bitTecla(int code) {
        switch (code) {
            case KeyEvent.KEYCODE_SHIFT_RIGHT:
            case KeyEvent.KEYCODE_DPAD_RIGHT:
                return 1;
            case KeyEvent.KEYCODE_SHIFT_LEFT:
            case KeyEvent.KEYCODE_DPAD_LEFT:
                return 2;
            case KeyEvent.KEYCODE_ALT_LEFT:
            case KeyEvent.KEYCODE_ALT_RIGHT:
            case KeyEvent.KEYCODE_SPACE:
                return 8;
        }
        return 0;
    }

    /** entrega uma tecla ao getch(); fora do getch, na abertura, acelera a animacao */
    void tecla(int c) {
        if (esperandoTecla) teclas.offer(c);
        else if (podeAcelerar) acelerar = true;
    }

    // ------------------------------------------------------------ tela

    final class Tela extends View {
        private final Bitmap bmp = Bitmap.createBitmap(Bgi.LARGURA, Bgi.ALTURA, Bitmap.Config.ARGB_8888);
        private final int[] cores = new int[Bgi.LARGURA * Bgi.ALTURA];
        private final Paint pBmp = new Paint();
        private final Paint pBotao = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint pTexto = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Rect origem = new Rect(0, 0, Bgi.LARGURA, Bgi.ALTURA);
        private final Rect destino = new Rect();
        // botoes: esquerda, direita, fogo, 1, 2, 3
        private final RectF[] botoes = new RectF[6];
        private final String[] rotulos = {"◀", "▶", "FOGO", "1", "2", "3"};
        private final int[] apertado = new int[6];

        Tela(Context c) {
            super(c);
            pBmp.setFilterBitmap(false);
            pTexto.setColor(Color.WHITE);
            pTexto.setTextAlign(Paint.Align.CENTER);
            for (int i = 0; i < 6; i++) botoes[i] = new RectF();
        }

        @Override
        protected void onSizeChanged(int w, int h, int ow, int oh) {
            // area do jogo com a proporcao do monitor CGA (4:3), centralizada
            int gh = h, gw = h * 4 / 3;
            if (gw > w * 70 / 100) {
                gw = w * 70 / 100;
                gh = gw * 3 / 4;
            }
            int gx = (w - gw) / 2, gy = (h - gh) / 2;
            destino.set(gx, gy, gx + gw, gy + gh);
            float lado = Math.min(gx * 0.85f, h * 0.30f);
            float m = (gx - lado) / 2;
            botoes[0].set(m, h - 2.2f * lado, m + lado, h - 1.2f * lado);              // esquerda
            botoes[1].set(m, h - 1.1f * lado, m + lado, h - 0.1f * lado);              // direita
            float xd = gx + gw + m;
            botoes[2].set(xd, h - 1.6f * lado, xd + lado, h - 0.1f * lado);            // fogo
            float t = lado / 3f;
            for (int i = 0; i < 3; i++)
                botoes[3 + i].set(xd + i * t + 2, 0.1f * lado, xd + (i + 1) * t - 2, 0.1f * lado + t);
            pTexto.setTextSize(lado * 0.28f);
        }

        @Override
        protected void onDraw(Canvas c) {
            c.drawColor(Color.BLACK);
            byte[] pix = bgi.pix;
            for (int i = 0; i < cores.length; i++) cores[i] = Bgi.PALETA[pix[i] & 7];
            bmp.setPixels(cores, 0, Bgi.LARGURA, 0, 0, Bgi.LARGURA, Bgi.ALTURA);
            c.drawBitmap(bmp, origem, destino, pBmp);
            for (int i = 0; i < 6; i++) {
                pBotao.setColor(apertado[i] != 0 ? 0xFF8080FF : 0xFF303050);
                c.drawRoundRect(botoes[i], 12, 12, pBotao);
                float ty = botoes[i].centerY() - (pTexto.descent() + pTexto.ascent()) / 2;
                c.drawText(rotulos[i], botoes[i].centerX(), ty, pTexto);
            }
            postInvalidateOnAnimation();
        }

        @Override
        public boolean onTouchEvent(MotionEvent ev) {
            int acao = ev.getActionMasked();
            if (acao == MotionEvent.ACTION_DOWN || acao == MotionEvent.ACTION_POINTER_DOWN) {
                int i = ev.getActionIndex();
                float x = ev.getX(i), y = ev.getY(i);
                if (destino.contains((int) x, (int) y)) tecla(13);
                for (int b = 3; b < 6; b++)
                    if (botoes[b].contains(x, y)) tecla('1' + b - 3);
                if (botoes[2].contains(x, y)) tecla(' ');
            }
            // estado dos botoes que ficam apertados (SHIFT e ALT)
            int bits = 0;
            java.util.Arrays.fill(apertado, 0);
            for (int p = 0; p < ev.getPointerCount(); p++) {
                if ((acao == MotionEvent.ACTION_UP || acao == MotionEvent.ACTION_POINTER_UP
                        || acao == MotionEvent.ACTION_CANCEL) && p == ev.getActionIndex()) continue;
                float x = ev.getX(p), y = ev.getY(p);
                for (int b = 0; b < 6; b++) {
                    if (!botoes[b].contains(x, y)) continue;
                    apertado[b] = 1;
                    if (b == 0) bits |= 2;
                    if (b == 1) bits |= 1;
                    if (b == 2) bits |= 8;
                }
            }
            if (acao == MotionEvent.ACTION_CANCEL) bits = 0;
            estadoToque = bits;
            return true;
        }
    }

    // ------------------------------------------------------------ PC speaker

    /** onda quadrada na frequencia pedida por sound(); 0 = silencio */
    static final class Alto implements Runnable {
        volatile int freq;
        private volatile boolean rodando;
        private Thread t;

        void inicia() {
            rodando = true;
            t = new Thread(this, "speaker");
            t.start();
        }

        void para() {
            rodando = false;
        }

        public void run() {
            int taxa = 22050;
            int min = AudioTrack.getMinBufferSize(taxa, AudioFormat.CHANNEL_OUT_MONO, AudioFormat.ENCODING_PCM_16BIT);
            AudioTrack at = new AudioTrack(AudioManager.STREAM_MUSIC, taxa, AudioFormat.CHANNEL_OUT_MONO,
                    AudioFormat.ENCODING_PCM_16BIT, Math.max(min, 2048), AudioTrack.MODE_STREAM);
            at.play();
            short[] buf = new short[256];
            double fase = 0;
            while (rodando) {
                int f = freq;
                for (int i = 0; i < buf.length; i++) {
                    if (f <= 0) {
                        buf[i] = 0;
                        continue;
                    }
                    fase += (double) f / taxa;
                    if (fase >= 1) fase -= Math.floor(fase);
                    buf[i] = (short) (fase < 0.5 ? 6000 : -6000);
                }
                at.write(buf, 0, buf.length);
            }
            at.stop();
            at.release();
        }
    }
}
