#include "filters.h"
#include <stdlib.h>

/* ============================================================================
   F1. AJUSTE DE BRILLO
   ============================================================================ */
void filter_brightness(const uint8_t *src, uint8_t *dst, int rows, int cols, int delta) {
    int total = rows * cols;

    for (int i = 0; i < total; i++) {
        int val = (int)src[i] + delta;

        /* Recortar al rango [0, 255] */
        if (val < 0) {
            dst[i] = 0;
        } else if (val > 255) {
            dst[i] = 255;
        } else {
            dst[i] = (uint8_t)val;
        }
    }
}

/* ============================================================================
   F2. UMBRALIZACION
   ============================================================================ */
void filter_threshold(const uint8_t *src, uint8_t *dst, int rows, int cols, int threshold) {
    int total = rows * cols;

    for (int i = 0; i < total; i++) {
        dst[i] = (src[i] >= threshold) ? 255 : 0;
    }
}

/* ============================================================================
   F3. DESENFOQUE DE CAJA (BOX BLUR)
   ============================================================================ */
void filter_box_blur(const uint8_t *src, uint8_t *dst, int rows, int cols, int kernel_size) {
    int radius = kernel_size / 2;

    for (int f = 0; f < rows; f++) {
        for (int c = 0; c < cols; c++) {
            int sum = 0;
            int count = 0;

            for (int df = -radius; df <= radius; df++) {
                for (int dc = -radius; dc <= radius; dc++) {
                    int nf = f + df;
                    int nc = c + dc;

                    if (nf >= 0 && nf < rows && nc >= 0 && nc < cols) {
                        sum += src[nf * cols + nc];
                        count++;
                    }
                }
            }

            dst[f * cols + c] = (uint8_t)(sum / count);
        }
    }
}

/* ============================================================================
   F4. REALCE DE NITIDEZ (SHARPENING)
   ============================================================================ */
void filter_sharpening(const uint8_t *src, uint8_t *dst, int rows, int cols) {
    int kernel[3][3] = {
        {0, -1, 0},
        {-1, 5, -1},
        {0, -1, 0}
    };

    for (int f = 1; f < rows - 1; f++) {
        for (int c = 1; c < cols - 1; c++) {
            int sum = 0;

            for (int df = -1; df <= 1; df++) {
                for (int dc = -1; dc <= 1; dc++) {
                    int nf = f + df;
                    int nc = c + dc;
                    sum += (int)src[nf * cols + nc] * kernel[df + 1][dc + 1];
                }
            }

            if (sum < 0) {
                dst[f * cols + c] = 0;
            } else if (sum > 255) {
                dst[f * cols + c] = 255;
            } else {
                dst[f * cols + c] = (uint8_t)sum;
            }
        }
    }

    /* Bordes: copiar sin modificar */
    for (int c = 0; c < cols; c++) {
        dst[c] = src[c];
        dst[(rows - 1) * cols + c] = src[(rows - 1) * cols + c];
    }
    for (int f = 1; f < rows - 1; f++) {
        dst[f * cols] = src[f * cols];
        dst[f * cols + (cols - 1)] = src[f * cols + (cols - 1)];
    }
}

/* ============================================================================
   F5. DETECCION DE BORDES (OPERADOR SOBEL)
   ============================================================================ */
void filter_sobel(const uint8_t *src, uint8_t *dst, int rows, int cols) {
    int gx[3][3] = {
        {-1, 0, 1},
        {-2, 0, 2},
        {-1, 0, 1}
    };

    int gy[3][3] = {
        {-1, -2, -1},
        {0, 0, 0},
        {1, 2, 1}
    };

    for (int f = 1; f < rows - 1; f++) {
        for (int c = 1; c < cols - 1; c++) {
            int sum_x = 0, sum_y = 0;

            for (int df = -1; df <= 1; df++) {
                for (int dc = -1; dc <= 1; dc++) {
                    int nf = f + df;
                    int nc = c + dc;
                    uint8_t pixel = src[nf * cols + nc];

                    sum_x += pixel * gx[df + 1][dc + 1];
                    sum_y += pixel * gy[df + 1][dc + 1];
                }
            }

            int magnitude = abs(sum_x) + abs(sum_y);
            dst[f * cols + c] = (magnitude > 255) ? 255 : (uint8_t)magnitude;
        }
    }

    /* Bordes: fijar a 0 */
    for (int c = 0; c < cols; c++) {
        dst[c] = 0;
        dst[(rows - 1) * cols + c] = 0;
    }
    for (int f = 1; f < rows - 1; f++) {
        dst[f * cols] = 0;
        dst[f * cols + (cols - 1)] = 0;
    }
}