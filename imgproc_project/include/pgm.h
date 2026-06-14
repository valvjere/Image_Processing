#ifndef PGM_H
#define PGM_H

#include <stdint.h>

/*
 * pgm.h - Lectura y escritura de archivos PGM en escala de grises.
 *
 * La imagen se representa como un arreglo contiguo de bytes:
 *
 *   uint8_t *img = pgm_read("entrada.pgm", &filas, &columnas);
 *   uint8_t pixel = img[f * columnas + c];   // acceso a píxel (f, c)
 *   pgm_write("salida.pgm", img, filas, columnas);
 *   free(img);
 *
 * Sólo se soportan archivos PGM con max_val = 255 (lo más común).
 */

/**
 * Lee un archivo PGM y devuelve un arreglo contiguo de píxeles.
 *
 * @param filename   Ruta al archivo .pgm (P2 o P5).
 * @param rows       Se escribe el número de filas de la imagen.
 * @param cols       Se escribe el número de columnas de la imagen.
 * @return           Puntero al arreglo de píxeles (malloc'd), o NULL si hubo error.
 *                   El llamador debe liberar la memoria con free().
 */
uint8_t *pgm_read(const char *filename, int *rows, int *cols);

/**
 * Escribe un arreglo de píxeles como archivo PGM binario (P5).
 *
 * @param filename   Ruta de destino.
 * @param img        Arreglo contiguo de píxeles [rows * cols].
 * @param rows       Número de filas.
 * @param cols       Número de columnas.
 * @return           0 si tuvo éxito, -1 si hubo error.
 */
int pgm_write(const char *filename, const uint8_t *img, int rows, int cols);

#endif /* PGM_H */
