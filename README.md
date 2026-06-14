cat > README.md << 'EOF'
# Proyecto II: Procesamiento de Imágenes en Paralelo

## Curso
- **Siglas:** CI-0117 — Programación Paralela y Concurrente
- **Ciclo:** I-2026
- **Profesor:** Christian Asch 
- **EStudiantes:** Paula Sofia Grell Araya y Jeremy Valverde.

## Descripción

Pipeline de procesamiento de imágenes en escala de grises (formato PGM) que aplica cinco filtros distintos en secuencia. El proyecto implementa una versión serial como base, con versiones paralelas en OpenMP y MPI planificadas para la Fase 2.

## Compilación

### Requisitos
- GCC con soporte C99
- make
- Python 3 (Es para la generación de imágenes de prueba)

### Comandos

```bash
make serial    # Compilar versión serial
make test      # Compilar y ejecutar prueba rápida
make clean     # Eliminar archivos compilados
make help      # Ver targets disponibles
```

## Ejecución

### Sintaxis

```bash
./pipeline_serial <entrada.pgm> <salida.pgm> [filtro1] [filtro2] ...
```

### Filtros disponibles

| Filtro | Sintaxis | Descripción |
|--------|----------|-------------|
| Brillo | `brightness:DELTA` | Suma DELTA a cada píxel, recorta a [0, 255] |
| Umbralización | `threshold:T` | Píxeles >= T se vuelven 255, el resto 0 |
| Desenfoque | `blur:N` | Promedio de ventana NxN centrada en cada píxel |
| Nitidez | `sharpen` | Convolución 3x3 con kernel de realce |
| Bordes | `edges` | Operador Sobel con dos kernels 3x3 |

### Ejemplos

```bash
# Un solo filtro
./pipeline_serial entrada.pgm salida.pgm brightness:30

# Múltiples filtros en secuencia
./pipeline_serial entrada.pgm salida.pgm blur:5 sharpen edges

# Pipeline completo con los 5 filtros
./pipeline_serial entrada.pgm salida.pgm brightness:20 threshold:128 blur:5 sharpen edges
```

### Generar imágenes de prueba

Las imágenes de prueba son degradados diagonales de los tres tamaños que pide el proyecto:

```bash
python3 -c "
import os
os.makedirs('test_images', exist_ok=True)
for size in [512, 2048, 8192]:
    with open(f'test_images/gradient_{size}x{size}.pgm', 'wb') as f:
        f.write(f'P5\n{size} {size}\n255\n'.encode())
        for r in range(size):
            for c in range(size):
                f.write(bytes([min(255, int((r+c)*255/(2*size)))]))
    print(f'Creada: gradient_{size}x{size}.pgm')
"
```

## Biblioteca PGM (cuerpo docente)

La lectura y escritura de archivos PGM se realiza con la mini-biblioteca provista por el cuerpo docente (`pgm.c` / `pgm.h`), **sin modificarla**. Su API es:

```c
uint8_t *pgm_read(const char *filename, int *rows, int *cols);
int      pgm_write(const char *filename, const uint8_t *img, int rows, int cols);
```

`pgm_read` devuelve un arreglo contiguo de `uint8_t` reservado con `malloc`, y escribe las dimensiones en `rows` y `cols`. Soporta PGM ASCII (P2) y binario (P5) al leer, y siempre escribe en binario (P5). El llamador es responsable de liberar la memoria.

Como `pgm.c` es código externo que no debe modificarse, se compila con la bandera `-Wno-unused-result` para silenciar los avisos propios de esa biblioteca, mientras que el código propio del proyecto sí se compila con `-Wall -Wextra`.

## Decisiones de Diseño

### Representación de la imagen

La imagen se almacena como un arreglo contiguo y unidimensional de `uint8_t` de tamaño `rows * cols`, tal como lo devuelve la biblioteca del profe. Se accede a cada píxel mediante `img[f * cols + c]`. Esta representación garantiza que los datos estén contiguos en memoria (buen comportamiento de caché al recorrer filas) y facilita la distribución por franjas de filas en MPI, ya que el arreglo se puede dividir sin reorganizar datos.

### Firma de los filtros

Cada filtro tiene la forma:

```c
void filter_xxx(const uint8_t *src, uint8_t *dst, int rows, int cols, ...);
```

Es decir, recibe un buffer de entrada de solo lectura y un buffer de salida **ya reservado por el llamador**, y solo escribe en él. Los filtros **no reservan memoria internamente ni devuelven punteros**.

Esta decisión es deliberada de cara a la Fase 2: en OpenMP evita asignaciones repetidas dentro de regiones paralelas, y en MPI permite que cada proceso opere sobre su propia franja de memoria sin que el filtro tenga que conocer la estructura global de la imagen. La gestión de memoria queda centralizada en el driver.

