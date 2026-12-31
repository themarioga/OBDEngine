# Ejemplos

Cada fichero enseña una parte del motor y se puede leer por separado. Empieza por `01_hello.cpp`, que tiene todos los pasos; los demás usan `example.h` para lo que se repite (ventana, shader, cámara y teclado).

```sh
cd examples
make 01_hello        # compila y ejecuta un ejemplo
make -j              # compila todos en build/
make VIDEO=1 15_video
```

O con `run.sh`, desde cualquier carpeta, que además comprueba las dependencias y activa el vídeo cuando hace falta:

```sh
./run.sh             # muestra la lista y pregunta
./run.sh 4           # por número, o por nombre: ./run.sh lights
./run.sh all         # todos, uno tras otro
./run.sh -b          # solo compila
```

Se ejecutan desde esta carpeta, porque las rutas de los datos son relativas. Se cierran con ESC (el primero, cerrando la ventana), y los controles de cada uno salen en la terminal.

| Ejemplo | Qué enseña |
|---|---|
| `01_hello` | El programa mínimo, paso a paso, y qué hay que borrar al terminar |
| `02_transforms` | Mover, girar y escalar; grupos con nodos de escena; ocultar |
| `03_materials` | Colores, brillo, opacidad, las cuatro texturas (difusa, oclusión, especular y alfa) y materiales compartidos |
| `04_lights` | Luces puntuales, direccionales y focos, atenuación, encender y apagar |
| `05_cameras` | Varias cámaras, perspectiva y paralela, campo de visión, cambio de tamaño de la ventana |
| `06_animation` | Animaciones con un modelo por fotograma |
| `07_terrain` | Terreno desde un mapa de alturas, altura en un punto y punto bajo el ratón |
| `08_picking` | Seleccionar objetos y animaciones con el ratón |
| `09_skybox` | Cielo con seis imágenes |
| `10_billboards` | Barras de vida orientadas a la cámara, que siguen a sus unidades |
| `11_images` | Imágenes en pantalla y paso de coordenadas del mundo a la pantalla |
| `12_shaders` | Shaders propios para una parte de la escena, con uniforms propios |
| `13_resources` | Escena en JSON, carga de modelos en otro hilo y cómo liberarlos |
| `14_performance` | 3.600 objetos; activar y desactivar las optimizaciones |
| `15_video` | Vídeo con FFmpeg, a la velocidad correcta, en toda la pantalla o en una esquina |
| `16_particles` | Fuego, fuente, nieve y un aura con partículas, y un afector propio |

## Dependencias

GLFW, OpenGL, glm, nlohmann/json y las cabeceras de FFmpeg, que hacen falta siempre; sus bibliotecas, solo con `VIDEO=1`. En Debian y Ubuntu:

```sh
sudo apt install g++ make libglfw3-dev libgl-dev libglm-dev nlohmann-json3-dev \
	libavformat-dev libavcodec-dev libavfilter-dev libavdevice-dev libswresample-dev libswscale-dev libavutil-dev
```

- Si las cabeceras están en otra carpeta: `make DEPS="/ruta/include /otra/ruta"`.
- `aabbtree` no está en el repositorio. Por defecto se usa el sustituto de los tests: el motor solo necesita su tipo `aabb::AABB`. Para usar la real: `make AABBTREE=/carpeta/que/contiene/aabbtree`.

## Cosas del motor que conviene saber

- **Transformaciones:** cada entidad se escala, gira y se mueve, en ese orden, y después se le aplica lo mismo de su nodo de escena. Ver `02_transforms`.
- **Shaders propios:** `fragmentShader.glsl` espera la posición y la normal en coordenadas del mundo. Si tienes una copia antigua de `vertexShader.glsl`, actualízala a la vez.
- **Errores:** si falta un fichero o un shader no compila, el motor lanza `OBDError`. Si no se captura, el programa termina. Las cargas en otro hilo lo lanzan desde `draw()`. Ver `13_resources`.
- **Transparencias:** `setOpacity` hace translúcido un material. Lo que la usa o tiene textura alfa, las partículas y los `OBDBillboard` se dibujan después de lo opaco, de atrás adelante. Una imagen o un vídeo van encima de lo que hay antes en la escena. Si es tu shader el que hace transparente un objeto, llama a `setTransparent(true)` en su material.
- **Selección:** la caja de cada objeto lo sigue siempre, la de una animación es la del fotograma que se ve, y el rayo va en coordenadas del mundo. Ver `08_picking`.
- **Tamaño de la ventana:** cuando cambie, llama a `setWindowSize` con el tamaño en píxeles; las cámaras, las imágenes y el viewport se adaptan. Ver `01_hello`.

## Datos

`data/make_data.py` genera los modelos y las imágenes. `data/video.mp4` es el patrón de prueba de FFmpeg:

```sh
ffmpeg -f lavfi -i testsrc2=size=320x180:rate=25:duration=4 -c:v mpeg4 -q:v 8 -pix_fmt yuv420p video.mp4
```

`make test` en `tests/` ejecuta todos los ejemplos sin ventana, salvo el de vídeo.
