# charger_seul.gdb - Charge le programme sur A, le relance, puis ouvre le RTT (port 9090).
# Utilise par demarrer.ps1 avec l'option -Charger.
target extended-remote localhost:3333
monitor reset halt
load
monitor resume
monitor sleep 1500
eval "monitor rtt setup 0x%x 0x1000 \"SEGGER RTT\"", &_SEGGER_RTT
monitor rtt start
monitor rtt server start 9090 0
detach
