# charger_rtt.gdb - Charge le programme sur la carte et ouvre la console RTT (port 9090).
# Prerequis : Terminal B ouvert avec "adb forward tcp:3333 tcp:3333" puis "adb shell arduino-debug".
# Utilisation (Terminal A, depuis le dossier zephyr du projet) :
#   & $GDB ".\build_nominal\zephyr\zephyr.elf" -x charger_rtt.gdb
# Si une ligne echoue, refaire les commandes a la main.

target extended-remote localhost:3333
monitor reset halt
info files
load
tbreak main
continue
# Adresse RTT du build courant (equivalent de p/x &_SEGGER_RTT + copie manuelle)
p/x &_SEGGER_RTT
eval "monitor rtt setup 0x%x 0x1000 \"SEGGER RTT\"", &_SEGGER_RTT
monitor rtt start
monitor rtt server start 9090 0
echo \n>>> RTT pret sur le port 9090. Lancer console_rtt.py dans le Terminal C, puis taper : continue\n
