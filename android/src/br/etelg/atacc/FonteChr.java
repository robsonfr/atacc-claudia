package br.etelg.atacc;

/**
 * Fonte vetorial do BGI (arquivos .CHR da Borland: TRIP, GOTH, SANS, LITT).
 *
 * Formato: texto de copyright terminado em 1Ah, tamanho do cabecalho, e no
 * deslocamento indicado: '+', numero de caracteres, primeiro caractere,
 * deslocamento dos tracos, distancias da origem ao topo das maiusculas e
 * ao fim das descendentes, a tabela de deslocamentos e a de larguras.
 * Cada traco ocupa 2 bytes: 7 bits com sinal para x e y, e os bits 7 dos
 * dois bytes formam o comando (10 = mover, 11 = desenhar, 00 = fim).
 */
public final class FonteChr {
    final int primeiro;
    final int quantos;
    final int topo;          // origem ao topo das maiusculas (positivo para cima)
    final int base;          // origem a linha de base
    final int descida;       // origem ao fim das descendentes (negativo)
    final int[] largura;
    final byte[][] tracos;   // por caractere: pares (comando, x, y) em sequencia

    public FonteChr(byte[] d) {
        int z = 0;
        while (d[z] != 0x1A) z++;
        int cab = u16(d, z + 1);
        quantos = u16(d, cab + 1);
        primeiro = d[cab + 4] & 0xFF;
        int desl = u16(d, cab + 5);
        topo = d[cab + 8];
        base = d[cab + 9];
        descida = d[cab + 10];
        largura = new int[quantos];
        tracos = new byte[quantos][];
        int tabDesl = cab + 16;
        int tabLarg = tabDesl + 2 * quantos;
        int inicio = cab + desl;
        for (int c = 0; c < quantos; c++) {
            largura[c] = d[tabLarg + c] & 0xFF;
            int p = inicio + u16(d, tabDesl + 2 * c);
            java.io.ByteArrayOutputStream out = new java.io.ByteArrayOutputStream();
            while (p + 1 < d.length) {
                int b1 = d[p] & 0xFF, b2 = d[p + 1] & 0xFF;
                p += 2;
                int cmd = ((b1 >> 7) << 1) | (b2 >> 7);
                if (cmd == 0) break;
                out.write(cmd);
                out.write(sete(b1));
                out.write(sete(b2));
            }
            tracos[c] = out.toByteArray();
        }
    }

    private static int sete(int b) {
        b &= 0x7F;
        return (b & 0x40) != 0 ? b - 128 : b;
    }

    private static int u16(byte[] d, int i) {
        return (d[i] & 0xFF) | ((d[i + 1] & 0xFF) << 8);
    }

    int indice(char ch) {
        int c = (ch & 0xFF) - primeiro;
        return c >= 0 && c < quantos ? c : -1;
    }
}
