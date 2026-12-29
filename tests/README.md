# Tests

```sh
make test                   # todo, en paralelo
make unit | image | obj | examples   # solo una parte
make bench                  # mediciones; con BENCH_FLAGS=--gpu usa la GPU real
```

Si las cabeceras de glm, GLFW, FFmpeg o nlohmann/json no están en las rutas del sistema, indícalas:

```sh
make test DEPS="/ruta/include /ruta/include/x86_64-linux-gnu"
```

| Parte | Qué comprueba |
|---|---|
| `unit` | Comportamiento, propiedad de la memoria y llamadas a OpenGL. Usa un OpenGL y un FFmpeg simulados (`fake/`) y AddressSanitizer |
| `image` | Dibuja escenas con los shaders reales y las compara con `reference/*.tga`. Necesita EGL y Mesa (llvmpipe), pero no una ventana |
| `obj` | Lo que lee el cargador de OBJ, comparado con `reference/obj.txt` |
| `examples` | Que los de `../examples` se ejecutan sin errores de OpenGL y dibujan algo, pulsando sus teclas y con clics. Usa un GLFW simulado (`fake/glfw.cpp`) y no incluye el de vídeo. Las imágenes quedan en `build/<ejemplo>.tga` |

- Si una imagen no coincide, la obtenida queda en `build/<escena>.tga`.
- `make reference` regenera las referencias. Úsalo solo cuando el resultado **deba** cambiar, y revisa las diferencias antes del commit.
- Al usar una función nueva de OpenGL hay que añadirla a `fake/gl.c`.
- `aabbtree` no está en el repositorio: `stubs/` tiene un sustituto mínimo.
- El motor termina con código 0 también al fallar, así que una prueba solo pasa si llega a `PASS()`.
