# Auditoría de gles2n64 frente a FZ v308

Base de trabajo: `b2da3d5f1084667e615e96b52aaa62b089b8c36a` (rama publicada
`test/simd-geometry`). Referencia: [fz-master-v308](https://github.com/fzurita/mupen64plus-ae/tree/fz-master-v308),
`9f2dc503e`. No se incorporan commits privados posteriores de Craft.

## Compatibilidad

* La CRC de microcódigos de FZ usa semilla interna 0xffffffff y XOR final
  0xffffffff. La API encoding_crc32 invierte entrada y salida: el argumento
  equivalente es 0. Para 4096 bytes que repiten 0..255 la CRC canónica es
  a2912082; la llamada anterior devuelve 9a72df6c. La tabla de ReARMed se
  conserva, incluido F3DSWSE y F3DJFG. La búsqueda con la semilla histórica
  queda al final, si fallan CRC canónica y texto. Se registra el resultado.
* El reinicio de RSP libera identificaciones anteriores y restablece el
  tipo y fallback; la lectura de texto se limita a RDRAM.
* La ruta DMA no añadía el triángulo. Se restaura la llamada con índices
  y longitud validados y lectura alineación-independiente. Cada triángulo
  se dibuja antes de modificar los UV o el culling del siguiente, ya que
  ReARMed no dispone del remapeo de vértices de FZ. Este camino prioriza
  corrección, no reducción de draw calls.

## Rendimiento

Se añade `parallel-n64-gln64-texture-lookup` (Experimental Texture Lookup),
desactivada por defecto. Una tabla de 256 pistas CRC recuerda el objeto más
recientemente activado de cada ranura. La comparación de todos los parámetros
y el recorrido LRU original siguen siendo la autoridad. Se invalida la tabla
al insertar/eliminar, al reiniciar y ante movimientos de texturas framebuffer.
No se consulta la tabla si la emulación framebuffer está habilitada.
Se anulan punteros de las unidades al desalojar y se evita volver a liberar
la textura dummy al cerrar. No cambia el cálculo CRC de texturas.

En una carga sintética reproducible de 20 000 consultas, con colisiones y
distintos metadatos para una misma CRC, el resultado fue idéntico en todas:
2 571 276 comparaciones del LRU frente a 142 785 con pistas (94,45 % menos).
No mide tiempo de GPU, FPS ni juegos reales.

FZ tiene remapeo de índices para conservar vértices pendientes y procesa
cuatro vértices por bloque (incluye iluminación y normales). No se porta
ciegamente: ReARMed ya vectoriza las transformaciones mediante SSE2/NEON,
y también conserva rutas de iluminación puntual, look-at, DMA y framebuffer
que requieren equivalencia completa. Se difiere el remapeo general hasta
medir el número y tamaño de draw calls reales. El NEON ensamblador de FZ
se habilita para armeabi-v7a, no para AArch64. El frameskip de FZ ya existe
en ReARMed. No se modifica Glide64, Rice ni el recompilador.

## Validación

```sh
sh tests/gles2n64_fz_compat.sh
sh tests/gles2n64_texture_lookup.sh
```

Pruebas locales x86-64 con ASan/UBSan (LSan deshabilitado por restricciones
del entorno): CRC canónica, fallback, reinicio, límites DMA, UV/culling,
evicción y cierre simulado, equivalencia de pistas. Además, 20 000 parejas
matriz/vértice SSE2 y prueba de empaquetado de texturas Glide64.
Compilación local OpenGL x86-64 mediante `make -j2 WITH_DYNAREC=`:
sin errores de enlace; no se dispone de NASM ni hardware ARM64 local.
El flujo CI de esta rama prueba y genera núcleos con dynarec x86-64 OpenGL
y ARM64 GLES, este último con `-mcpu=cortex-a55`. La compilación CI usa
contenedores Debian 12 para no exigir una glibc más nueva que la del PC
y la Orange Pi del usuario; no requiere Docker en sus equipos.

No hay validación gráfica con ROMs, ni resultados de FPS. Probar primero
Killer Instinct Gold con el frameskip desactivado y registrar microcódigos;
Diddy Kong Racing y Jet Force Gemini para DMA; luego comparar la opción
de búsqueda de texturas activada/desactivada en la misma escena, resolución
y configuración. No mezclar con main ni reemplazar los binarios locales
de Craft antes de conservar una copia.
