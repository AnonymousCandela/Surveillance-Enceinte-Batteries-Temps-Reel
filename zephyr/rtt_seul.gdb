# rtt_seul.gdb - Ouvre la console RTT de la carte A SANS recharger ni redemarrer
# la carte : le programme tourne deja depuis la memoire flash.
# GDB se ferme a la fin ; la console reste ouverte (port 9090).
# Utilisation (dossier zephyr) :
#   & $GDB -batch ".\build_can\zephyr\zephyr.elf" -x rtt_seul.gdb
# Le fichier .elf doit etre celui du programme charge sur la carte.

target extended-remote localhost:3333
eval "monitor rtt setup 0x%x 0x1000 \"SEGGER RTT\"", &_SEGGER_RTT
monitor rtt start
monitor rtt server start 9090 0
monitor resume
detach
