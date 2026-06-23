#include "pgm.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

/* Avanza el archivo saltando espacios en blanco y líneas de comentario (#). */
static void skip_whitespace_and_comments(FILE *fp)
{
    int c;
    while ((c = fgetc(fp)) != EOF) {
        if (c == '#') {
            /* descartar el resto de la línea */
            while ((c = fgetc(fp)) != EOF && c != '\n')
                ;
        } else if (c != ' ' && c != '\t' && c != '\n' && c != '\r') {
            ungetc(c, fp);
            return;
        }
    }
}

/* ------------------------------------------------------------------ */

uint8_t *pgm_read(const char *filename, int *rows, int *cols)
{
    FILE *fp = fopen(filename, "rb");
    if (!fp) {
        fprintf(stderr, "pgm_read: no se pudo abrir '%s': %s\n",
                filename, strerror(errno));
        return NULL;
    }

    /* Número mágico: P2 (ASCII) o P5 (binario) */
    char magic[3] = {0};
    if (fscanf(fp, "%2s", magic) != 1) {
        fprintf(stderr, "pgm_read: archivo inválido '%s'.\n", filename);
        fclose(fp);
        return NULL;
    }

    int is_ascii  = (strcmp(magic, "P2") == 0);
    int is_binary = (strcmp(magic, "P5") == 0);

    if (!is_ascii && !is_binary) {
        fprintf(stderr, "pgm_read: '%s' no es un archivo PGM (magic='%s').\n",
                filename, magic);
        fclose(fp);
        return NULL;
    }

    /* Cabecera: columnas, filas, valor máximo */
    int w, h, max_val;
    skip_whitespace_and_comments(fp); fscanf(fp, "%d", &w);
    skip_whitespace_and_comments(fp); fscanf(fp, "%d", &h);
    skip_whitespace_and_comments(fp); fscanf(fp, "%d", &max_val);

    if (w <= 0 || h <= 0 || max_val != 255) {
        fprintf(stderr, "pgm_read: parámetros no soportados "
                "(w=%d h=%d max_val=%d).\n", w, h, max_val);
        fclose(fp);
        return NULL;
    }

    /* Reservar arreglo contiguo */
    uint8_t *img = (uint8_t *)malloc((size_t)h * (size_t)w);
    if (!img) {
        fprintf(stderr, "pgm_read: sin memoria.\n");
        fclose(fp);
        return NULL;
    }

    /* Leer píxeles */
    if (is_binary) {
        fgetc(fp); /* un carácter de espacio obligatorio tras max_val */
        if ((int)fread(img, 1, (size_t)h * w, fp) != h * w) {
            fprintf(stderr, "pgm_read: fin de archivo inesperado.\n");
            free(img);
            fclose(fp);
            return NULL;
        }
    } else {
        for (int i = 0; i < h * w; i++) {
            int v;
            skip_whitespace_and_comments(fp);
            if (fscanf(fp, "%d", &v) != 1) {
                fprintf(stderr, "pgm_read: fin de archivo inesperado.\n");
                free(img);
                fclose(fp);
                return NULL;
            }
            img[i] = (uint8_t)v;
        }
    }

    fclose(fp);
    *rows = h;
    *cols = w;
    return img;
}

/* ------------------------------------------------------------------ */

int pgm_write(const char *filename, const uint8_t *img, int rows, int cols)
{
    FILE *fp = fopen(filename, "wb");
    if (!fp) {
        fprintf(stderr, "pgm_write: no se pudo abrir '%s': %s\n",
                filename, strerror(errno));
        return -1;
    }

    fprintf(fp, "P5\n%d %d\n255\n", cols, rows);

    if ((int)fwrite(img, 1, (size_t)rows * cols, fp) != rows * cols) {
        fprintf(stderr, "pgm_write: error al escribir '%s'.\n", filename);
        fclose(fp);
        return -1;
    }

    fclose(fp);
    return 0;
}
