# demarrer.ps1 - Demarre tout en une commande, SANS compiler ni recharger :
#   0) arret des anciens arduino-debug restes sur les cartes ;
#   1) redirections adb des deux cartes ;
#   2) arduino-debug de A et de B dans deux fenetres (a laisser ouvertes) ;
#   3) ouverture des consoles RTT, sans redemarrer les cartes (gdb se ferme tout seul) ;
#   4) console de B dans une nouvelle fenetre, console de A dans cette fenetre.
#
# Utilisation (racine du projet, terminal initialise comme d'habitude pour $GDB) :
#   .\demarrer.ps1 <numero_A> <numero_B> [CFG0|CFG1|CFG2]
# Pour CHANGER le programme de A (ex. passer a CFG1, puis revenir a CFG0) :
#   .\demarrer.ps1 -Config CFG1 -Charger     (charge build_cfg1_can)
#   .\demarrer.ps1 -Config CFG0 -Charger     (recharge build_can)
#   .\demarrer.ps1 -Config DEMO -Charger     (charge build_demo : CAN + supervision Linux)
# Les numeros des cartes sont donnes par : adb devices
# Ils sont retenus dans cartes.txt : les fois suivantes, .\demarrer.ps1 suffit.

param([string]$A, [string]$B, [string]$Config = "CFG0", [switch]$Charger)

$racine = $PSScriptRoot
$fichierCartes = Join-Path $racine "cartes.txt"
if (-not $A -or -not $B) {
    if (Test-Path $fichierCartes) {
        $A, $B = (Get-Content $fichierCartes)[0..1]
    } else {
        Write-Host "Donner les numeros : .\demarrer.ps1 <numero_A> <numero_B>  (voir : adb devices)"
        exit 1
    }
}
Set-Content $fichierCartes @($A, $B)
if (-not $GDB) { $GDB = "C:\ProgramData\UQO\Zephyr\SDK\gnu\arm-zephyr-eabi\bin\arm-zephyr-eabi-gdb.exe" }
if (-not (Test-Path $GDB)) { Write-Host "GDB introuvable ($GDB) : initialiser le terminal comme d'habitude."; exit 1 }

$date = Get-Date -Format "yyyy-MM-dd"
$elfA = Join-Path $racine "zephyr\build_can\zephyr\zephyr.elf"
if ($Config -eq "CFG1") { $elfA = Join-Path $racine "zephyr\build_cfg1_can\zephyr\zephyr.elf" }
if ($Config -eq "DEMO") { $elfA = Join-Path $racine "zephyr\build_demo\zephyr\zephyr.elf" }
if (-not (Test-Path $elfA)) { Write-Host "Programme introuvable : $elfA (compiler d'abord)"; exit 1 }
$elfB = Join-Path $racine "can\noeud_B_projet\build\zephyr\zephyr.elf"

Write-Host "0) Arret des anciens debogueurs restes sur les cartes"
adb -s $A shell pkill openocd 2>$null
adb -s $B shell pkill openocd 2>$null
Start-Sleep -Seconds 2

Write-Host "1) Redirections adb"
adb -s $A forward --remove-all
adb -s $B forward --remove-all
adb -s $A forward tcp:3333 tcp:3333
adb -s $A forward tcp:9090 tcp:9090
adb -s $B forward tcp:3334 tcp:3333
adb -s $B forward tcp:9091 tcp:9090

Write-Host "2) arduino-debug de A et de B (deux fenetres a laisser ouvertes)"
Start-Process powershell -ArgumentList "-NoExit", "-Command", "`$host.UI.RawUI.WindowTitle='DEBUG A'; adb -s $A shell arduino-debug"
Start-Process powershell -ArgumentList "-NoExit", "-Command", "`$host.UI.RawUI.WindowTitle='DEBUG B'; adb -s $B shell arduino-debug"
Start-Sleep -Seconds 6

Write-Host "3) Ouverture des consoles RTT (B puis A)"
& $GDB -batch $elfB -x (Join-Path $racine "can\noeud_B_projet\outils\rtt_seul_B.gdb")
if ($Charger) {
    Write-Host "   Chargement de $elfA sur A"
    & $GDB -batch $elfA -x (Join-Path $racine "zephyr\charger_seul.gdb")
} else {
    & $GDB -batch $elfA -x (Join-Path $racine "zephyr\rtt_seul.gdb")
}

Write-Host "4) Consoles"
$consoleB = "python .\can\noeud_B_projet\outils\console_rtt.py 9091 .\can\noeud_B_projet\console_B_$date.txt"
Start-Process powershell -WorkingDirectory $racine -ArgumentList "-NoExit", "-Command", "`$host.UI.RawUI.WindowTitle='CONSOLE B'; $consoleB"
Set-Location $racine
python .\tests\analyse\console_rtt.py .\donnees_brutes\console_A_${Config}_$date.txt