### Pipeline con doble buffer (ping-pong)

El driver `main.c` reserva **dos buffers** del tamaño de la imagen: `buf_a` (que inicia con la imagen leída) y `buf_b`. En cada filtro, la entrada es uno de los buffers y la salida es el otro; tras aplicar el filtro, los punteros `src` y `dst` se intercambian. Así, la salida de un filtro se convierte en la entrada del siguiente sin reservar memoria nueva en cada paso.

Solo se reservan dos bloques físicos en todo el pipeline, sin importar cuántos filtros se apliquen. Al finalizar se liberan exactamente esos dos bloques (`buf_a` y `buf_b`), no los punteros `src`/`dst`, que solo son alias de esos bloques.

### Separación entrada/salida

Ningún filtro modifica su buffer de entrada in situ. Esto es necesario porque los filtros de ventana (blur, sharpen, edges) leen píxeles vecinos: si se sobrescribiera la entrada durante el procesamiento, los vecinos ya modificados corromperían el cálculo de los píxeles aún no procesados. El esquema de doble buffer garantiza que entrada y salida sean siempre bloques distintos.

### Manejo de bordes

Se implementaron dos estrategias según el tipo de filtro:

- **Desenfoque de caja:** la ventana se recorta a los límites válidos de la imagen. El promedio se divide entre el número real de vecinos sumados, no entre NxN. Esto evita artefactos oscuros en los bordes sin necesidad de padding.
- **Nitidez:** los píxeles del borde (primera/última fila y columna) se copian directamente de la entrada sin aplicar el kernel, ya que no tienen vecindad completa de 3x3.
- **Sobel:** los píxeles del borde se fijan a 0, que es la convención estándar para el operador cuando no hay vecindad completa.

### Kernels utilizados

**Nitidez (Sharpening):**

Para la magnitud del gradiente en Sobel se usa la aproximación `M = |Gx| + |Gy|` en lugar de `sqrt(Gx² + Gy²)`. Esta aproximación evita la raíz cuadrada (más rápida) y produce resultados visualmente equivalentes para detección de bordes.

### Parsing de argumentos

El pipeline acepta filtros en formato `nombre:parametro` (para filtros con parámetro) o simplemente `nombre` (para filtros sin parámetro). El carácter `:` separa el nombre del valor numérico, que se convierte con `atoi`. Los filtros se aplican en el orden exacto en que aparecen en la línea de comandos.

### Medición de tiempos

Se usa `clock_gettime(CLOCK_MONOTONIC)`, que ofrece precisión de nanosegundos y no se ve afectado por ajustes del reloj del sistema. Se mide el tiempo de cada filtro individualmente y el tiempo total del pipeline. Los resultados se exportan a archivos CSV en `results/` para el análisis de speedup y eficiencia de la Fase 2.

> Nota: en la Fase 2, la instrumentación de tiempos se cambiará a `omp_get_wtime()` para la versión OpenMP y `MPI_Wtime()` para la versión MPI, según lo pide el proyecto.

## Tiempos de Referencia Serial

Tiempos obtenidos aplicando los 5 filtros (`brightness:20 threshold:128 blur:5 sharpen edges`) sobre imágenes de degradado diagonal. Valores en segundos:

| Tamaño | Brightness | Threshold | Blur 5x5 | Sharpen | Sobel | Total |
|--------|-----------|-----------|----------|---------|-------|-------|
| 512×512   | 0.000721 | 0.000442 | 0.016382 | 0.004902 | 0.009921 | 0.032438 |
| 2048×2048 | 0.008864 | 0.006353 | 0.194853 | 0.031281 | 0.045098 | 0.286503 |
| 8192×8192 | 0.122019 | 0.043684 | 2.164128 | 0.420199 | 0.655418 | 3.405521 |

Observaciones:

- El **desenfoque de caja (blur 5x5)** domina el tiempo de ejecución: realiza hasta 25 sumas por píxel, frente a las 9 de los filtros 3x3. Es el cuello de botella del pipeline y el filtro que más se beneficiará de la paralelización en la Fase 2.
- **Brillo** y **umbralización** son casi instantáneos por ser operaciones independientes por píxel (embarazosamente paralelas), sin acceso a vecinos.
- El tiempo escala de forma aproximadamente proporcional al número de píxeles: cada salto de tamaño multiplica los píxeles por ~16, y el tiempo total crece en proporción similar.

## Estado del Proyecto

- **Fase 1 (Serial):** Completa. Los 5 filtros funcionan correctamente integrados con la biblioteca del profe. Tiempos de referencia recopilados para los 3 tamaños.
- **Fase 2 (OpenMP + MPI):** Pendiente para la siguiente entrega.
