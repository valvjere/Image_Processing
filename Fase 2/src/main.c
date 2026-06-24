#include "pgm.h"
#include "filters.h"
#include "timing.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <omp.h>

/* Parsear especificacion de filtro*/
int parse_filter_spec(const char *spec, FilterSpec *filter) {
    char *copy = (char *)malloc(strlen(spec) + 1);
    if (!copy) return 0;
    strcpy(copy, spec);

    char *colon = strchr(copy, ':');

    filter->name = (char *)malloc(strlen(spec) + 1);
    if (!filter->name) {
        free(copy);
        return 0;
    }

    if (colon) {
        *colon = '\0';
        strcpy(filter->name, copy);
        filter->param = atoi(colon + 1);
    } else {
        strcpy(filter->name, copy);
        filter->param = 0;
    }

    free(copy);
    return 1;
}

/* Aplicar un filtro segun su nombre */
int apply_one_filter(const FilterSpec *spec, const uint8_t *src, uint8_t *dst,
                     int rows, int cols) {
    if (strcmp(spec->name, "brightness") == 0) {
        filter_brightness(src, dst, rows, cols, spec->param);
    } else if (strcmp(spec->name, "threshold") == 0) {
        filter_threshold(src, dst, rows, cols, spec->param);
    } else if (strcmp(spec->name, "blur") == 0) {
        filter_box_blur(src, dst, rows, cols, spec->param);
    } else if (strcmp(spec->name, "sharpen") == 0) {
        filter_sharpening(src, dst, rows, cols);
    } else if (strcmp(spec->name, "edges") == 0) {
        filter_sobel(src, dst, rows, cols);
    } else {
        fprintf(stderr, "Error: filtro desconocido '%s'\n", spec->name);
        return 0;
    }
    return 1;
}

void print_usage(const char *program) {
    fprintf(stderr,
            "Uso: %s <entrada.pgm> <salida.pgm> [filtro1 [filtro2 [...]]]\n\n"
            "Filtros disponibles:\n"
            "  brightness:DELTA    - Ajustar brillo por DELTA (ej: brightness:20)\n"
            "  threshold:T         - Umbralizacion con umbral T (ej: threshold:128)\n"
            "  blur:N              - Desenfoque de caja con kernel NxN (ej: blur:5)\n"
            "  sharpen             - Realce de nitidez\n"
            "  edges               - Deteccion de bordes (Sobel)\n\n"
            "Numero de hilos: controlado por la variable de entorno OMP_NUM_THREADS\n\n"
            "Ejemplo:\n"
            "  OMP_NUM_THREADS=4 %s entrada.pgm salida.pgm blur:5 sharpen edges brightness:10\n",
            program, program);
}

int main(int argc, char *argv[]) {
    if (argc < 3) {
        print_usage(argv[0]);
        return 1;
    }

    const char *input_file = argv[1];
    const char *output_file = argv[2];
    int num_filters = argc - 3;

    printf("=== PIPELINE DE PROCESAMIENTO DE IMAGENES (OPENMP) ===\n");
    printf("Entrada: %s\n", input_file);
    printf("Salida: %s\n", output_file);
    printf("Hilos OpenMP (max): %d\n", omp_get_max_threads());
    printf("Numero de filtros: %d\n\n", num_filters);

    /* Leer imagen con la biblioteca dada */
    int rows, cols;
    uint8_t *img = pgm_read(input_file, &rows, &cols);
    if (!img) {
        fprintf(stderr, "Error: no se pudo leer imagen de entrada\n");
        return 1;
    }
    printf("Imagen leida: %d x %d pixeles\n", cols, rows);

    /* Parsear filtros */
    FilterSpec *filters = NULL;
    if (num_filters > 0) {
        filters = (FilterSpec *)malloc(num_filters * sizeof(FilterSpec));
        if (!filters) {
            fprintf(stderr, "Error: sin memoria para filtros\n");
            free(img);
            return 1;
        }
        for (int i = 0; i < num_filters; i++) {
            if (!parse_filter_spec(argv[3 + i], &filters[i])) {
                fprintf(stderr, "Error: no se pudo parsear filtro '%s'\n", argv[3 + i]);
                free(img);
                return 1;
            }
            printf("  %d. %s (param=%d)\n", i + 1, filters[i].name, filters[i].param);
        }
    }

    /* Dos buffers para hacer ping-pong entre filtros */
    size_t n = (size_t)rows * cols;
    uint8_t *buf_a = img;                  /* empieza con la imagen leida */
    uint8_t *buf_b = (uint8_t *)malloc(n);
    if (!buf_b) {
        fprintf(stderr, "Error: sin memoria para buffer de salida\n");
        free(img);
        return 1;
    }

    TimingData *timing = timing_create();
    if (!timing) {
        free(img);
        free(buf_b);
        return 1;
    }

    /* Aplicar filtros en secuencia */
    printf("\nAplicando filtros...\n");
    uint8_t *src = buf_a;
    uint8_t *dst = buf_b;

    double t_start = omp_get_wtime();

    for (int i = 0; i < num_filters; i++) {
        printf("  Aplicando filtro %d: %s\n", i + 1, filters[i].name);

        double t_f_start = omp_get_wtime();
        if (!apply_one_filter(&filters[i], src, dst, rows, cols)) {
            memcpy(dst, src, n);
        }
        double t_f_end = omp_get_wtime();
        timing->filter_times[i] = t_f_end - t_f_start;

        /* Intercambiar buffers (ping-pong) */
        uint8_t *tmp = src;
        src = dst;
        dst = tmp;
    }

    double t_end = omp_get_wtime();
    timing->total_time = t_end - t_start;

    /* El resultado final esta en 'src' tras el ultimo intercambio. */
    uint8_t *result = src;

    /* Escribir imagen de salida con la biblioteca dada */
    printf("\nEscribiendo imagen de salida...\n");
    if (pgm_write(output_file, result, rows, cols) != 0) {
        fprintf(stderr, "Error: no se pudo escribir imagen de salida\n");
    } else {
        printf("Imagen escrita: %s (%d x %d pixeles)\n", output_file, cols, rows);
    }

    /* Mostrar y guardar tiempos */
    timing_print(timing, num_filters);

    char csv_filename[256];
    snprintf(csv_filename, sizeof(csv_filename),
             "results/timing_omp_%dx%d.csv", cols, rows);
    timing_to_csv(csv_filename, timing, num_filters, cols * rows, "omp");

    /* Limpiar */
    free(buf_a);
    free(buf_b);
    if (filters) {
        for (int i = 0; i < num_filters; i++) {
            free(filters[i].name);
        }
        free(filters);
    }
    timing_free(timing);

    printf("Procesamiento completado exitosamente!\n");
    return 0;
}