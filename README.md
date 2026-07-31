# Pseudo-Batching Demo (Allegro 5)

Demo interactiva en C++ que compara, en tiempo real, el renderizado
convencional (un draw call por sprite) contra una arquitectura de
pseudo-batching (batching manual + texture atlas + frustum culling +
buffer pooling), implementada utilizando la biblioteca **Allegro 5**.

La aplicación permite medir el rendimiento de ambas técnicas bajo
diferentes cantidades de sprites para obtener datos experimentales
utilizados en la evaluación del rendimiento.

---

# Requisitos (Ubuntu)

```bash
sudo apt update
sudo apt install build-essential cmake pkg-config \
liballegro5-dev \
liballegro-image5-dev \
liballegro-font5-dev \
liballegro-ttf5-dev \
liballegro-primitives5-dev
```

---

# Compilar

```bash
cd pseudo_batching_demo
mkdir -p build
cd build

cmake ..
make -j$(nproc)
```

El ejecutable se generará como:

```bash
./pseudo_batching_demo
```

---

# Controles

| Tecla | Acción |
|--------|--------|
| ↑ / ↓ | Cambiar la cantidad de sprites |
| ESPACIO | Alternar entre renderizado tradicional y pseudo-batching |
| R | Reiniciar las mediciones |
| ESC | Salir de la aplicación |

---

# Obtención de resultados

Para cada cantidad de sprites:

1. Ejecutar el modo tradicional.
2. Esperar a que se complete el muestreo.
3. Cambiar al modo pseudo-batching.
4. Esperar nuevamente a que finalice el muestreo.
5. Registrar los tiempos promedio obtenidos.

Al cerrar la aplicación, la tabla de resultados puede imprimirse en consola
para su utilización en tablas o gráficas del trabajo de investigación.

---

# Estructura del proyecto

```
pseudo_batching_demo/
├── CMakeLists.txt
├── README.md
├── include/
│   ├── Benchmark.hpp
│   ├── SpriteBatcher.hpp
│   └── TextureAtlas.hpp
└── src/
    ├── main.cpp
    ├── SpriteBatcher.cpp
    └── TextureAtlas.cpp
```

---

# Componentes principales

### Benchmark

Registra los tiempos de renderizado y calcula promedios para comparar
ambos modos de renderizado.

### SpriteBatcher

Implementa el pseudo-batching agrupando múltiples sprites para reducir
el número de llamadas de dibujo realizadas por fotograma.

### TextureAtlas

Gestiona un atlas de texturas para evitar cambios frecuentes de textura
durante el proceso de renderizado.

---

# Técnicas implementadas

- Batching manual.
- Texture Atlas.
- Buffer Pooling.
- Frustum Culling.
- Comparación de rendimiento entre renderizado convencional y pseudo-batching.

---

# Objetivo

El propósito de esta aplicación es evaluar el impacto del pseudo-batching
en el rendimiento del renderizado 2D utilizando **Allegro 5**, comparándolo
con el método tradicional de dibujar cada sprite individualmente.