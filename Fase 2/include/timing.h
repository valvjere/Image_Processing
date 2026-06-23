#ifndef TIMING_H
#define TIMING_H

#include <time.h>

/* Estructura para almacenar tiempos */
typedef struct {
    double filter_times[5];  /* Tiempos individuales de cada filtro */
    double total_time;       /* Tiempo total del pipeline */
} TimingData;

/* Obtener tiempo en segundos usando CLOCK_MONOTONIC */
double get_time_seconds(void);

/* Inicializar y liberar estructura de tiempos */
TimingData* timing_create(void);
void timing_free(TimingData *t);

/* Utilities para formatear y mostrar tiempos */
void timing_print(const TimingData *t, int num_filters);
void timing_to_csv(const char *filename, const TimingData *t, int num_filters,
                   int image_size, const char *version);

#endif /* TIMING_H */
