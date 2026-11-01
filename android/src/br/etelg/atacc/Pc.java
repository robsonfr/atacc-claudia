package br.etelg.atacc;

/** O que o jogo usa do PC/DOS alem do BGI: relogio, teclado e PC speaker. */
public interface Pc {
    /** delay(ms) do Turbo C */
    void delay(int ms);

    /** getch(): espera uma tecla e devolve o codigo ASCII (3 = Ctrl-C) */
    int getch();

    /** peekb(0x40, 0x17): 1 = SHIFT direito, 2 = SHIFT esquerdo, 8 = ALT */
    int estadoTeclado();

    void sound(int hz);

    void nosound();

    /** gets(): le o nome do recordista */
    String gets();

    /** time(NULL), em segundos */
    long time();

    /** a abertura pode ser acelerada pelo jogador (so no Android) */
    void podeAcelerar(boolean sim);

    /** Ctrl-C: closegraph() + exit(0) */
    void sair();
}
