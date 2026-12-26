<div align="center">

# 🔥 Fournaise

**Stress test PS4 pour vérifier une console après une réparation** · fat · Slim · Pro

[English](README.md) · [**Français**](README.fr.md) · [Español](README.es.md)

![PlayStation 4](https://img.shields.io/badge/PlayStation_4-fat_Slim_Pro-003791?style=for-the-badge&logo=playstation&logoColor=white)
![Tested on PS4 Slim](https://img.shields.io/badge/tested_on-PS4_Slim-2ea44f?style=for-the-badge)
![GoldHEN](https://img.shields.io/badge/homebrew-GoldHEN-ffb000?style=for-the-badge)

![tech stack](https://skillicons.dev/icons?i=c,cpp,py)

</div>

Homebrew original pour vérifier qu'une PS4 tient la charge après une réparation
(pâte thermique, ventilateur, nettoyage). Il fait travailler le processeur, la puce
graphique et la mémoire en même temps, vérifie chaque résultat, surveille la température
et dit à la fin si la console a tenu.

![Écran de test](docs/preview-test.png)

> **État du projet : confirmé sur une PS4 Slim (firmware 14.02, GoldHEN).** Un test complet de
> 15 minutes est passé sans erreur sur le processeur, la puce graphique et la mémoire. La
> température a été lue via GoldHEN et a plafonné à 82 °C avec un palier stable. Les paquets fat
> et Pro partagent le même code mais n'ont pas encore été lancés sur ces modèles. Les images de
> cette page sont dessinées sur PC avec des valeurs d'exemple. Les retours sur tous les modèles
> sont les bienvenus (issues).

## Téléchargement

Un paquet par modèle, dans [`dist/`](dist) :

| Console | Fichier | Identifiant |
|---|---|---|
| PS4 fat | `stresstest-fat.pkg` | FRNS00001 |
| PS4 Slim | `stresstest-slim.pkg` | FRNS00002 |
| PS4 Pro | `stresstest-pro.pkg` | FRNS00003 |

Les trois partagent le même code et s'adaptent seuls à la console. Ce qui change :
l'identifiant, le titre et le modèle affiché. Un avertissement apparaît si un paquet Pro
tourne sur un autre modèle, ou l'inverse.

Il faut une console capable de lancer des homebrews. Sur une console en firmware
d'origine, le paquet ne s'installe pas. Si une version plus ancienne est installée,
supprime-la d'abord.

## Langues

L'interface existe en anglais, français et espagnol. Elle suit la langue système de la
console (anglais pour toute autre langue), et **Triangle** la change depuis le menu.
Le rapport est écrit dans la langue choisie au lancement du test.

## Utilisation

1. Branche une clé USB (FAT32 ou exFAT) pour récupérer le rapport. Sans clé, il est écrit dans `/data/fournaise/`.
2. Lance l'appli et choisis :
   - **Haut / Bas** : test complet, processeur seul, puce graphique seule, mémoire seule
   - **Gauche / Droite** : durée (5, 15, 30 ou 60 minutes)
   - **L1 / R1** : seuil d'arrêt en température
   - **Triangle** : langue
   - **Carré** : diagnostic (capteurs, journal de démarrage)
   - **X** : lancer
3. Pendant le test, **O** l'arrête. Pour quitter l'appli : bouton PS.
4. L'écran final affiche le verdict, la raison, et le chemin du rapport.

| Verdict | Signification |
|---|---|
| **RÉUSSI** | durée complète tenue, aucune erreur, température sous le seuil |
| **PARTIEL** | aucune erreur, mais une partie n'a pas pu être testée ; l'écran dit laquelle |
| **ÉCHEC** | résultat faux, puce qui ne répond plus, ou température au seuil |
| **INTERROMPU** | arrêté à la main, aucune erreur jusque-là |

![Menu](docs/preview-menu.png)

## Ce qui est testé

| Partie | Méthode | Échec si |
|---|---|---|
| Processeur | un fil par cœur laissé aux applis (6 ou 7) : calculs entiers et flottants comparés à une valeur de référence | un résultat diffère |
| Mémoire | jusqu'à 4 Go écrits puis relus avec trois motifs (adresse, complément, pseudo-aléatoire) | un mot relu diffère |
| Puce graphique | lots de calculs qui occupent toutes les unités, chaque résultat comparé à celui du processeur | un résultat diffère, ou la puce ne répond plus pendant 5 secondes |
| Température | lecture chaque seconde, courbe à l'écran | deux lectures de suite atteignent le seuil |

La vitesse graphique (GFLOPS) est un bon point de comparaison entre deux consoles du même
modèle, ou entre avant et après une réparation. Le maximum théorique est d'environ 1 840 sur
fat et Slim, 4 200 sur Pro.

## Lecture de la température

Le système peut refuser de donner la température à une appli ordinaire. Dans ce cas,
Fournaise demande des droits étendus à GoldHEN, par l'appel documenté dans son
[SDK de plugins](https://github.com/GoldHEN/GoldHEN_Plugins_SDK), et ne s'en sert que pour
lire les capteurs. Sans lecture, l'arrêt automatique ne fonctionne pas (c'est affiché au
menu) et le verdict est au mieux **PARTIEL**, sauf pour le test mémoire seul.

## Fichiers écrits

- `fournaise/boot.log` : étapes du démarrage, affichées aussi sur l'écran de diagnostic. À joindre à une issue, ou une photo de cet écran.
- `fournaise/fournaise_<modèle>_<date>.txt` : une ligne toutes les 10 secondes (température, vitesse graphique, erreurs).
  Chaque ligne est écrite sur le disque tout de suite : si la console se coupe toute seule, la dernière ligne donne la température juste avant.

## Limites connues

- Le seuil par défaut (85 °C) est un point de départ prudent, pas une valeur constructeur. À étalonner sur une console saine du même modèle.
- Le test mémoire couvre ce que le système laisse à une appli (jusqu'à 4 Go), pas les 8 Go.
- La charge graphique teste les unités de calcul, pas les parties qui dessinent les images ou décodent la vidéo.
- fat et Slim ne se distinguent pas par logiciel. Seul le matériel Pro est détecté.

## Compiler

Prérequis : clang, lld, llvm (pour `llvm-mc`), make, Python 3 avec Pillow et numpy, et la
[toolchain OpenOrbis](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) (v0.5.2).

```sh
export OO_PS4_TOOLCHAIN=/chemin/vers/OpenOrbis/PS4Toolchain
make test     # tests sur PC, avec une puce graphique simulée
make all3     # produit dist/stresstest-fat.pkg, -slim.pkg et -pro.pkg
```

Sur une distribution récente, l'outil d'empaquetage de la toolchain a besoin d'OpenSSL 1.1
et de `DOTNET_SYSTEM_GLOBALIZATION_INVARIANT=1`.

### Organisation du code

| Fichier | Rôle |
|---|---|
| `src/app.cpp` | menu, déroulement du test, écrans, verdict |
| `src/lang.cpp` | textes de l'interface (anglais, français, espagnol) |
| `src/stress.cpp` | charges processeur et mémoire avec vérification |
| `src/gpu.cpp` | charge graphique : calibrage, vérification, vitesse |
| `src/burn.s` | le programme exécuté par la puce graphique |
| `src/gpudrv_ps4.cpp` | confie les lots au pilote graphique |
| `src/platform_ps4.cpp` | capteurs, droits, cœurs, blocs mémoire |
| `src/video_ps4.cpp` | sortie écran |
| `src/canvas.cpp` | dessin de l'interface (texte, panneaux, courbe) |
| `src/report.cpp`, `src/bootlog.cpp` | rapport et journal de démarrage |
| `src/profile.h` | réglages par modèle |
| `host/` | tests sur PC, avec une puce graphique qu'on peut faire échouer, et images du README |
| `tools/` | génération de la police, de l'icône, de la valeur de référence et du programme graphique |

## Crédits

- [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) : compilation, empaquetage et modules `libc.prx`, `libSceFios2.prx`, `right.sprx` inclus dans les paquets.
- Police DejaVu Sans Mono Bold, intégrée dans `src/font_data.h`.

Ce projet n'est pas affilié à Sony Interactive Entertainment. « PlayStation » et « PS4 »
sont des marques de leur propriétaire. Il ne contient aucun code ni fichier de Sony et ne
sert qu'à lancer un test de charge.
