#define _POSIX_C_SOURCE 199309L
#include "timing.h"
#include <stdlib.h>
#include <stdio.h>
#include <time.h>

/* Obtener tiempo actual en segundos usando CLOCK_MONOTONIC */
double get_time_seconds(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        fprintf(stderr, "Error: no se pudo obtener tiempo\n");
        return 0.0;
    }
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

/* Crear estructura de tiempos inicializada a 0 */
TimingData* timing_create(void) {
    TimingData *t = (TimingData *)malloc(sizeof(TimingData));
    if (!t) {
        fprintf(stderr, "Error: no se pudo asignar memoria para TimingData\n");
        return NULL;
    }

    for (int i = 0; i < 5; i++) {
        t->filter_times[i] = 0.0;
    }
    t->total_time = 0.0;

    return t;
}

/* Liberar estructura de tiempos */
void timing_free(TimingData *t) {
    if (t) {
        free(t);
    }
}

/* Imprimir tiempos en la consola */
void timing_print(const TimingData *t, int num_filters) {
    printf("\n=== TIEMPOS DE EJECUCION ===\n");

    for (int i = 0; i < num_filters && i < 5; i++) {
        printf("  Filtro %d: %.6f s\n", i + 1, t->filter_times[i]);
    }

    printf("  TOTAL: %.6f s\n", t->total_time);
    printf("============================\n\n");
}

/* Guardar tiempos en formato CSV para analisis */
void timing_to_csv(const char *filename, const TimingData *t, int num_filters,
                   int image_size, const char *version) {
    FILE *fp = fopen(filename, "a");  /* Abrir en modo append */
    if (!fp) {
        fprintf(stderr, "Error: no se pudo abrir archivo CSV %s\n", filename);
        return;
    }

    /* Escribir encabezado si el archivo esta vacio */
    fseek(fp, 0, SEEK_END);
    if (ftell(fp) == 0) {
        fprintf(fp, "version,image_size,filter_index,time_seconds\n");
    }

    /* Escribir tiempos de cada filtro */
    for (int i = 0; i < num_filters && i < 5; i++) {
        fprintf(fp, "%s,%d,%d,%.9f\n",
                version, image_size, i + 1, t->filter_times[i]);
    }

    /* Escribir tiempo total */
    fprintf(fp, "%s,%d,total,%.9f\n", version, image_size, t->total_time);

    fclose(fp);
}