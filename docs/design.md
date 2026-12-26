# Fournaise : notes de conception

**But.** Faire chauffer une PS4 (fat, Slim, Pro) capable de lancer des homebrews après une
réparation (pâte thermique, ventilateur, nettoyage) et dire si elle tient : pas d'erreur
de calcul, pas d'erreur mémoire, température sous un seuil, pas de plantage.

**Périmètre.** Consoles ouvertes aux homebrews uniquement. Trois .pkg distincts : fat,
Slim, Pro.

## Affichage et charge graphique

1. *Rendu logiciel seul* : simple et sûr, mais ne charge pas la puce graphique, première
   source de chaleur.
2. *OpenGL ES (Piglet) avec les shaders précompilés du système* (versions 1.00 et 1.01) :
   la bibliothèque ne démarrait pas sur la PS4 Slim essayée. Abandonné.
3. *Calculs envoyés directement au pilote graphique* (retenu depuis la 1.02). Le programme
   exécuté par la puce (`src/burn.s`) est écrit pour elle et ne dépend d'aucune bibliothèque
   ni d'aucun shader du système.

L'interface est dessinée par le processeur, séparément de la charge : l'écran reste lisible
quoi qu'il arrive à la puce graphique.

**Le programme graphique.** 5760 groupes de 64 voies ; chaque voie déroule 16 suites
`x = 1.9 - x*x`, qui restent bornées et amplifient la moindre erreur, puis en tire une somme
de contrôle. Tous les groupes doivent donner les 64 mêmes valeurs, calculées aussi par le
processeur. Un lot dure environ 12 ms (longueur trouvée au démarrage du test) et deux lots
sont toujours en file, pour que la puce ne s'arrête pas. Quatre graines tournent, pour
repérer un résultat resté de la fois d'avant. Un résultat faux est relu 5 ms plus tard avant
d'être compté : il pouvait être en retard et non faux.

## Fils d'exécution

La console ne reprend jamais un cœur à un fil occupé de même priorité. En 1.01, huit fils de
calcul à la priorité de l'affichage figeaient l'écran. Depuis la 1.02 : un fil de charge par
cœur, à la priorité la plus basse ; affichage et charge graphique au-dessus.
`host/test_sched.cpp` rejoue cette règle sur PC et échoue sans cette correction.

## Mémoire

Le tas d'une application est limité à environ 450 Mo. Le test mémoire passe par la mémoire
directe, comme les jeux : jusqu'à 4 Go, par blocs de 32 Mo.

## Température

Lue par `sceKernelGetCpuTemperature` et `sceKernelGetSocSensorTemperature`. En cas de refus,
des droits étendus sont demandés à GoldHEN, une seule fois, au démarrage. Le signal que le
système envoie quand l'appel n'existe pas est ignoré pendant la demande.

## Verdict

RÉUSSI demande que tout ce qui devait être testé l'ait été. Une charge qui n'a pas démarré
ou une température jamais lue donne PARTIEL. Les compteurs sont relus une fois les charges
arrêtées, pour ne pas manquer une erreur ou un blocage des dernières secondes.

Le journal est écrit toutes les 10 s sur USB (sinon /data), pour garder une trace même si la
console se coupe. Seuil par défaut 85 °C, à étalonner sur une console saine.

## État

- 1.01 : lancée sur une PS4 Slim, écran figé pendant le test, pas de charge graphique,
  température illisible.
- 1.02 : écran et charge graphique corrigés, vérifiés sur PC et émulateur.
- 1.03 : première tentative de lecture de la température.
- 1.04 : lecture de la température corrigée (droits demandés à GoldHEN dans le bon ordre).
  Confirmée sur une PS4 Slim (firmware 14.02, GoldHEN) : test complet de 15 min sans erreur,
  82 °C max, palier stable. fat et Pro pas encore lancés sur ces modèles.
