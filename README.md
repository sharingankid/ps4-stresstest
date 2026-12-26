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

![Test screen](docs/preview-test.png)

> **Project status: confirmed on a PS4 Slim (firmware 14.02, GoldHEN).** A full 15-minute test
> passed with no error on the processor, the graphics chip or the memory. The temperature was
> read through GoldHEN and peaked at 82 °C with a stable plateau. The fat and Pro packages share
> the same code but have not been run on those models yet. The pictures on this page are drawn
> on a PC with sample values. Reports from any model are welcome (issues).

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
   - **X**: start
3. During the test, **O** stops it. To quit the app, use the PS button.
4. The final screen shows the verdict, the reason, and the report path.

| Verdict | Meaning |
|---|---|
| **PASSED** | full duration held, no error, temperature under the limit |
| **PARTIAL** | no error, but something could not be tested; the screen says what |
| **FAILED** | wrong result, chip that stopped answering, or temperature at the limit |
| **STOPPED** | stopped by hand, no error up to that point |

![Menu](docs/preview-menu.png)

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
| `src/app.cpp` | menu, test flow, screens, verdict |
| `src/lang.cpp` | interface texts (English, French, Spanish) |
| `src/stress.cpp` | processor and memory loads with checking |
| `src/gpu.cpp` | graphics load: calibration, checking, speed |
| `src/burn.s` | the program run by the graphics chip |
| `src/gpudrv_ps4.cpp` | hands the batches to the graphics driver |
| `src/platform_ps4.cpp` | sensors, rights, cores, memory blocks |
| `src/video_ps4.cpp` | screen output |
| `src/canvas.cpp` | interface drawing (text, panels, graph) |
| `src/report.cpp`, `src/bootlog.cpp` | report and start-up log |
| `src/profile.h` | per-model settings |
| `host/` | PC tests, with a graphics chip that can be made to fail, and the README pictures |
| `tools/` | generation of the font, the icon, the reference value and the graphics program |

## Credits

- [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain): compiling, packaging, and the `libc.prx`, `libSceFios2.prx`, `right.sprx` modules included in the packages.
- DejaVu Sans Mono Bold font, embedded in `src/font_data.h`.

This project is not affiliated with Sony Interactive Entertainment. "PlayStation" and "PS4"
are trademarks of their owner. It contains no Sony code or files and only runs a load test.

</details>

<a id="francais"></a>
<details>
<summary><b>🇫🇷 Français</b></summary>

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

</details>

<a id="espanol"></a>
<details>
<summary><b>🇪🇸 Español</b></summary>

Homebrew original para comprobar que una PS4 aguanta la carga después de una reparación
(pasta térmica, ventilador, limpieza). Hace trabajar el procesador, el chip gráfico y la
memoria a la vez, comprueba cada resultado, vigila la temperatura y dice al final si la
consola ha aguantado.

![Pantalla de prueba](docs/preview-test.png)

> **Estado del proyecto: confirmado en una PS4 Slim (firmware 14.02, GoldHEN).** Una prueba
> completa de 15 minutos pasó sin errores en el procesador, el chip gráfico y la memoria. La
> temperatura se leyó mediante GoldHEN y alcanzó un máximo de 82 °C con una meseta estable. Los
> paquetes fat y Pro comparten el mismo código pero aún no se han ejecutado en esos modelos. Las
> imágenes de esta página están dibujadas en un PC con valores de ejemplo. Los comentarios sobre
> cualquier modelo son bienvenidos (issues).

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
   - **X**: iniciar
3. Durante la prueba, **O** la detiene. Para salir de la aplicación: botón PS.
4. La pantalla final muestra el veredicto, el motivo y la ruta del informe.

| Veredicto | Significado |
|---|---|
| **SUPERADA** | duración completa aguantada, sin errores, temperatura por debajo del límite |
| **PARCIAL** | sin errores, pero una parte no se ha podido probar; la pantalla dice cuál |
| **FALLIDA** | resultado erróneo, chip que deja de responder o temperatura en el límite |
| **DETENIDA** | detenida a mano, sin errores hasta ese momento |

![Menú](docs/preview-menu.png)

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
| `src/app.cpp` | menú, desarrollo de la prueba, pantallas, veredicto |
| `src/lang.cpp` | textos de la interfaz (inglés, francés, español) |
| `src/stress.cpp` | cargas de procesador y memoria con comprobación |
| `src/gpu.cpp` | carga gráfica: calibración, comprobación, velocidad |
| `src/burn.s` | el programa que ejecuta el chip gráfico |
| `src/gpudrv_ps4.cpp` | entrega los lotes al controlador gráfico |
| `src/platform_ps4.cpp` | sensores, permisos, núcleos, bloques de memoria |
| `src/video_ps4.cpp` | salida de pantalla |
| `src/canvas.cpp` | dibujo de la interfaz (texto, paneles, curva) |
| `src/report.cpp`, `src/bootlog.cpp` | informe y registro de arranque |
| `src/profile.h` | ajustes por modelo |
| `host/` | pruebas en PC, con un chip gráfico al que se puede hacer fallar, e imágenes del README |
| `tools/` | generación de la fuente, el icono, el valor de referencia y el programa gráfico |

## Créditos

- [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain): compilación, empaquetado y módulos `libc.prx`, `libSceFios2.prx`, `right.sprx` incluidos en los paquetes.
- Fuente DejaVu Sans Mono Bold, integrada en `src/font_data.h`.

Este proyecto no está afiliado a Sony Interactive Entertainment. «PlayStation» y «PS4»
son marcas de su propietario. No contiene código ni archivos de Sony y solo sirve para
ejecutar una prueba de carga.

</details>
