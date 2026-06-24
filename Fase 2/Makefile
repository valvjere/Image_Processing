CC = gcc
CFLAGS = -Wall -Wextra -O2 -I./include -fopenmp
# Flags para la biblioteca del profe : silenciar warnings propios de esa libreria
CFLAGS_LIB = -O2 -I./include -fopenmp -Wno-unused-result
LDFLAGS = -lm -fopenmp

SRC_DIR = src
BUILD_DIR = build
INCLUDE_DIR = include

OBJS = $(BUILD_DIR)/pgm.o $(BUILD_DIR)/filters.o $(BUILD_DIR)/timing.o $(BUILD_DIR)/main.o

EXEC = pipeline_omp

.PHONY: all omp test clean help

all: omp

omp: $(BUILD_DIR) $(EXEC)

$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)

# pgm.c es la biblioteca del profe: se compila silenciando sus warnings
$(BUILD_DIR)/pgm.o: $(SRC_DIR)/pgm.c $(INCLUDE_DIR)/pgm.h
	$(CC) $(CFLAGS_LIB) -c $(SRC_DIR)/pgm.c -o $@

$(BUILD_DIR)/filters.o: $(SRC_DIR)/filters.c $(INCLUDE_DIR)/filters.h
	$(CC) $(CFLAGS) -c $(SRC_DIR)/filters.c -o $@

$(BUILD_DIR)/timing.o: $(SRC_DIR)/timing.c $(INCLUDE_DIR)/timing.h
	$(CC) $(CFLAGS) -c $(SRC_DIR)/timing.c -o $@

$(BUILD_DIR)/main.o: $(SRC_DIR)/main.c $(INCLUDE_DIR)/pgm.h $(INCLUDE_DIR)/filters.h $(INCLUDE_DIR)/timing.h
	$(CC) $(CFLAGS) -c $(SRC_DIR)/main.c -o $@

$(EXEC): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $@ $(LDFLAGS)
	@echo "Compilado: $(EXEC)"

test: omp
	@echo "Test: compilacion exitosa"
	@./$(EXEC) test_images/gradient_512x512.pgm /tmp/test_out.pgm brightness:20 || true

clean:
	rm -rf $(BUILD_DIR)
	rm -f $(EXEC)
	rm -f *.o
	@echo "Limpieza completada"

help:
	@echo "Targets disponibles:"
	@echo "  make omp     - Compilar (paralelo con OpenMP)"
	@echo "  make test    - Compilar y probar"
	@echo "  make clean   - Eliminar archivos compilados"
	@echo "  make help    - Mostrar esta ayuda"