<div align="center">

# 🔥 Fournaise

**PS4 stress test for checking a console after a repair** · fat · Slim · Pro

![PlayStation 4](https://img.shields.io/badge/PlayStation_4-fat_Slim_Pro-003791?style=for-the-badge&logo=playstation&logoColor=white)
![Tested on PS4 Slim](https://img.shields.io/badge/tested_on-PS4_Slim-2ea44f?style=for-the-badge)
![GoldHEN](https://img.shields.io/badge/homebrew-GoldHEN-ffb000?style=for-the-badge)

![tech stack](https://skillicons.dev/icons?i=c,cpp,py)

### 🌍 [🇬🇧 English](#english) · [🇫🇷 Français](#francais) · [🇪🇸 Español](#espanol)

</div>

---

<a id="english"></a>
<details open>
<summary><b>🇬🇧 English</b></summary>

An original homebrew that checks whether a PS4 holds up under load after a repair
(thermal paste, fan, cleaning). It loads the processor, the graphics chip and the memory
at the same time, checks every result, watches the temperature, and tells you at the end
whether the console held.

![Test screen](docs/classic-test.png)

> **Project status: version 1.04 confirmed on a PS4 Slim (firmware 14.02, GoldHEN).** A full
> 15-minute test passed with no error on the processor, the graphics chip or the memory. The
> temperature was read through GoldHEN and peaked at 82 °C with a stable plateau. Version 1.05
> adds six skins and keeps the same loads and checks; it has been run on a PC and in an emulator,
> not on a console yet. The fat and Pro packages share the same code but have not been run on those
> models yet. The pictures on this page are drawn on a PC with sample values. Reports from any
> model are welcome (issues).

## Download

One package per model, in [`dist/`](dist):

| Console | File | Title ID |
|---|---|---|
| PS4 fat | `stresstest-fat.pkg` | FRNS00001 |
| PS4 Slim | `stresstest-slim.pkg` | FRNS00002 |
| PS4 Pro | `stresstest-pro.pkg` | FRNS00003 |

All three share the same code and adapt to the console by themselves. What changes: the ID,
the title and the model shown on screen. A warning appears when a Pro package runs on another
model, or the reverse.

You need a console that can run homebrew. On a console with stock firmware the package
will not install. If an older version is installed, delete it first.

## Languages

The interface is available in English, French and Spanish. It follows the console's system
language (English for any other language), and **Triangle** on the menu switches it.
The report is written in the language selected when the test starts.

## Usage

1. Plug in a USB drive (FAT32 or exFAT) to collect the report. Without one it goes to `/data/fournaise/`.
2. Start the app and choose:
   - **Up / Down**: full test, processor only, graphics chip only, memory only
   - **Left / Right**: duration (5, 15, 30 or 60 minutes)
   - **L1 / R1**: temperature stop limit
   - **Triangle**: language
   - **Square**: diagnostics (sensors, start-up log)
   - **Options**: skin, seven to choose from
   - **X**: start
3. During the test, **O** stops it. To quit the app, use the PS button.
4. The final screen shows the verdict, the reason, and the report path.

| Verdict | Meaning |
|---|---|
| **PASSED** | full duration held, no error, temperature under the limit |
| **PARTIAL** | no error, but something could not be tested; the screen says what |
| **FAILED** | wrong result, chip that stopped answering, or temperature at the limit |
| **STOPPED** | stopped by hand, no error up to that point |

## Skins

Seven looks for the same screens, each in English, French and Spanish. **Options** moves to the next
one on any screen, even during a test. The choice comes back at the next launch.

<table>
<tr><td colspan="3"><b>Classic (default)</b>: the original look.</td></tr>
<tr><td width="33%"><a href="docs/classic-menu.png"><img src="docs/classic-menu.png" alt="Classic skin, menu"></a></td><td width="33%"><a href="docs/classic-test.png"><img src="docs/classic-test.png" alt="Classic skin, test"></a></td><td width="33%"><a href="docs/classic-result.png"><img src="docs/classic-result.png" alt="Classic skin, result"></a></td></tr>
<tr><td colspan="3"><b>Paper</b>: the chart recorder of an industrial furnace. The temperature is drawn over the whole duration and the front plate takes the colour of the verdict.</td></tr>
<tr><td width="33%"><a href="docs/paper-menu.png"><img src="docs/paper-menu.png" alt="Paper skin, menu"></a></td><td width="33%"><a href="docs/paper-test.png"><img src="docs/paper-test.png" alt="Paper skin, test"></a></td><td width="33%"><a href="docs/paper-result.png"><img src="docs/paper-result.png" alt="Paper skin, result"></a></td></tr>
<tr><td colspan="3"><b>Motherboard</b>: the parts under test light up on the circuit board and the main chip shows the temperature. The settings are a row of switches and a trimmer.</td></tr>
<tr><td width="33%"><a href="docs/board-menu.png"><img src="docs/board-menu.png" alt="Motherboard skin, menu"></a></td><td width="33%"><a href="docs/board-test.png"><img src="docs/board-test.png" alt="Motherboard skin, test"></a></td><td width="33%"><a href="docs/board-result.png"><img src="docs/board-result.png" alt="Motherboard skin, result"></a></td></tr>
<tr><td colspan="3"><b>Multimeter</b>: the instrument of the repair bench. The knob picks the test, a lead goes to every part, and the display lights up with the verdict.</td></tr>
<tr><td width="33%"><a href="docs/meter-menu.png"><img src="docs/meter-menu.png" alt="Multimeter skin, menu"></a></td><td width="33%"><a href="docs/meter-test.png"><img src="docs/meter-test.png" alt="Multimeter skin, test"></a></td><td width="33%"><a href="docs/meter-result.png"><img src="docs/meter-result.png" alt="Multimeter skin, result"></a></td></tr>
<tr><td colspan="3"><b>BIOS</b>: the set-up and memory-test screens of old PCs, in text mode.</td></tr>
<tr><td width="33%"><a href="docs/bios-menu.png"><img src="docs/bios-menu.png" alt="BIOS skin, menu"></a></td><td width="33%"><a href="docs/bios-test.png"><img src="docs/bios-test.png" alt="BIOS skin, test"></a></td><td width="33%"><a href="docs/bios-result.png"><img src="docs/bios-result.png" alt="BIOS skin, result"></a></td></tr>
<tr><td colspan="3"><b>Thermal camera</b>: the board seen in infrared. The picture is computed from the one temperature that is read: it illustrates it, it is not a second measurement.</td></tr>
<tr><td width="33%"><a href="docs/thermal-menu.png"><img src="docs/thermal-menu.png" alt="Thermal camera skin, menu"></a></td><td width="33%"><a href="docs/thermal-test.png"><img src="docs/thermal-test.png" alt="Thermal camera skin, test"></a></td><td width="33%"><a href="docs/thermal-result.png"><img src="docs/thermal-result.png" alt="Thermal camera skin, result"></a></td></tr>
<tr><td colspan="3"><b>RPG</b>: the processor, the graphics chip and the memory fight a cast-iron furnace that gets angrier as the console heats up.</td></tr>
<tr><td width="33%"><a href="docs/rpg-menu.png"><img src="docs/rpg-menu.png" alt="RPG skin, menu"></a></td><td width="33%"><a href="docs/rpg-test.png"><img src="docs/rpg-test.png" alt="RPG skin, test"></a></td><td width="33%"><a href="docs/rpg-result.png"><img src="docs/rpg-result.png" alt="RPG skin, result"></a></td></tr>
</table>

## What is tested

| Part | Method | Fails if |
|---|---|---|
| Processor | one thread per core left to apps (6 or 7): integer and floating-point work compared with a reference value | a result differs |
| Memory | up to 4 GB written then read back with three patterns (address, complement, pseudo-random) | a word reads back differently |
| Graphics chip | batches of calculations that fill every compute unit, each result compared with the one the processor finds | a result differs, or the chip gives no answer for 5 seconds |
| Temperature | read every second, plotted on screen | two readings in a row reach the limit |

The graphics speed (GFLOPS) is a good point of comparison between two consoles of the same
model, or before and after a repair. The theoretical peak is about 1,840 on fat and Slim,
4,200 on Pro.

## Reading the temperature

The system can refuse to give the temperature to an ordinary app. In that case Fournaise asks
GoldHEN for extended rights, through the call documented in its
[plugin SDK](https://github.com/GoldHEN/GoldHEN_Plugins_SDK), and only uses them to read the
sensors. Without a reading, the automatic stop does not work (the menu says so) and the
verdict is **PARTIAL** at best, except for the memory test alone.

## Files written

- `fournaise/skin.txt`: the chosen skin, in `/data` when it can be written, otherwise on the USB drive.
- `fournaise/boot.log`: start-up steps, also shown on the diagnostics screen. Attach it, or a photo of that screen, to an issue.
- `fournaise/fournaise_<model>_<date>.txt`: one line every 10 seconds (temperature, graphics speed, errors).
  Each line is flushed to disk right away: if the console powers off by itself, the last line gives the temperature just before.

## Known limits

- The default limit (85 °C) is a cautious starting point, not a manufacturer value. Calibrate it on a healthy console of the same model.
- The memory test covers what the system leaves to an app (up to 4 GB), not the full 8 GB.
- The graphics load tests the compute units, not the parts that draw pictures or decode video.
- fat and Slim cannot be told apart in software. Only Pro hardware is detected.

## Building

Requirements: clang, lld, llvm (for `llvm-mc`), make, Python 3 with Pillow and numpy, and the
[OpenOrbis toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) (v0.5.2).

```sh
export OO_PS4_TOOLCHAIN=/path/to/OpenOrbis/PS4Toolchain
make test     # tests on a PC, with a simulated graphics chip
make all3     # builds dist/stresstest-fat.pkg, -slim.pkg and -pro.pkg
```

On a recent distribution the toolchain's packaging tool needs OpenSSL 1.1 and
`DOTNET_SYSTEM_GLOBALIZATION_INVARIANT=1`.

### Code layout

| File | Role |
|---|---|
| `src/app.cpp` | menu, test flow, verdict |
| `src/ui.cpp` | choice of the skin |
| `src/skin_*.cpp` | the screens, one file per skin (`skin_kit.cpp`: what they share) |
| `src/lang.cpp` | interface texts (English, French, Spanish) |
| `src/stress.cpp` | processor and memory loads with checking |
| `src/gpu.cpp` | graphics load: calibration, checking, speed |
| `src/burn.s` | the program run by the graphics chip |
| `src/gpudrv_ps4.cpp` | hands the batches to the graphics driver |
| `src/platform_ps4.cpp` | sensors, rights, cores, memory blocks |
| `src/video_ps4.cpp` | screen output |
| `src/canvas.cpp` | drawing at 1920×1080 (text, curve, shapes) |
| `src/report.cpp`, `src/bootlog.cpp` | report and start-up log |
| `src/profile.h` | per-model settings |
| `host/` | PC tests, with a graphics chip that can be made to fail, and the README pictures |
| `tools/` | generation of the fonts, the icon, the reference value and the graphics program |

## Credits

- [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain): compiling, packaging, and the `libc.prx`, `libSceFios2.prx`, `right.sprx` modules included in the packages.
- Fonts, with their licences in [`assets/fonts`](assets/fonts):
  - under the SIL Open Font License 1.1: [B612](https://github.com/polarsys/b612), designed for aircraft cockpit screens (Paper), [Barlow](https://github.com/jpt/barlow) (Multimeter), [Jersey 10](https://github.com/scfried/soft-type-jersey) and Press Start 2P (RPG), [Routed Gothic](http://webonastick.com/) (Motherboard), [Saira](https://github.com/Omnibus-Type/Saira) (Thermal camera);
  - DejaVu Sans Mono Bold (Classic), based on Bitstream Vera, under its free licence;
  - Spleen by [Frederic Cambus](https://www.cambus.net/) (Multimeter), BSD licence;
  - [Unscii](http://viznut.fi/unscii/) (BIOS), public domain.

## Licence

The code is under the [MIT licence](LICENSE): use it as you like, as long as you keep the copyright
notice. The fonts keep their own licences. The packages also include files from the OpenOrbis
toolchain, which is under GPLv3.

This project is not affiliated with Sony Interactive Entertainment. "PlayStation" and "PS4"
are trademarks of their owner. It contains no Sony code or files and only runs a load test.

</details>

<a id="francais"></a>
<details open>
<summary><b>🇫🇷 Français</b></summary>

Homebrew original pour vérifier qu'une PS4 tient la charge après une réparation
(pâte thermique, ventilateur, nettoyage). Il fait travailler le processeur, la puce
graphique et la mémoire en même temps, vérifie chaque résultat, surveille la température
et dit à la fin si la console a tenu.

![Écran de test](docs/classic-test.png)

> **État du projet : version 1.04 confirmée sur une PS4 Slim (firmware 14.02, GoldHEN).** Un
> test complet de 15 minutes est passé sans erreur sur le processeur, la puce graphique et la
> mémoire. La température a été lue via GoldHEN et a plafonné à 82 °C avec un palier stable. La
> version 1.05 ajoute six skins et garde les mêmes charges et vérifications ; elle a tourné sur PC
> et dans un émulateur, pas encore sur une console. Les paquets fat et Pro partagent le même code
> mais n'ont pas encore été lancés sur ces modèles. Les images de cette page sont dessinées sur PC
> avec des valeurs d'exemple. Les retours sur tous les modèles sont les bienvenus (issues).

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
   - **Options** : skin, sept au choix
   - **X** : lancer
3. Pendant le test, **O** l'arrête. Pour quitter l'appli : bouton PS.
4. L'écran final affiche le verdict, la raison, et le chemin du rapport.

| Verdict | Signification |
|---|---|
| **RÉUSSI** | durée complète tenue, aucune erreur, température sous le seuil |
| **PARTIEL** | aucune erreur, mais une partie n'a pas pu être testée ; l'écran dit laquelle |
| **ÉCHEC** | résultat faux, puce qui ne répond plus, ou température au seuil |
| **INTERROMPU** | arrêté à la main, aucune erreur jusque-là |

## Skins

Sept apparences pour les mêmes écrans, chacune en anglais, français et espagnol. **Options** passe à
la suivante sur n'importe quel écran, même pendant un test. Le choix est gardé pour le prochain
lancement. Les images sont celles de la version anglaise.

<table>
<tr><td colspan="3"><b>Classique (par défaut)</b> : l'apparence d'origine.</td></tr>
<tr><td width="33%"><a href="docs/classic-menu.png"><img src="docs/classic-menu.png" alt="Skin Classique, menu"></a></td><td width="33%"><a href="docs/classic-test.png"><img src="docs/classic-test.png" alt="Skin Classique, test"></a></td><td width="33%"><a href="docs/classic-result.png"><img src="docs/classic-result.png" alt="Skin Classique, résultat"></a></td></tr>
<tr><td colspan="3"><b>Papier</b> : l'enregistreur d'un four industriel. La température se trace sur toute la durée et la façade prend la couleur du verdict.</td></tr>
<tr><td width="33%"><a href="docs/paper-menu.png"><img src="docs/paper-menu.png" alt="Skin Papier, menu"></a></td><td width="33%"><a href="docs/paper-test.png"><img src="docs/paper-test.png" alt="Skin Papier, test"></a></td><td width="33%"><a href="docs/paper-result.png"><img src="docs/paper-result.png" alt="Skin Papier, résultat"></a></td></tr>
<tr><td colspan="3"><b>Carte mère</b> : les composants testés s'allument sur le circuit et la puce principale affiche la température. Les réglages sont une rangée d'interrupteurs et un potentiomètre.</td></tr>
<tr><td width="33%"><a href="docs/board-menu.png"><img src="docs/board-menu.png" alt="Skin Carte mère, menu"></a></td><td width="33%"><a href="docs/board-test.png"><img src="docs/board-test.png" alt="Skin Carte mère, test"></a></td><td width="33%"><a href="docs/board-result.png"><img src="docs/board-result.png" alt="Skin Carte mère, résultat"></a></td></tr>
<tr><td colspan="3"><b>Multimètre</b> : l'appareil de l'atelier. Le sélecteur choisit le test, un cordon va à chaque composant, et l'écran s'éclaire de la couleur du verdict.</td></tr>
<tr><td width="33%"><a href="docs/meter-menu.png"><img src="docs/meter-menu.png" alt="Skin Multimètre, menu"></a></td><td width="33%"><a href="docs/meter-test.png"><img src="docs/meter-test.png" alt="Skin Multimètre, test"></a></td><td width="33%"><a href="docs/meter-result.png"><img src="docs/meter-result.png" alt="Skin Multimètre, résultat"></a></td></tr>
<tr><td colspan="3"><b>BIOS</b> : les écrans de configuration et de test mémoire des vieux PC, en mode texte.</td></tr>
<tr><td width="33%"><a href="docs/bios-menu.png"><img src="docs/bios-menu.png" alt="Skin BIOS, menu"></a></td><td width="33%"><a href="docs/bios-test.png"><img src="docs/bios-test.png" alt="Skin BIOS, test"></a></td><td width="33%"><a href="docs/bios-result.png"><img src="docs/bios-result.png" alt="Skin BIOS, résultat"></a></td></tr>
<tr><td colspan="3"><b>Caméra thermique</b> : la carte vue en infrarouge. L'image est calculée à partir de la seule température lue : elle l'illustre, ce n'est pas une deuxième mesure.</td></tr>
<tr><td width="33%"><a href="docs/thermal-menu.png"><img src="docs/thermal-menu.png" alt="Skin Caméra thermique, menu"></a></td><td width="33%"><a href="docs/thermal-test.png"><img src="docs/thermal-test.png" alt="Skin Caméra thermique, test"></a></td><td width="33%"><a href="docs/thermal-result.png"><img src="docs/thermal-result.png" alt="Skin Caméra thermique, résultat"></a></td></tr>
<tr><td colspan="3"><b>RPG</b> : le processeur, la puce graphique et la mémoire affrontent une fournaise en fonte, de plus en plus en colère à mesure que la console chauffe.</td></tr>
<tr><td width="33%"><a href="docs/rpg-menu.png"><img src="docs/rpg-menu.png" alt="Skin RPG, menu"></a></td><td width="33%"><a href="docs/rpg-test.png"><img src="docs/rpg-test.png" alt="Skin RPG, test"></a></td><td width="33%"><a href="docs/rpg-result.png"><img src="docs/rpg-result.png" alt="Skin RPG, résultat"></a></td></tr>
</table>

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

- `fournaise/skin.txt` : le skin choisi, dans `/data` si possible, sinon sur la clé USB.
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
| `src/app.cpp` | menu, déroulement du test, verdict |
| `src/ui.cpp` | choix du skin |
| `src/skin_*.cpp` | les écrans, un fichier par skin (`skin_kit.cpp` : ce qu'ils partagent) |
| `src/lang.cpp` | textes de l'interface (anglais, français, espagnol) |
| `src/stress.cpp` | charges processeur et mémoire avec vérification |
| `src/gpu.cpp` | charge graphique : calibrage, vérification, vitesse |
| `src/burn.s` | le programme exécuté par la puce graphique |
| `src/gpudrv_ps4.cpp` | confie les lots au pilote graphique |
| `src/platform_ps4.cpp` | capteurs, droits, cœurs, blocs mémoire |
| `src/video_ps4.cpp` | sortie écran |
| `src/canvas.cpp` | dessin en 1920×1080 (texte, courbe, formes) |
| `src/report.cpp`, `src/bootlog.cpp` | rapport et journal de démarrage |
| `src/profile.h` | réglages par modèle |
| `host/` | tests sur PC, avec une puce graphique qu'on peut faire échouer, et images du README |
| `tools/` | génération des polices, de l'icône, de la valeur de référence et du programme graphique |

## Crédits

- [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) : compilation, empaquetage et modules `libc.prx`, `libSceFios2.prx`, `right.sprx` inclus dans les paquets.
- Polices, avec leurs licences dans [`assets/fonts`](assets/fonts) :
  - sous SIL Open Font License 1.1 : [B612](https://github.com/polarsys/b612), dessinée pour les écrans de cockpit d'avion (Papier), [Barlow](https://github.com/jpt/barlow) (Multimètre), [Jersey 10](https://github.com/scfried/soft-type-jersey) et Press Start 2P (RPG), [Routed Gothic](http://webonastick.com/) (Carte mère), [Saira](https://github.com/Omnibus-Type/Saira) (Caméra thermique) ;
  - DejaVu Sans Mono Bold (Classique), basée sur Bitstream Vera, sous sa licence libre ;
  - Spleen de [Frederic Cambus](https://www.cambus.net/) (Multimètre), licence BSD ;
  - [Unscii](http://viznut.fi/unscii/) (BIOS), domaine public.

## Licence

Le code est sous [licence MIT](LICENSE) : fais-en ce que tu veux, à condition de garder la mention
de copyright. Les polices gardent leurs propres licences. Les paquets contiennent aussi des fichiers
de la toolchain OpenOrbis, sous GPLv3.

Ce projet n'est pas affilié à Sony Interactive Entertainment. « PlayStation » et « PS4 »
sont des marques de leur propriétaire. Il ne contient aucun code ni fichier de Sony et ne
sert qu'à lancer un test de charge.

</details>

<a id="espanol"></a>
<details open>
<summary><b>🇪🇸 Español</b></summary>

Homebrew original para comprobar que una PS4 aguanta la carga después de una reparación
(pasta térmica, ventilador, limpieza). Hace trabajar el procesador, el chip gráfico y la
memoria a la vez, comprueba cada resultado, vigila la temperatura y dice al final si la
consola ha aguantado.

![Pantalla de prueba](docs/classic-test.png)

> **Estado del proyecto: versión 1.04 confirmada en una PS4 Slim (firmware 14.02, GoldHEN).** Una
> prueba completa de 15 minutos pasó sin errores en el procesador, el chip gráfico y la memoria.
> La temperatura se leyó mediante GoldHEN y alcanzó un máximo de 82 °C con una meseta estable. La
> versión 1.05 añade seis skins y mantiene las mismas cargas y comprobaciones; se ha ejecutado en
> un PC y en un emulador, todavía no en una consola. Los paquetes fat y Pro comparten el mismo
> código pero aún no se han ejecutado en esos modelos. Las imágenes de esta página están dibujadas
> en un PC con valores de ejemplo. Los comentarios sobre cualquier modelo son bienvenidos (issues).

## Descarga

Un paquete por modelo, en [`dist/`](dist):

| Consola | Archivo | Identificador |
|---|---|---|
| PS4 fat | `stresstest-fat.pkg` | FRNS00001 |
| PS4 Slim | `stresstest-slim.pkg` | FRNS00002 |
| PS4 Pro | `stresstest-pro.pkg` | FRNS00003 |

Los tres comparten el mismo código y se adaptan solos a la consola. Lo que cambia: el
identificador, el título y el modelo mostrado. Aparece un aviso si un paquete Pro se ejecuta
en otro modelo, o al revés.

Hace falta una consola capaz de ejecutar homebrew. En una consola con firmware original el
paquete no se instala. Si hay una versión anterior instalada, bórrala primero.

## Idiomas

La interfaz está disponible en inglés, francés y español. Sigue el idioma del sistema de la
consola (inglés para cualquier otro idioma) y **Triángulo** lo cambia desde el menú.
El informe se escribe en el idioma elegido al iniciar la prueba.

## Uso

1. Conecta una memoria USB (FAT32 o exFAT) para recoger el informe. Sin ella, se escribe en `/data/fournaise/`.
2. Abre la aplicación y elige:
   - **Arriba / Abajo**: prueba completa, solo procesador, solo chip gráfico, solo memoria
   - **Izquierda / Derecha**: duración (5, 15, 30 o 60 minutos)
   - **L1 / R1**: límite de parada por temperatura
   - **Triángulo**: idioma
   - **Cuadrado**: diagnóstico (sensores, registro de arranque)
   - **Options**: skin, siete para elegir
   - **X**: iniciar
3. Durante la prueba, **O** la detiene. Para salir de la aplicación: botón PS.
4. La pantalla final muestra el veredicto, el motivo y la ruta del informe.

| Veredicto | Significado |
|---|---|
| **SUPERADA** | duración completa aguantada, sin errores, temperatura por debajo del límite |
| **PARCIAL** | sin errores, pero una parte no se ha podido probar; la pantalla dice cuál |
| **FALLIDA** | resultado erróneo, chip que deja de responder o temperatura en el límite |
| **DETENIDA** | detenida a mano, sin errores hasta ese momento |

## Skins

Siete aspectos para las mismas pantallas, cada uno en inglés, francés y español. **Options** pasa al
siguiente en cualquier pantalla, incluso durante una prueba. La elección se conserva para el
próximo inicio. Las imágenes son de la versión inglesa.

<table>
<tr><td colspan="3"><b>Clásico (por defecto)</b>: el aspecto original.</td></tr>
<tr><td width="33%"><a href="docs/classic-menu.png"><img src="docs/classic-menu.png" alt="Skin Clásico, menú"></a></td><td width="33%"><a href="docs/classic-test.png"><img src="docs/classic-test.png" alt="Skin Clásico, prueba"></a></td><td width="33%"><a href="docs/classic-result.png"><img src="docs/classic-result.png" alt="Skin Clásico, resultado"></a></td></tr>
<tr><td colspan="3"><b>Papel</b>: el registrador de un horno industrial. La temperatura se traza durante toda la prueba y el frontal toma el color del veredicto.</td></tr>
<tr><td width="33%"><a href="docs/paper-menu.png"><img src="docs/paper-menu.png" alt="Skin Papel, menú"></a></td><td width="33%"><a href="docs/paper-test.png"><img src="docs/paper-test.png" alt="Skin Papel, prueba"></a></td><td width="33%"><a href="docs/paper-result.png"><img src="docs/paper-result.png" alt="Skin Papel, resultado"></a></td></tr>
<tr><td colspan="3"><b>Placa base</b>: las piezas probadas se encienden en el circuito y el chip principal muestra la temperatura. Los ajustes son una fila de interruptores y un potenciómetro.</td></tr>
<tr><td width="33%"><a href="docs/board-menu.png"><img src="docs/board-menu.png" alt="Skin Placa base, menú"></a></td><td width="33%"><a href="docs/board-test.png"><img src="docs/board-test.png" alt="Skin Placa base, prueba"></a></td><td width="33%"><a href="docs/board-result.png"><img src="docs/board-result.png" alt="Skin Placa base, resultado"></a></td></tr>
<tr><td colspan="3"><b>Multímetro</b>: el aparato del taller. El selector elige la prueba, un cable va a cada pieza y la pantalla se ilumina con el color del veredicto.</td></tr>
<tr><td width="33%"><a href="docs/meter-menu.png"><img src="docs/meter-menu.png" alt="Skin Multímetro, menú"></a></td><td width="33%"><a href="docs/meter-test.png"><img src="docs/meter-test.png" alt="Skin Multímetro, prueba"></a></td><td width="33%"><a href="docs/meter-result.png"><img src="docs/meter-result.png" alt="Skin Multímetro, resultado"></a></td></tr>
<tr><td colspan="3"><b>BIOS</b>: las pantallas de configuración y de prueba de memoria de los PC antiguos, en modo texto.</td></tr>
<tr><td width="33%"><a href="docs/bios-menu.png"><img src="docs/bios-menu.png" alt="Skin BIOS, menú"></a></td><td width="33%"><a href="docs/bios-test.png"><img src="docs/bios-test.png" alt="Skin BIOS, prueba"></a></td><td width="33%"><a href="docs/bios-result.png"><img src="docs/bios-result.png" alt="Skin BIOS, resultado"></a></td></tr>
<tr><td colspan="3"><b>Cámara térmica</b>: la placa vista en infrarrojo. La imagen se calcula a partir de la única temperatura leída: la ilustra, no es una segunda medición.</td></tr>
<tr><td width="33%"><a href="docs/thermal-menu.png"><img src="docs/thermal-menu.png" alt="Skin Cámara térmica, menú"></a></td><td width="33%"><a href="docs/thermal-test.png"><img src="docs/thermal-test.png" alt="Skin Cámara térmica, prueba"></a></td><td width="33%"><a href="docs/thermal-result.png"><img src="docs/thermal-result.png" alt="Skin Cámara térmica, resultado"></a></td></tr>
<tr><td colspan="3"><b>RPG</b>: el procesador, el chip gráfico y la memoria se enfrentan a un horno de hierro fundido, cada vez más furioso a medida que la consola se calienta.</td></tr>
<tr><td width="33%"><a href="docs/rpg-menu.png"><img src="docs/rpg-menu.png" alt="Skin RPG, menú"></a></td><td width="33%"><a href="docs/rpg-test.png"><img src="docs/rpg-test.png" alt="Skin RPG, prueba"></a></td><td width="33%"><a href="docs/rpg-result.png"><img src="docs/rpg-result.png" alt="Skin RPG, resultado"></a></td></tr>
</table>

## Qué se prueba

| Parte | Método | Falla si |
|---|---|---|
| Procesador | un hilo por núcleo disponible para aplicaciones (6 o 7): cálculos enteros y de coma flotante comparados con un valor de referencia | un resultado difiere |
| Memoria | hasta 4 GB escritos y releídos con tres patrones (dirección, complemento, pseudoaleatorio) | una palabra releída difiere |
| Chip gráfico | lotes de cálculos que ocupan todas las unidades, cada resultado comparado con el del procesador | un resultado difiere, o el chip no responde durante 5 segundos |
| Temperatura | lectura cada segundo, curva en pantalla | dos lecturas seguidas alcanzan el límite |

La velocidad gráfica (GFLOPS) es un buen punto de comparación entre dos consolas del mismo
modelo, o entre antes y después de una reparación. El máximo teórico es de unos 1840 en fat y
Slim, 4200 en Pro.

## Lectura de la temperatura

El sistema puede negarse a dar la temperatura a una aplicación normal. En ese caso, Fournaise
pide permisos ampliados a GoldHEN, mediante la llamada documentada en su
[SDK de plugins](https://github.com/GoldHEN/GoldHEN_Plugins_SDK), y solo los usa para leer los
sensores. Sin lectura, la parada automática no funciona (el menú lo indica) y el veredicto es
como mucho **PARCIAL**, salvo en la prueba de memoria sola.

## Archivos escritos

- `fournaise/skin.txt`: el skin elegido, en `/data` si es posible, si no en la memoria USB.
- `fournaise/boot.log`: pasos del arranque, visibles también en la pantalla de diagnóstico. Adjúntalo a una issue, o una foto de esa pantalla.
- `fournaise/fournaise_<modelo>_<fecha>.txt`: una línea cada 10 segundos (temperatura, velocidad gráfica, errores).
  Cada línea se escribe en el disco al momento: si la consola se apaga sola, la última línea da la temperatura justo antes.

## Límites conocidos

- El límite por defecto (85 °C) es un punto de partida prudente, no un valor del fabricante. Hay que calibrarlo con una consola sana del mismo modelo.
- La prueba de memoria cubre lo que el sistema deja a una aplicación (hasta 4 GB), no los 8 GB.
- La carga gráfica prueba las unidades de cálculo, no las partes que dibujan imágenes o decodifican vídeo.
- fat y Slim no se distinguen por software. Solo se detecta el hardware Pro.

## Compilar

Requisitos: clang, lld, llvm (para `llvm-mc`), make, Python 3 con Pillow y numpy, y la
[toolchain OpenOrbis](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) (v0.5.2).

```sh
export OO_PS4_TOOLCHAIN=/ruta/a/OpenOrbis/PS4Toolchain
make test     # pruebas en PC, con un chip gráfico simulado
make all3     # genera dist/stresstest-fat.pkg, -slim.pkg y -pro.pkg
```

En una distribución reciente, la herramienta de empaquetado de la toolchain necesita
OpenSSL 1.1 y `DOTNET_SYSTEM_GLOBALIZATION_INVARIANT=1`.

### Organización del código

| Archivo | Función |
|---|---|
| `src/app.cpp` | menú, desarrollo de la prueba, veredicto |
| `src/ui.cpp` | elección del skin |
| `src/skin_*.cpp` | las pantallas, un archivo por skin (`skin_kit.cpp`: lo que comparten) |
| `src/lang.cpp` | textos de la interfaz (inglés, francés, español) |
| `src/stress.cpp` | cargas de procesador y memoria con comprobación |
| `src/gpu.cpp` | carga gráfica: calibración, comprobación, velocidad |
| `src/burn.s` | el programa que ejecuta el chip gráfico |
| `src/gpudrv_ps4.cpp` | entrega los lotes al controlador gráfico |
| `src/platform_ps4.cpp` | sensores, permisos, núcleos, bloques de memoria |
| `src/video_ps4.cpp` | salida de pantalla |
| `src/canvas.cpp` | dibujo en 1920×1080 (texto, curva, formas) |
| `src/report.cpp`, `src/bootlog.cpp` | informe y registro de arranque |
| `src/profile.h` | ajustes por modelo |
| `host/` | pruebas en PC, con un chip gráfico al que se puede hacer fallar, e imágenes del README |
| `tools/` | generación de las fuentes, el icono, el valor de referencia y el programa gráfico |

## Créditos

- [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain): compilación, empaquetado y módulos `libc.prx`, `libSceFios2.prx`, `right.sprx` incluidos en los paquetes.
- Fuentes, con sus licencias en [`assets/fonts`](assets/fonts):
  - bajo la SIL Open Font License 1.1: [B612](https://github.com/polarsys/b612), diseñada para las pantallas de cabina de avión (Papel), [Barlow](https://github.com/jpt/barlow) (Multímetro), [Jersey 10](https://github.com/scfried/soft-type-jersey) y Press Start 2P (RPG), [Routed Gothic](http://webonastick.com/) (Placa base), [Saira](https://github.com/Omnibus-Type/Saira) (Cámara térmica);
  - DejaVu Sans Mono Bold (Clásico), basada en Bitstream Vera, con su licencia libre;
  - Spleen de [Frederic Cambus](https://www.cambus.net/) (Multímetro), licencia BSD;
  - [Unscii](http://viznut.fi/unscii/) (BIOS), dominio público.

## Licencia

El código está bajo [licencia MIT](LICENSE): úsalo como quieras, siempre que conserves el aviso de
copyright. Las fuentes conservan sus propias licencias. Los paquetes incluyen además archivos de la
toolchain OpenOrbis, bajo GPLv3.

Este proyecto no está afiliado a Sony Interactive Entertainment. «PlayStation» y «PS4»
son marcas de su propietario. No contiene código ni archivos de Sony y solo sirve para
ejecutar una prueba de carga.

</details>
