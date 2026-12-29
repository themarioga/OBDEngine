# Ejemplos

Cada fichero enseña una parte del motor y se puede leer por separado. Empieza por `01_hello.cpp`, que tiene todos los pasos; los demás usan `example.h` para lo que se repite (ventana, shader, cámara y teclado).

```sh
cd examples
make 01_hello        # compila y ejecuta un ejemplo
make -j              # compila todos en build/
make VIDEO=1 15_video
```

Se ejecutan desde esta carpeta, porque las rutas de los datos son relativas. Se cierran con ESC (el primero, cerrando la ventana), y los controles de cada uno salen en la terminal.

| Ejemplo | Qué enseña |
|---|---|
| `01_hello` | El programa mínimo, paso a paso, y qué hay que borrar al terminar |
| `02_transforms` | Mover, girar y escalar; grupos con nodos de escena; ocultar |
| `03_materials` | Colores, brillo, las cuatro texturas (difusa, oclusión, especular y alfa) y materiales compartidos |
| `04_lights` | Luces puntuales y direccionales, atenuación, encender y apagar |
| `05_cameras` | Varias cámaras, perspectiva y paralela, campo de visión, cambio de tamaño de la ventana |
| `06_animation` | Animaciones con un modelo por fotograma |
| `07_terrain` | Terreno desde un mapa de alturas, altura en un punto y punto bajo el ratón |
| `08_picking` | Seleccionar objetos con el ratón |
| `09_skybox` | Cielo con seis imágenes |
| `10_billboards` | Barras de vida orientadas a la cámara |
| `11_images` | Imágenes en pantalla y paso de coordenadas del mundo a la pantalla |
| `12_shaders` | Shaders propios para una parte de la escena, con uniforms propios |
| `13_resources` | Escena en JSON y carga de modelos en otro hilo |
| `14_performance` | 3.600 objetos; activar y desactivar las optimizaciones |
| `15_video` | Vídeo con FFmpeg, a la velocidad correcta |

No hay ejemplo de partículas porque `OBDParticleSystem` está sin terminar.

## Dependencias

GLFW, OpenGL, glm, nlohmann/json y las cabeceras de FFmpeg, que hacen falta siempre; sus bibliotecas, solo con `VIDEO=1`. En Debian y Ubuntu:

```sh
sudo apt install g++ make libglfw3-dev libgl-dev libglm-dev nlohmann-json3-dev \
	libavformat-dev libavcodec-dev libavfilter-dev libavdevice-dev libswresample-dev libswscale-dev libavutil-dev
```

- Si las cabeceras están en otra carpeta: `make DEPS="/ruta/include /otra/ruta"`.
- `aabbtree` no está en el repositorio. Por defecto se usa el sustituto de los tests, que devuelve todas las cajas y no solo las que toca el rayo; `08_picking` funciona con los dos. Para usar la real: `make AABBTREE=/carpeta/que/contiene/aabbtree`.

## Cosas del motor que conviene saber

- **Transformaciones:** cada entidad aplica rotación, traslación y escala, en ese orden, y la de su padre va antes que la suya. Por eso la escala también multiplica la posición. Ver `02_transforms`.
- **Luces:** el shader por defecto mide su posición desde la cámara, y sus normales no giran con el objeto. `12_shaders` tiene un shader que lo hace en coordenadas del mundo.
- **`setScale`** solo es correcta la primera vez; para cambiar la escala después, usa `scale`.
- **Errores:** si falta un fichero, el motor lo escribe en la terminal y termina.

## Datos

`data/make_data.py` genera los modelos y las imágenes. `data/video.mp4` es el patrón de prueba de FFmpeg:

```sh
ffmpeg -f lavfi -i testsrc2=size=320x180:rate=25:duration=4 -c:v mpeg4 -q:v 8 -pix_fmt yuv420p video.mp4
```

`make test` en `tests/` ejecuta todos los ejemplos sin ventana, salvo el de vídeo.
