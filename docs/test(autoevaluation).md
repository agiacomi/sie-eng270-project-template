Test modèle SIR sur réseau cumulé ( tournent avec beta par defaut = 0.0015)

Test 1 : sans transmission 
Commande : ".\bin\sir.exe --beta 0"
Attendu : personne transmet maladie, slmt patient 0 infecté
Résultat : Moyenne sur 1 simulation(s) : part finale = 0.003 | pic = 1.0
OK

Test 2 : reproductibilité, même graine (même suite de tirage)  
Commande :".\bin\sir.exe --repetitions 100" exécuté 2 fois
Attendu : Même résultat car même suite de tirage
Résultat 1 : Moyenne sur 100 simulation(s) : part finale = 0.036 | pic = 4.2
Résultat 2 :Moyenne sur 100 simulation(s) : part finale = 0.036 | pic = 4.2
OK

Test 3 :changement du hasard, graine différente (autre suite de tirage) 
Commande : ".\bin\sir.exe --repetitions 100 --graine 2" à comparer avec test 2
Attendu : résultat différent mais mm ordre de grandeur
Résultat : Moyenne sur 100 simulation(s) : part finale = 0.040 | pic = 4.8
OK

Test 4 :pas de temps, fréquence de la mise à jour(bcp de simulations car sont très variable d'une à l'autre, s'éteignent ou explosent) but : valider pas = 1h
Commande 1 : ".\bin\sir.exe --beta 0.003 --repetitions 2000 --pas 1"
Commande 2 : ".\bin\sir.exe --beta 0.003 --repetitions 2000 --pas 0.25"
Attendu : moyenne proche, part finale petit écart pour valider 1h
Résultat 1 : Moyenne sur 2000 simulation(s) : part finale = 0.219 | pic = 17.1
Résultat 2 : Moyenne sur 2000 simulation(s) : part finale = 0.214 | pic = 17.0
OK ,pas = 1h suffit 

Test 5 : effet de beta
Commande 1 : ".\bin\sir.exe --beta 0.003 --repetitions 200"
Commande 2 : ".\bin\sir.exe --beta 0.006 --repetitions 200"
Attendu : plus beta est grand, plus la part finale et le pic augmentent
Résultat 1 : Moyenne sur 200 simulation(s) : part finale = 0.202 | pic = 16.2
Résultat 2 : Moyenne sur 200 simulation(s) : part finale = 0.640 | pic = 66.9
OK

Test 6 : calibrer beta à partir de R0 (trouver pour quel beta R0 = 1.5, maladie de référence)
Commande : ".\bin\sir.exe --beta 0.0023 --r0 2000"
Attendu : R0 = 1.5
Résultat : R0 mesure sur 2000 essais : 1.512 (beta = 0.0023, duree = 4 j)
OK proche de 1.5 (maladie de référence : grippe) beta retenu : 0,0023 (R0 mesuré à ±0,1 près)
Aller plus loin et calibrer pour maladie plus ou moin contagieuse, "faible et forte":
maladie faible :
Commande : .\bin\sir.exe --beta 0.0019 --r0 2000
Résultat : R0 mesure sur 2000 essais : 1.361 (beta = 0.0019, duree = 4 j)
maladie forte :  
Commande : .\bin\sir.exe --beta 0.003 --r0 2000
Résultat : R0 mesure sur 2000 essais : 1.823 (beta = 0.003, duree = 4 j)

Conclusion : faible β = 0,0019 (R0 = 1,36), moyenne β = 0,0023 (R0 = 1,51), forte β = 0,003 (R0 = 1,82)










Test SIR réseau temporel (ajout du réseau temporel dans sir.c , semaine en boucle et début épidémie tiré au hasard ds la semaine) tournent avec valeur par défaut beta = 0.0015

Test 1 : sans transmission
Commande : .\bin\sir.exe --reseau temporel --beta 0 
Attendu : personne transmet maladie, slmt patient 0 infecté
Résultat : Moyenne sur 1 simulation(s) : part finale = 0.003 | pic = 1.0
OK

Test 2 : reproductibilité 
Commande : .\bin\sir.exe --reseau temporel --repetitions 100, exécuté 2x
Attendu : mm résultat
Résultat 1 : Moyenne sur 100 simulation(s) : part finale = 0.033 | pic = 4.1
Résultat 2 : Moyenne sur 100 simulation(s) : part finale = 0.033 | pic = 4.1
OK

Test 3 : graine différente, résultat différent
Commande : .\bin\sir.exe --reseau temporel --repetitions 100 --graine 2
Résultat : Moyenne sur 100 simulation(s) : part finale = 0.033 | pic = 4.2
OK, pic passe de 4.1 à 4.2

Test 4 : pas de temps 
Commande : .\bin\sir.exe --reseau temporel --repetitions 2000 --pas 1 et une autre fois avec --pas 0.25
Attendu : résultat proche
Résultat 1 : Moyenne sur 2000 simulation(s) : part finale = 0.028 | pic = 3.8
Résultat 2 : Moyenne sur 2000 simulation(s) : part finale = 0.028 | pic = 3.9
OK





Test vaccination SIR réseau cumulé et temporel

Test 1 : le cumulé est cohérent après avoir ajouté la vaccination et le temporel
Commande : .\bin\sir.exe --beta 0.0023 --repetitions 1000 --strategie aucune
Résultat : Moyenne sur 1000 simulation(s) : part finale = 0.099 | pic = 9.0
Epidemies (>= 5% infectes) : 375 sur 1000 | part moyenne quand l'epidemie demarre = 0.251
OK


Test 2 : les vaccination réduise l'épidémie (réseau cumulé, 0.2 fraction vacciné, beta 0.0023, 1000 simulation, tester toute les stratégies )
Attendu : toute les stratégie sont mieux que "aucune"
Résultat (part finale) : aucune= 0.099, hasard = 0.034, connaissances = 0.029, connectes = 0.014
OK

Test 3 : vaccination réduise épidémie (réseau temporel, 0.2 fraction vacciné, beta 0.0023, 1000 simulation, tester toute les stratégies)
Attendu : toute les stratégie sont mieux que "aucune"
Résultat (part finale) : aucune = 0.093, hasard = 0.035, connaissances = 0.026, connecte = 0.014
OK (mm classement que cumulé)

Test 4 : 90% de vacciné , part finale proche de 0
Commande : .\bin\sir.exe --beta 0.0023 --repetitions 200 --strategie hasard --fraction 0.9
Résultat : Moyenne sur 200 simulation(s) : part finale = 0.004 | pic = 1.1
Epidemies (>= 5% infectes) : 0 sur 200
OK


Test 5 : Vérification de l'écart entre cumulé et temporel (réel ou bruit), 10 000 simulations

Commande : .\bin\sir.exe --beta 0.003 --repetitions 10000 --reseau cumule
Résultat : Moyenne sur 10000 simulation(s) : part finale = 0.222 | pic = 17.2
Epidemies (>= 5% infectes) : 4985 sur 10000 | part moyenne quand l'epidemie demarre = 0.439

Commande .\bin\sir.exe --beta 0.003 --repetitions 10000 --reseau temporel
Résultat : Moyenne sur 10000 simulation(s) : part finale = 0.197 | pic = 15.7
Epidemies (>= 5% infectes) : 4695 sur 10000 | part moyenne quand l'epidemie demarre = 0.412

Commande : .\bin\sir.exe --beta 0.0023 --repetitions 10000 --reseau cumule
Résultat : Moyenne sur 10000 simulation(s) : part finale = 0.102 | pic = 9.1
Epidemies (>= 5% infectes) : 3785 sur 10000 | part moyenne quand l'epidemie demarre = 0.256

Commande : .\bin\sir.exe --beta 0.0023 --repetitions 10000 --reseau temporel
Résultat : Moyenne sur 10000 simulation(s) : part finale = 0.091 | pic = 8.6
Epidemies (>= 5% infectes) : 3588 sur 10000 | part moyenne quand l'epidemie demarre = 0.240

Conclusion : écart réel (avec 10 000 simulations, l'incertitude sur la moyenne ou l'écart est moindre) que ce soit pour beta = 0,003 ou 0,0023, les deux écart valent environ -11%