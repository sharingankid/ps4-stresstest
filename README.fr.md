[English](README.md) · **Français** · [Español](README.es.md)

# Fournaise : stress test PS4 (fat, Slim, Pro)

Homebrew original pour vérifier qu'une PS4 tient la charge après une réparation
(pâte thermique, ventilateur, nettoyage). Il fait travailler le processeur, la puce
graphique et la mémoire en même temps, surveille la température et dit à la fin si la
console a tenu.

![Écran de test](docs/preview-test.png)

> **État du projet : testé sur une PS4 Slim.** Les paquets fat et Pro n'ont pas encore été
> lancés sur une vraie console. Les images de cette page viennent d'un rendu logiciel sur PC,
> pas d'une capture PS4. Les retours sur les autres modèles sont les bienvenus (issues).

## Téléchargement

Un paquet par modèle, dans [`dist/`](dist) :

| Console | Fichier | Identifiant |
|---|---|---|
| PS4 fat | `stresstest-fat.pkg` | FRNS00001 |
| PS4 Slim | `stresstest-slim.pkg` | FRNS00002 |
| PS4 Pro | `stresstest-pro.pkg` | FRNS00003 |

Les trois partagent le même code. Ce qui change : l'identifiant, le titre, la charge
graphique de départ et la taille du bloc mémoire testé (1,5 Go sur Pro, 1 Go sinon).

Il faut une console capable de lancer des homebrews. Sur une console en firmware
d'origine, le paquet ne s'installe pas.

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
   - **X** : lancer
3. Pendant le test, **O** l'arrête. Pour quitter l'appli : bouton PS.
4. L'écran final affiche **RÉUSSI**, **ÉCHEC** ou **INTERROMPU**, la raison, et le chemin du rapport.

![Menu](docs/preview-menu.png)

## Ce qui est testé

| Partie | Méthode | Échec si |
|---|---|---|
| Processeur | 8 fils (7 si la puce graphique est chargée aussi) : calculs entiers et flottants comparés à une valeur de référence | un résultat diffère |
| Mémoire | bloc écrit puis relu avec trois motifs (adresse, complément, pseudo-aléatoire) | un mot relu diffère |
| Puce graphique | plans translucides empilés en plein écran ; leur nombre s'ajuste pour rester entre 25 et 33 images/s | la bibliothèque graphique signale une erreur |
| Température | lecture chaque seconde, courbe à l'écran | deux lectures de suite au-dessus du seuil |

Le nombre de couches graphiques tenu est un bon point de comparaison entre deux consoles
du même modèle, ou entre avant et après une réparation.

## Fichiers écrits

- `fournaise/boot.log` : étapes du démarrage. À joindre à une issue si l'écran reste noir ou si le menu affiche « GPU : indisponible ».
- `fournaise/fournaise_<modèle>_<date>.txt` : une ligne toutes les 10 secondes (température, images/s, charge, erreurs).
  Chaque ligne est écrite sur le disque tout de suite : si la console se coupe toute seule, la dernière ligne donne la température juste avant.

## Limites connues

- Le seuil par défaut (85 °C) est un point de départ prudent, pas une valeur constructeur. À étalonner sur une console saine du même modèle.
- Le test mémoire est partiel (1 à 1,5 Go), pas les 8 Go.
- La charge graphique passe par la bibliothèque OpenGL ES de la console et ses shaders précompilés. Si elle ne démarre pas, l'appli bascule sur un affichage de secours : processeur et mémoire seulement.
- fat et Slim ne se distinguent pas par logiciel. Seul le matériel Pro est détecté, avec un avertissement si le paquet ne correspond pas.
- Si la température est illisible, l'arrêt automatique ne fonctionne pas (c'est affiché au menu).

## Compiler

Prérequis : clang, lld, make, Python 3 avec Pillow et numpy, et la
[toolchain OpenOrbis](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) (v0.5.2).

```sh
export OO_PS4_TOOLCHAIN=/chemin/vers/OpenOrbis/PS4Toolchain
make test     # tests de la logique sur PC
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
| `src/gfx.cpp` | rendu et charge graphique |
| `src/swvideo.cpp` | affichage de secours et journal de démarrage |
| `src/canvas.cpp` | dessin de l'interface (texte, panneaux, courbe) |
| `src/report.cpp` | rapport sur USB ou `/data` |
| `src/profile.h` | réglages par modèle |
| `host/` | tests sur PC et aperçu du rendu sans console |
| `tools/` | génération de la police, des visuels et de la valeur de référence |

Pour remplacer un visuel, dépose un fichier `sprite3.bin` dans `assets_override/`
(format : `FSPR`, largeur et hauteur en uint32, puis pixels RGBA prémultipliés).

## Crédits

- [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) : compilation, empaquetage et modules `libc.prx`, `libSceFios2.prx`, `right.sprx` inclus dans les paquets.
- Police DejaVu Sans Mono Bold, intégrée dans `src/font_data.h`.

Ce projet n'est pas affilié à Sony Interactive Entertainment. « PlayStation » et « PS4 »
sont des marques de leur propriétaire. Il ne contient aucun code ni fichier de Sony et ne
sert qu'à lancer un test de charge.
