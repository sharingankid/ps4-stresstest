<div align="center">

# 🔥 Fournaise · design notes

### 🌍 [🇬🇧 English](#english) · [🇫🇷 Français](#francais) · [🇪🇸 Español](#espanol)

</div>

---

<a id="english"></a>
<details open>
<summary><b>🇬🇧 English</b></summary>

**Goal.** Heat up a PS4 (fat, Slim, Pro) that can run homebrew, after a repair (thermal
paste, fan, cleaning), and tell whether it holds: no compute error, no memory error,
temperature under a limit, no crash.

**Scope.** Homebrew-enabled consoles only. Three separate .pkg: fat, Slim, Pro.

## Display and graphics load

1. *Software rendering only*: simple and safe, but it does not load the graphics chip, the
   first source of heat.
2. *OpenGL ES (Piglet) with the system's precompiled shaders* (versions 1.00 and 1.01): the
   library did not start on the PS4 Slim that was tried. Dropped.
3. *Calculations sent straight to the graphics driver* (kept since 1.02). The program run by
   the chip (`src/burn.s`) is written for it and depends on no system library or shader.

The interface is drawn by the processor, apart from the load: the screen stays readable
whatever happens to the graphics chip. During a test it is redrawn once a second only.

**Skins (since 1.05).** Each skin is one file that draws every screen from the same state
(`src/state.h`): it can change neither a load nor a verdict. Classic is the original look. The six
others borrow an object: the chart recorder of an industrial furnace, the circuit board, a
multimeter, the text screens of old PCs, a thermal camera, a role-playing game. The thermal picture
is computed from the one temperature that is read, says so on screen, and turns grey without a
reading. What the skins share is in `src/skin_kit.cpp`. A backdrop that is long to draw is kept
aside, so an image takes a few milliseconds on a PC. `host/test_ui.cpp` draws 2373 screens, every
skin in the three languages, and fails if a text leaves the visible area or touches another one, or
if the work or the errors of a load are missing.

**The graphics program.** 5760 groups of 64 lanes; each lane runs 16 chains of
`x = 1.9 - x*x`, which stay bounded and amplify the slightest error, then derives a checksum.
Every group must produce the same 64 values, which the processor also computes. A batch lasts
about 12 ms (length found when the test starts) and two batches are always queued so the chip
never stalls. Four seeds rotate, to catch a result left over from a previous run. A wrong
result is read again 5 ms later before being counted: it could have been late rather than
wrong.

## Threads

The console never takes a core back from a busy thread of the same priority. In 1.01, eight
compute threads at the display's priority froze the screen. Since 1.02: one load thread per
core, at the lowest priority; display and graphics load above them. `host/test_sched.cpp`
replays this rule on a PC and fails without the fix.

## Memory

An application's heap is limited to about 450 MB. The memory test goes through direct memory,
like games: up to 4 GB, in 32 MB blocks.

## Temperature

Read by `sceKernelGetCpuTemperature` and `sceKernelGetSocSensorTemperature`. The sensor is
hidden from an ordinary application. At start-up Fournaise tries to read it; if the system
refuses, it asks GoldHEN for extended rights, which moves the application out of the sandbox
and makes the sensor reachable, then reads again. The loader is recognised by the version it
returns: 1.03 took that number for an error and gave up (fixed in 1.04). As a last resort the sensor is read directly through
`/dev/icc_thermal`. The signal raised when the call does not exist is ignored during the
request.

## Verdict

PASSED requires that everything meant to be tested was. A load that did not start or a
temperature never read gives PARTIAL. The counters are read once the loads have stopped, so
an error or a freeze in the last seconds is not missed.

The log is written every 10 s to USB (otherwise /data), to keep a trace even if the console
powers off. Default limit 85 °C, to be calibrated on a healthy console.

## Status

- 1.01: run on a PS4 Slim, screen frozen during the test, no graphics load, temperature
  unreadable.
