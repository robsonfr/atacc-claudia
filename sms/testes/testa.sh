#!/bin/bash
# Testes automaticos no MAME (precisa de "make" antes e de um X, ex. Xvfb :99)
cd "$(dirname "$0")"
F=0
ok() { if eval "$2"; then echo "OK      $1"; else echo "FALHOU  $1"; F=1; fi; }

# do DOS ao jogo: botao 1 no DOS, botao 2 pula a abertura, titulo,
# personagens, velocidade media, dificuldade (facil ou dificil), instrucoes
NAV="400:d1 410:u1 450:d2 458:u2 520:d1 528:u1 600:d1 608:u1 680:d1 688:u1 740:d1 748:u1"
FACIL="$NAV 820:d1 828:u1 900:d1 908:u1"
DIFICIL="$NAV 800:dD 806:uD 820:d1 828:u1 900:d1 908:u1"

echo "1. O robo destroi os 50 inimigos (TELE: a nave vai para baixo do inimigo)"
R=$(TELE=1 ./joga.sh "$FACIL 7000:snap" 960 7000 | grep -v "^Q1 ")
ok "jogo comeca com 5 vidas, score 0 e recorde 5000" 'echo "$R" | grep -q "score=0 lives=5 count=0 record=5000"'
ok "cada inimigo vale 100" 'echo "$R" | grep -q "score=100 lives=5 count=1"'
ok "50 inimigos" 'echo "$R" | grep -q "count=50"'
ok "recorde acompanha o score" 'echo "$R" | tail -1 | awk "{split(\$2,a,\"=\"); split(\$5,b,\"=\"); exit !(a[2]==b[2] && a[2]>5000)}"'
cp fotos/0000.png parabens.png 2>/dev/null

echo "2. Recorde: PARABENS, nome com o seletor de letras e recomeco"
R=$(NOME=1 TELE=1 ./joga.sh "$FACIL 1000:wenemy_count=31 1000:Wscore=12340 1250:dD 1256:uD 1270:dR 1276:uR 1290:dD 1296:uD 1310:dD 1316:uD 1330:dR 1336:uR 1350:dU 1356:uU 1380:d1 1388:u1 1460:d1 1468:u1 1540:snap" 960 1150)
ok "recorde 12440 com o nome HI durante o jogo" 'echo "$R" | grep -q "record=12440"'
ok "nome digitado: BC@" 'echo "$R" | grep -q "nome.*BC@"'
ok "volta ao menu de velocidade com o recorde" 'echo "$R" | grep "^Q" | tail -1 | grep -q "record=12440"'

echo "3. Modo dificil sem atirar: o inimigo atira e as vidas acabam"
R=$(NOFIRE=1 TELE=1 ./joga.sh "$DIFICIL 2600:snap" 960 2600)
ok "as vidas chegam a zero" 'echo "$R" | grep -q "lives=0"'
ok "nenhum ponto" '! echo "$R" | grep -v "^Q1 " | grep -q "score=[1-9]"'
cp fotos/0000.png gameover.png 2>/dev/null

exit $F
