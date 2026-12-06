#!/bin/bash
# Roda o atacc.sms no MAME (driver sg1000m3, o Mark III, que nao precisa de
# BIOS) com um roteiro de botoes e, opcionalmente, o robo que joga.
#
#   joga.sh "roteiro" [BOT_INI BOT_FIM]
#
# roteiro: "quadro:acao ...", com as acoes
#   d<b>/u<b>  segura/solta o botao b (1, 2, U, D, L, R; P = Pause do console)
#   snap       foto da tela (em testes/fotos/NNNN.png)
#   w<var>=<hex>  escreve um byte numa variavel do jogo (nome do .map)
#   W<var>=<dec>  escreve 32 bits
# Variaveis de ambiente: TELE=1 (o robo leva a nave para baixo do inimigo),
# NOFIRE=1 (o robo nao atira), NOME=1 (mostra o nome do recorde).
# Imprime uma linha "Q<quadro> score=... lives=... count=... record=..."
# sempre que algum desses valores muda.
cd "$(dirname "$0")"
ROM=../atacc.sms
MAP=../build/atacc.map
D=fotos; rm -rf $D; mkdir -p $D
E=""
for n in score record lives enemy_count ship_x enemy_x enemy_y r_name; do
  a=$(grep -E " _$n\b" $MAP | awk '{print $1}' | sed 's/^0000//'); E="$E $n=$a"
done
[ -z "$DISPLAY" ] && export DISPLAY=:99
MAME=${MAME:-$(command -v mame || echo /usr/games/mame)}
ENDS="$E" ROTEIRO="$1" BOT_INI=${2:-0} BOT_FIM=${3:-0} timeout 900 $MAME sg1000m3 -cart $ROM \
  -nothrottle -video soft -window -sound none -skip_gameinfo -snapshot_directory $D -snapname "%i" \
  -seconds_to_run 900 -autoboot_script robo.lua 2>&1 | grep -E "^(Q|nome)"
