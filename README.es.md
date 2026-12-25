[English](README.md) · [Français](README.fr.md) · **Español**

# Fournaise — prueba de estrés para PS4 (fat, Slim, Pro)

Homebrew original para comprobar que una PS4 aguanta la carga después de una reparación
(pasta térmica, ventilador, limpieza). Hace trabajar a la vez el procesador, el chip
gráfico y la memoria, vigila la temperatura y al final indica si la consola ha aguantado.

![Pantalla de prueba](docs/preview-test.png)

> **Estado del proyecto: nunca se ha ejecutado en una consola real.** El código está
> compilado y empaquetado, y su lógica se ha probado en PC. Las imágenes de esta página
> proceden de un renderizado por software en PC, no de una captura de PS4. Se agradecen los
> resultados en hardware real (issues).

## Descarga

Un paquete por modelo, en [`dist/`](dist):

| Consola | Archivo | Identificador |
|---|---|---|
| PS4 fat | `stresstest-fat.pkg` | FRNS00001 |
| PS4 Slim | `stresstest-slim.pkg` | FRNS00002 |
| PS4 Pro | `stresstest-pro.pkg` | FRNS00003 |

Los tres comparten el mismo código. Lo que cambia: el identificador, el título, la carga
gráfica inicial y el tamaño del bloque de memoria probado (1,5 GB en Pro, 1 GB en el resto).

Hace falta una consola capaz de ejecutar homebrew. En una consola con el firmware de
origen, el paquete no se instala.

## Idiomas

La interfaz está disponible en inglés, francés y español. Sigue el idioma del sistema de la
consola (inglés para cualquier otro idioma) y **Triángulo** lo cambia desde el menú.
El informe se escribe en el idioma elegido al iniciar la prueba.

## Uso

1. Conecta una memoria USB (FAT32 o exFAT) para recuperar el informe. Sin ella, se guarda en `/data/fournaise/`.
2. Abre la aplicación y elige:
   - **Arriba / Abajo**: prueba completa, solo procesador, solo chip gráfico, solo memoria
   - **Izquierda / Derecha**: duración (5, 15, 30 o 60 minutos)
   - **L1 / R1**: límite de temperatura para la parada
   - **Triángulo**: idioma
   - **X**: iniciar
3. Durante la prueba, **O** la detiene. Para salir de la aplicación, usa el botón PS.
4. La pantalla final muestra **SUPERADA**, **FALLIDA** o **DETENIDA**, el motivo y la ruta del informe.

![Menú](docs/preview-menu.png)

## Qué se comprueba

| Parte | Método | Falla si |
|---|---|---|
| Procesador | 8 hilos (7 cuando también se carga el chip gráfico): cálculos enteros y de coma flotante comparados con un valor de referencia | un resultado difiere |
| Memoria | un bloque escrito y releído con tres patrones (dirección, complemento, pseudoaleatorio) | una palabra releída difiere |
| Chip gráfico | planos translúcidos apilados a pantalla completa; su número se ajusta para mantenerse entre 25 y 33 imágenes/s | la biblioteca gráfica indica un error |
| Temperatura | lectura cada segundo, con curva en pantalla | dos lecturas seguidas superan el límite |

El número de capas gráficas que aguanta es un buen punto de comparación entre dos consolas
del mismo modelo, o entre el antes y el después de una reparación.

## Archivos generados

- `fournaise/boot.log`: pasos del arranque. Adjúntalo a una issue si la pantalla se queda en negro o el menú indica «GPU: no disponible».
- `fournaise/fournaise_<modelo>_<fecha>.txt`: una línea cada 10 segundos (temperatura, imágenes/s, carga, errores).
  Cada línea se escribe en el disco al momento: si la consola se apaga sola, la última línea da la temperatura justo antes.

## Límites conocidos

- El límite por defecto (85 °C) es un punto de partida prudente, no un valor del fabricante. Calíbralo con una consola sana del mismo modelo.
- La prueba de memoria es parcial (de 1 a 1,5 GB), no los 8 GB completos.
- La carga gráfica pasa por la biblioteca OpenGL ES de la consola y sus shaders precompilados. Si no arranca, la aplicación cambia a una pantalla de emergencia: solo procesador y memoria.
- fat y Slim no se distinguen por software. Solo se detecta el hardware Pro, con un aviso si el paquete no corresponde.
- Si la temperatura no se puede leer, la parada automática no funciona (el menú lo indica).

## Compilar

Requisitos: clang, lld, make, Python 3 con Pillow y numpy, y la
[toolchain OpenOrbis](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) (v0.5.2).

```sh
export OO_PS4_TOOLCHAIN=/ruta/a/OpenOrbis/PS4Toolchain
make test     # pruebas de la lógica en PC
make all3     # genera dist/stresstest-fat.pkg, -slim.pkg y -pro.pkg
```

En una distribución reciente, la herramienta de empaquetado de la toolchain necesita
OpenSSL 1.1 y `DOTNET_SYSTEM_GLOBALIZATION_INVARIANT=1`.

### Organización del código

| Archivo | Función |
|---|---|
| `src/app.cpp` | menú, desarrollo de la prueba, pantallas, veredicto |
| `src/lang.cpp` | textos de la interfaz (inglés, francés, español) |
| `src/stress.cpp` | cargas de procesador y memoria con verificación |
| `src/gfx.cpp` | renderizado y carga gráfica |
| `src/swvideo.cpp` | pantalla de emergencia y registro de arranque |
| `src/canvas.cpp` | dibujo de la interfaz (texto, paneles, curva) |
| `src/report.cpp` | informe en USB o `/data` |
| `src/profile.h` | ajustes por modelo |
| `host/` | pruebas en PC y vista previa del renderizado sin consola |
| `tools/` | generación de la fuente, los gráficos y el valor de referencia |

Para sustituir un gráfico, coloca un archivo `sprite3.bin` en `assets_override/`
(formato: `FSPR`, anchura y altura en uint32, y después píxeles RGBA premultiplicados).

## Créditos

- [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain): compilación, empaquetado y módulos `libc.prx`, `libSceFios2.prx`, `right.sprx` incluidos en los paquetes.
- Fuente DejaVu Sans Mono Bold, integrada en `src/font_data.h`.

Este proyecto no está afiliado a Sony Interactive Entertainment. «PlayStation» y «PS4»
son marcas de su propietario. No contiene código ni archivos de Sony y solo sirve para
ejecutar una prueba de carga.
