<div align="center">

# 🔥 Fournaise

**Prueba de carga para PS4 para comprobar una consola tras una reparación** · fat · Slim · Pro

[English](README.md) · [Français](README.fr.md) · [**Español**](README.es.md)

![PlayStation 4](https://img.shields.io/badge/PlayStation_4-fat_Slim_Pro-003791?style=for-the-badge&logo=playstation&logoColor=white)
![Tested on PS4 Slim](https://img.shields.io/badge/tested_on-PS4_Slim-2ea44f?style=for-the-badge)
![GoldHEN](https://img.shields.io/badge/homebrew-GoldHEN-ffb000?style=for-the-badge)

![tech stack](https://skillicons.dev/icons?i=c,cpp,py)

</div>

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
