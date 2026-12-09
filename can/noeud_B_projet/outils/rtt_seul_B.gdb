# rtt_seul_B.gdb - Ouvre la console RTT du noeud B SANS recharger ni redemarrer.
# GDB se ferme a la fin ; la console reste ouverte (port 9091 sur le poste).
# Utilisation (dossier can\noeud_B_projet) :
#   & $GDB -batch ".\build\zephyr\zephyr.elf" -x outils\rtt_seul_B.gdb

target extended-remote localhost:3334
eval "monitor rtt setup 0x%x 0x1000 \"SEGGER RTT\"", &_SEGGER_RTT
monitor rtt start
monitor rtt server start 9090 0
monitor resume
detach
