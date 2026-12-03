# charger_B.gdb - Charge le programme du NOEUD B et ouvre sa console RTT.
# Prerequis (voir LIRE_MOI.txt) :
#   adb -s $SERIAL_B forward tcp:3334 tcp:3333
#   adb -s $SERIAL_B forward tcp:9091 tcp:9090
#   et, dans un autre terminal : adb -s $SERIAL_B shell arduino-debug
# Utilisation, depuis le dossier du programme du noeud B :
#   & $GDB ".\build\zephyr\zephyr.elf" -x <chemin>\outils\charger_B.gdb

target extended-remote localhost:3334
monitor reset halt
info files
load
tbreak main
continue
eval "monitor rtt setup 0x%x 0x1000 \"SEGGER RTT\"", &_SEGGER_RTT
monitor rtt start
monitor rtt server start 9090 0
echo \n>>> NOEUD B arrete au debut de main. Console RTT : python console_rtt.py 9091 <fichier.txt>\n
echo >>> Puis taper : continue\n
