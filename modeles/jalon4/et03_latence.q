// Requetes de verification ET-03 (a lancer avec verifyta et03_latence.xml et03_latence.q)
A[] not Obs.Erreur
A[] (Obs.Danger imply Obs.x <= BORNE)
Obs.Danger --> Obs.Protege
sup{Obs.Danger}: Obs.x
E<> Obs.Protege
A[] not deadlock
A[] (Ctl.EtatSur imply chaud)
// Q8 : la surchauffe est accessible (evite une preuve par vacuite)
E<> Obs.Danger
