#ifndef FILTERS_H
#define FILTERS_H

#include <stdint.h>

/* Estructura para parametros de filtro */
typedef struct {
    char *name;
    int param;  /* delta, umbral, tamano de kernel, etc. */
} FilterSpec;

/* Todos los filtros reciben un arreglo de entrada de solo lectura
   y escriben en un arreglo de salida ya reservado por el llamador.
   La imagen se indexa como src[f * cols + c]. */

/* F1. Ajuste de brillo */
void filter_brightness(const uint8_t *src, uint8_t *dst, int rows, int cols, int delta);

/* F2. Umbralizacion */
void filter_threshold(const uint8_t *src, uint8_t *dst, int rows, int cols, int threshold);

/* F3. Desenfoque de caja (box blur) */
void filter_box_blur(const uint8_t *src, uint8_t *dst, int rows, int cols, int kernel_size);

/* F4. Realce de nitidez */
void filter_sharpening(const uint8_t *src, uint8_t *dst, int rows, int cols);

/* F5. Deteccion de bordes (Sobel) */
void filter_sobel(const uint8_t *src, uint8_t *dst, int rows, int cols);

#endif /* FILTERS_H */