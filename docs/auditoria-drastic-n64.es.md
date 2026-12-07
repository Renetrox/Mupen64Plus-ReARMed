# Auditoría experimental de DraStic y Mupen64Plus-ReARMed

Rama `test/simd-geometry`, revisión de partida `10de43eabde08d0dbcd2751d212e3bdec9fbc0c7`. Comparación con [melonDS-ReARMed](https://github.com/Renetrox/melonDS-ReARMed/tree/test/simd-rasterizer), árbol local `c697608`. La [documentación previa](../../Rasterizer-Optimization.md) cubre los antecedentes; los cambios del núcleo se basan en el código abierto local.

## Hallazgos confirmados

- Verifiqué el SHA-256 del ELF AArch64 DraStic r2.5.2.0 (`6e11511907f2188863f68434484d8e1fb70c6c4b597512bed02d38f60370ac11`) y volví a desensamblar `[0x6c7a4,0x6c844)` con [el script local](../../investigacion/drastic-llvm-dis.py). La ruta llamada desde geometría desentrelaza bytes, guarda unión e intersección por posición y, además, acumula una reducción de las intersecciones no nulas a través de los grupos. La reducción final en `0x6c7f8–0x6c80c` condiciona el salto de `0x6c810`; el recorrido que comienza en `0x6c814` repite las operaciones por posición con cargas escalares de cuatro bytes. Se confirma que un resumen vectorial dirige el control. El significado de los bytes y el resultado gráfico que evita la rama siguen abiertos.
- El candidato a rasterizador de DraStic en `0x70490` realiza productos enteros ensanchados, selección por máscara y empaquetado en bloques. La inicialización 3D construye dos tablas de cocientes. Su consumo como recíprocos durante la interpolación sigue sin establecerse. [Renderizado de DraStic](../../Renderer.md)
- El frameskip observado en DraStic evita preparación de descriptores 2D bajo condiciones y conserva actualizaciones del planificador. El recompilador usa una tabla rápida de 1024 posiciones, verificación de clave, enlaces directos y presupuesto temporal residente en registro para alternar contextos emulados. Esto confirma planificación de CPUs invitadas; queda abierta la distribución del rasterizado entre hilos anfitriones. [Frameskip](../../Frameskip.md) · [JIT](../../JIT.md) · [Planificador](../../CPU-Scheduler.md)
- melonDS-ReARMed ofrece rutas escalares y SIMD de cobertura y composición con pruebas de planos y salida Libretro. Su formato de píxel, redondeo, cobertura y profundidad pertenecen a NDS. Las pruebas por etapas y las comparaciones de salidas sirven también para un RDP de N64.

## Auditoría y cambios implementados

- gles2n64 usa NEON en AArch64 y SSE2 en x86-64 para productos matriciales y transformación de vértices. La opción Libretro se actualiza junto con las demás y arranca desactivada. Multiplica con un W de entrada implícito de 1 y conserva el orden escalar de la cuarta columna en el código. Bajo `-Ofast` el compilador puede reordenar y vectorizar operaciones incluso con la opción desactivada. La tolerancia en coordenadas por sí sola no garantiza igualdad al cruzar un límite de recorte, ni cubre iluminación, caras o profundidad durante el juego.
- La ruta de matrices DMA de gles2n64 podía entregar la primera matriz como entrada y salida. El cálculo escalar podía releer datos ya sobrescritos, mientras la ruta vectorial cargaba la matriz de entrada antes de escribirla. El índice cero usa ahora el temporal del auxiliar existente `MultMatrix2`. Se añadió una comparación del producto en sitio con el producto en un búfer distinto, para ambos valores de la opción.
- Glide64 convierte ARGB1555 a RGB5_A1 con un recorrido contiguo en sitio que el compilador puede vectorizar. Cada salida es una rotación de un bit del texel de entrada; se mantienen formato GL, tamaño y ruta de caché. El recorrido anterior comenzaba por el índice igual al total y tocaba un texel fuera del tramo lógico. La prueba cubre los 65 536 valores, tamaños vacíos y cortos, cola, inicio desalineado para SIMD y sentinelas de ambos extremos. El cambio se limita a esta conversión; otras ramas del conversor tienen recorridos semejantes que requieren auditoría aparte.

## Hipótesis y próximos experimentos medibles

| Área | Código abierto y validación propuesta |
| --- | --- |
| Geometría y trabajo redundante | gles2n64 combina matrices bajo `CHANGED_MATRIX` y agrupa índices antes de `OGL_DrawTriangles`. Glide64 también evalúa flags de descarte antes de someter geometría. Medir frecuencia de cambios y tramos rechazados antes de probar resúmenes por bloque, inspirados en la rama observada en DraStic. Mantener las mutaciones de color, profundidad e imagen que afectan comandos posteriores. |
| Texturas, memoria y caché | Glide64 separa `GetTexInfo`, búsqueda de caché, `LoadTex` y carga en Glitch64; gles2n64 llama a `TextureCache_Update` cuando cambia el estado. Rice ofrece una tercera referencia de caché y carga. Medir bytes convertidos, fallos y subidas evitables; experimentar por formato y con claves que incluyan TMEM, TLUT, dimensiones y dependencias de framebuffer. Distinguir localidad confirmada en el ELF de una política global de caché todavía desconocida. |
| Software e hilos | Angrylion ya agrupa comandos y lanza trabajadores en `n64video.c` con barreras. Su mejor candidato inicial es un filtro SIMD de tramos aptos para una misma especialización; las dependencias de cobertura, profundidad, mezcla, memoria oculta y ruido deben conservarse. Comparar RAM y salida VI bit a bit, y medir 1, 2 y 4 trabajadores en los equipos objetivo. |
| Diferido y frameskip | Usar el batching actual de gles2n64 y las barreras del RDP de Angrylion como referencia. Glide64 distingue presentación y descarte de comandos de raster en rutas de frameskip de la rama. Antes de ampliar descartes, comprobar escrituras visibles para CPU, framebuffer, lecturas, sincronización RDP y VI, audio y avance de juego. Una imagen duplicada no demuestra trabajo ahorrado. FZ proporciona la referencia de políticas por plugin y juego que la base de opciones ya documenta. [Mupen64Plus AE/FZ](https://github.com/fzurita/mupen64plus-ae/tree/fz-master) |
| Recompilador | Perfilar enlaces directos, fallos de búsqueda e invalidación en `mupen64plus-core/src/device/r4300/new_dynarec`. Comparar el coste de saltos indirectos con la tabla rápida observada en DraStic. Conservar excepciones, ranuras de retardo, TLB y código automodificable. |
| Resolución y calidad | Comparar los filtros de Rice y gles2n64, el escalado nativo configurable de GLideN64 y la salida VI de Angrylion. Medir render interno nativo con escalado de presentación frente a un aumento moderado de resolución interna. Incluir lecturas de framebuffer, bordes, HUD y profundidad, que tienen costes y efectos distintos. |

La ganancia total de DraStic por etapa sigue abierta sin un perfil de tiempos equivalente. En Orange Pi 4A, ejecutar sobre Cortex-A55 real con su controlador GLES y frecuencia registrada. En ambos destinos repetir escenas intensivas en vértices, texturas y framebuffer con misma configuración, capturas comparables y tiempos de fotograma; una prueba mediante QEMU solo valida resultados aritméticos.

## Verificación

- Con GCC 12 pasaron 20 000 pares de matriz y vértice, tanto bit a bit con `-O2 -fno-fast-math -ffp-contract=off` como dentro de la tolerancia documentada con `-Ofast`. Incluye el cálculo en sitio en ambos modos. Se ejecutó SSE2 nativo en un Pentium T4500 y NEON bajo QEMU AArch64 (`-mcpu=cortex-a55` en GCC y `-cpu max` en QEMU).
- La prueba exhaustiva de textura pasó en ambos conjuntos de instrucciones. AddressSanitizer y UndefinedBehaviorSanitizer también pasaron en x86-64. El objeto de Glide64 contiene desplazamientos vectoriales SSE2 para esta conversión.
- `rebuild_check` de Craft Anything aprobó la compilación de la aplicación de investigación y su captura de 960 × 640. El paso de Cargo también compila el núcleo x86-64; las pruebas Libretro se ejecutaron aparte.
- El núcleo Linux x86-64 se compiló con `make -j2 FORCE_GLES=1`. En RetroArch requiere una compilación del frontend con OpenGL ES. Para probar la geometría, seleccionar **gln64** y cambiar **Experimental SIMD Geometry**, con frameskip desactivado.

### Medición aislada de geometría

Pentium T4500 a 2,30 GHz, GCC 12, `-Ofast -fPIC`. Se alternaron tres pasadas por modo para 4 millones de operaciones por pasada, con entradas regeneradas de forma determinista y tiempo de CPU de proceso.

| Operación | SIMD desactivado | SIMD activado |
| --- | ---: | ---: |
| Multiplicación matricial | 255,54 ms | 91,14 ms |
| Transformación de vértice | 56,34 ms | 36,95 ms |

Son medianas de los kernels aislados y excluyen el RSP, el dibujo, las texturas y la presentación. El objeto de x86-64 confirma que GCC también emite multiplicaciones empaquetadas en la ruta desactivada; la diferencia mide los intrínsecos explícitos frente a la estrategia del compilador.

```sh
cc -Ofast -fPIC -Igles2n64/src tests/gles2n64_geometry_bench.c \
  gles2n64/src/3DMath.c -o /tmp/n64-geometry-bench
/tmp/n64-geometry-bench
```

### RetroArch en x86-64

RetroArch GLES2 1.22.2, Mesa llvmpipe con un trabajador, Pentium T4500. Super Mario 64 estadounidense (CRC `635A2BFF 8B022326`), gles2n64, recompilador Ari64, 320 × 240, frameskip y sincronización de video y audio desactivados, 180 cuadros de frontend sin controles. Configuración y datos del frontend aislados. Las seis capturas de la pantalla inicial coincidieron byte a byte (SHA-256 `b10290a114dec9410bdb83f85823276e2ad6a5694d2cea99da706b00719dede2`).

| Pasada | SIMD | Tiempo transcurrido (s) | CPU usuario + sistema (s) |
| ---: | --- | ---: | ---: |
| 1 | Desactivado | 10,940 | 3,876 |
| 2 | Activado | 8,278 | 3,616 |
| 3 | Activado | 9,314 | 3,607 |
| 4 | Desactivado | 9,262 | 3,547 |
| 5 | Desactivado | 9,637 | 3,631 |
| 6 | Activado | 8,283 | 3,590 |

Las medianas de CPU fueron 3,631 s desactivado y 3,607 s activado. El tiempo transcurrido incluye el arranque, la captura PNG y una compilación ARM64 concurrente. La escena corta y la dispersión impiden atribuirle una mejora de rendimiento general al selector.

Para reproducir la comparación, usar un archivo de opciones aislado con `parallel-n64-gfxplugin = "gln64"`, `parallel-n64-frameskip = "disabled"`, `parallel-n64-gles2n64-frameskip = "0"` y `parallel-n64-screensize = "320x240"`. Alternar `parallel-n64-gln64-simd-geometry` entre `disabled` y `enabled`. Medir el comando en cada pasada y comparar los hashes de las capturas.

```sh
retroarch -c bench.cfg -L ./mupen64plus_rearmed_libretro.so \
  --max-frames=180 --max-frames-ss --max-frames-ss-path="$PWD/frame.png" \
  "/ruta/al/juego.z64"
```

Glide64 también completó 180 cuadros y capturó la pantalla inicial a 320 × 240 en el mismo entorno (SHA-256 `85dd4a03bbb02f086892ac49deab198619ea3061ed2d8f1efd36a083e654e0b0`). La prueba exhaustiva comprueba la conversión directamente; el arranque comprueba la integración del plugin.

### Núcleos para evaluación

| Plataforma Linux | Archivo | SHA-256 |
| --- | --- | --- |
| x86-64 | [mupen64plus_rearmed_libretro.so](../mupen64plus_rearmed_libretro.so) | `7094bea1418c7f10122c11f7501f67e50347addbc56d503ccd3968d3f2f409bc` |
| AArch64 Cortex-A55 | [mupen64plus_rearmed_libretro_aarch64.so](../mupen64plus_rearmed_libretro_aarch64.so) | `3205ccaf7963de5014ae2d85d379dc9e16e339a163bfa71664f4265937bc8202` |

Ambos exportan y responden con la API Libretro 1. El núcleo AArch64 se compiló con GCC 12, `ARCH=aarch64 platform=unix FORCE_GLES=1`, `-mcpu=cortex-a55` y un sysroot Debian ARM64. QEMU verificó carga dinámica y las pruebas NEON. La ejecución de juegos y la medición de tiempos en Orange Pi 4A física quedan pendientes.
