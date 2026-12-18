Configuration : CFG1   marge sur C : 0 %
| Tache | C estime J2 (ms) | C max mesure (ms) | B retenu (ms) | R (ms) | D (ms) | Marge D-R (ms) | Verdict |
| --- | --- | --- | --- | --- | --- | --- | --- |
| T_SECURITE | 0.5 | 0.015 | 0.000 | 0.015 | 10 | 9.985 | OK |
| T_WATCHDOG | 0.2 | 0.002 | 0.000 | 0.018 | 100 | 99.982 | OK |
| T_ACQUISITION | 1.0 | 0.046 | 0.000 | 0.064 | 20 | 19.936 | OK |
| T_CONTROLE | 0.8 | 0.013 | 0.001 | 0.078 | 30 | 29.922 | OK |
| T_CAN_RX | 0.4 | 0.008 | 0.001 | 0.086 | 20 | 19.914 | OK |
| T_CAN_TX | 0.6 | 0.068 | 0.001 | 0.154 | 100 | 99.846 | OK |
| T_CHARGE | 25.0 | 25.002 | 0.001 | 25.194 | 50 | 24.806 | OK |
| T_SUPERVISION | 2.0 | 0.034 | 0.000 | 25.227 | 1000 | 974.773 | OK |
| T_JOURNAL | 1.0 | 0.090 | 0.000 | 25.317 | 500 | 474.683 | OK |

U = 0.505 (50.5 %)
Rappel : un maximum observe n'est pas un WCET garanti (cahier, section 8.2).
