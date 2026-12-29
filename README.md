# OBDEngine
Open Bit Draw Engine repository.

Motor OpenGL creado para la asignatura de Técnicas Avanzadas de Gráficos de 4º del grado de Ingeniería Multimedia de la Universidad de Alicante.

Para ver lo que puede hacer y cómo se usa, consulta los [ejemplos](examples/README.md).

## Compilar e instalar

`make` compila el motor como biblioteca compartida, con el módulo de vídeo, y `make install` la instala con sus cabeceras y shaders. Necesita las [dependencias de los ejemplos](examples/README.md#dependencias).

```sh
make -j
make install PREFIX=$HOME/.local     # solo para tu usuario
sudo make install                    # para todos, en /usr/local
make uninstall PREFIX=$HOME/.local   # con el mismo PREFIX que al instalar
make clean                           # borra lo compilado
```

`uninstall` y `clean` borran fichero por fichero solo lo que crea este `Makefile`; si una carpeta tiene algo más, la conservan y avisan.

- `VIDEO=` (vacío) compila sin vídeo y sin enlazar FFmpeg. Usa el mismo valor al compilar y al instalar.
- `AABBTREE=/carpeta/que/contiene/aabbtree` usa la biblioteca real en vez del sustituto de los tests.

Para usarla en un programa:

```sh
P=$HOME/.local
g++ -std=c++11 main.cpp -o main -I$P/include/OBDEngine -DGL_GLEXT_PROTOTYPES -DUSEVIDEO \
	-L$P/lib -Wl,-rpath,$P/lib -lOBDEngine -lglfw -lGL
```

Quita `-DUSEVIDEO` si la compilaste sin vídeo. Con `pkg-config`, esas opciones salen de `PKG_CONFIG_PATH=$P/lib/pkgconfig pkg-config --cflags --libs OBDEngine`. Los shaders quedan en `$P/share/OBDEngine/shaders`.