- 1.02: screen and graphics load fixed, verified on PC and emulator.
- 1.03: first attempt at reading the temperature.
- 1.04: temperature reading fixed (GoldHEN's answer is recognised). Confirmed on a PS4 Slim
  (firmware 14.02, GoldHEN): full 15 min test with no error, 82 °C max, stable plateau. fat and
  Pro not run on those models yet.
- 1.05: six new skins, screens drawn at 1080p, same loads and checks. Verified on PC and emulator.

</details>

<a id="francais"></a>
<details open>
<summary><b>🇫🇷 Français</b></summary>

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
quoi qu'il arrive à la puce graphique. Pendant un test, elle n'est redessinée qu'une fois par
seconde.

**Skins (depuis la 1.05).** Chaque skin est un fichier qui dessine tous les écrans à partir du
même état (`src/state.h`) : il ne peut changer ni une charge ni un verdict. Classique est
l'apparence d'origine. Les six autres empruntent un objet : l'enregistreur d'un four industriel, le
circuit imprimé, un multimètre, les écrans texte des vieux PC, une caméra thermique, un jeu de
rôle. L'image thermique est calculée à partir de la seule température lue, le dit à l'écran, et
passe au gris sans mesure. Ce que les skins partagent est dans `src/skin_kit.cpp`. Un décor long à
dessiner est gardé de côté, si bien qu'une image prend quelques millisecondes sur PC.
`host/test_ui.cpp` dessine 2373 écrans, chaque skin dans les trois langues, et échoue si un texte sort
de la zone visible ou en touche un autre, ou s'il manque le travail ou les erreurs d'une charge.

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

Lue par `sceKernelGetCpuTemperature` et `sceKernelGetSocSensorTemperature`. Le capteur est
caché à une application ordinaire. Au démarrage, Fournaise essaie de le lire ; si le système
refuse, elle demande des droits étendus à GoldHEN, ce qui fait sortir l'application du bac à
sable et rend le capteur accessible, puis relit. Le loader est reconnu par la version qu'il
renvoie : la 1.03 prenait ce nombre pour une erreur et abandonnait (corrigé en 1.04). En dernier recours, le capteur est lu
directement via `/dev/icc_thermal`. Le signal envoyé quand l'appel n'existe pas est ignoré
pendant la demande.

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
- 1.04 : lecture de la température corrigée (la réponse de GoldHEN est reconnue). Confirmée sur
  une PS4 Slim (firmware 14.02, GoldHEN) : test complet de 15 min sans erreur, 82 °C max, palier
  stable. fat et Pro pas encore lancés sur ces modèles.
- 1.05 : six nouveaux skins, écrans dessinés en 1080p, mêmes charges et vérifications. Vérifiée sur
  PC et émulateur.

</details>

<a id="espanol"></a>
<details open>
<summary><b>🇪🇸 Español</b></summary>

**Objetivo.** Calentar una PS4 (fat, Slim, Pro) capaz de ejecutar homebrew, tras una
reparación (pasta térmica, ventilador, limpieza), y decir si aguanta: sin error de cálculo,
sin error de memoria, temperatura por debajo de un límite, sin cuelgue.

**Alcance.** Solo consolas con homebrew. Tres .pkg distintos: fat, Slim, Pro.

## Pantalla y carga gráfica

1. *Solo renderizado por software*: simple y seguro, pero no carga el chip gráfico, la
   primera fuente de calor.
2. *OpenGL ES (Piglet) con los shaders precompilados del sistema* (versiones 1.00 y 1.01): la
   biblioteca no arrancaba en la PS4 Slim probada. Descartado.
3. *Cálculos enviados directamente al controlador gráfico* (mantenido desde la 1.02). El
   programa que ejecuta el chip (`src/burn.s`) está escrito para él y no depende de ninguna
   biblioteca ni shader del sistema.

La interfaz la dibuja el procesador, aparte de la carga: la pantalla permanece legible pase
lo que pase con el chip gráfico. Durante una prueba solo se redibuja una vez por segundo.

**Skins (desde la 1.05).** Cada skin es un archivo que dibuja todas las pantallas a partir del
mismo estado (`src/state.h`): no puede cambiar ni una carga ni un veredicto. Clásico es el
aspecto original. Los otros seis toman prestado un objeto: el registrador de un horno industrial, el
circuito impreso, un multímetro, las pantallas de texto de los PC antiguos, una cámara térmica, un
juego de rol. La imagen térmica se calcula a partir de la única temperatura leída, lo dice en
pantalla y se vuelve gris sin medición. Lo que comparten los skins está en `src/skin_kit.cpp`. Un
fondo largo de dibujar se guarda aparte, así que una imagen tarda unos milisegundos en un PC.
`host/test_ui.cpp` dibuja 2373 pantallas, cada skin en los tres idiomas, y falla si un texto sale de
la zona visible o toca otro, o si faltan el trabajo o los errores de una carga.

**El programa gráfico.** 5760 grupos de 64 líneas; cada línea ejecuta 16 cadenas de
`x = 1.9 - x*x`, que se mantienen acotadas y amplifican el menor error, y luego deriva una
suma de verificación. Todos los grupos deben producir los mismos 64 valores, que el
procesador también calcula. Un lote dura unos 12 ms (duración hallada al iniciar la prueba) y
siempre hay dos lotes en cola para que el chip no se detenga. Rotan cuatro semillas, para
detectar un resultado sobrante de una vez anterior. Un resultado erróneo se vuelve a leer
5 ms después antes de contarlo: pudo llegar tarde en vez de estar mal.

## Hilos

La consola nunca le quita un núcleo a un hilo ocupado de la misma prioridad. En la 1.01, ocho
hilos de cálculo a la prioridad de la pantalla congelaban la imagen. Desde la 1.02: un hilo de
carga por núcleo, a la prioridad más baja; pantalla y carga gráfica por encima.
`host/test_sched.cpp` reproduce esta regla en PC y falla sin la corrección.

## Memoria

El montón de una aplicación está limitado a unos 450 MB. La prueba de memoria pasa por la
memoria directa, como los juegos: hasta 4 GB, en bloques de 32 MB.

## Temperatura

Leída por `sceKernelGetCpuTemperature` y `sceKernelGetSocSensorTemperature`. El sensor está
oculto para una aplicación normal. Al arrancar, Fournaise intenta leerlo; si el sistema se
niega, pide permisos ampliados a GoldHEN, lo que saca la aplicación del entorno aislado y hace
accesible el sensor, y vuelve a leer. El loader se reconoce por la versión que devuelve: la
1.03 tomaba ese número por un error y abandonaba (corregido en la 1.04). Como último recurso, el sensor se lee directamente mediante
`/dev/icc_thermal`. La señal que se emite cuando la llamada no existe se ignora durante la
petición.

## Veredicto

SUPERADA exige que se haya probado todo lo que debía probarse. Una carga que no arrancó o una
temperatura nunca leída da PARCIAL. Los contadores se leen una vez detenidas las cargas, para
no perder un error o un bloqueo de los últimos segundos.

El registro se escribe cada 10 s en USB (si no, en /data), para guardar una traza aunque la
consola se apague. Límite por defecto 85 °C, a calibrar en una consola sana.

## Estado

- 1.01: ejecutada en una PS4 Slim, pantalla congelada durante la prueba, sin carga gráfica,
  temperatura ilegible.
- 1.02: pantalla y carga gráfica corregidas, verificadas en PC y emulador.
- 1.03: primer intento de lectura de la temperatura.
- 1.04: lectura de la temperatura corregida (se reconoce la respuesta de GoldHEN). Confirmada en
  una PS4 Slim (firmware 14.02, GoldHEN): prueba completa de 15 min sin errores, 82 °C máx.,
  meseta estable. fat y Pro aún no ejecutadas en esos modelos.
- 1.05: seis skins nuevos, pantallas dibujadas a 1080p, mismas cargas y comprobaciones. Verificada
  en PC y emulador.

</details>
