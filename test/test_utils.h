/* test_utils.h - Utilidades y funciones de validación para el sistema de tests */
#ifndef TEST_UTILS_H
#define TEST_UTILS_H

#include "test_registry.h"
#include <stdbool.h>

// ============================================================
// Funciones matemáticas y algoritmos
// ============================================================

/**
 * Calcula el factorial de n (n!)
 * @param n Número entero no negativo
 * @return Factorial de n, o -1 si hay overflow (n > 20)
 */
long long factorial(int n);

/**
 * Muestra una advertencia si el factorial de n excede un límite
 * @param n Número de elementos
 * @param limit Límite de permutaciones permitido
 */
void factorial_warning(int n, int limit);

/**
 * Ordena aleatoriamente un array usando el algoritmo Fisher-Yates
 * @param arr Array de enteros a ordenar
 * @param size Tamaño del array
 */
void shuffle_array(int* arr, int size);

// ============================================================
// Funciones de validación
// ============================================================

/**
 * Valida un TestDescriptor verificando que los archivos existen
 * @param desc Puntero al descriptor a validar
 * @return true si es válido, false si hay errores
 */
bool validate_test_descriptor(const TestDescriptor* desc);

/**
 * Valida todos los tests en el registry
 * @return Número de tests válidos
 */
int validate_test_registry(void);

// ============================================================
// Funciones de diagnóstico y debug
// ============================================================

/**
 * Imprime información detallada de un test específico
 * @param index Índice del test en el registry
 */
void print_test_descriptor(int index);

/**
 * Estima el tiempo de ejecución basado en el modo y número de tests
 * @param mode Modo de ejecución
 * @param count Número de tests
 * @param avg_test_time_ms Tiempo promedio por test en milisegundos (opcional, 0 = usar default)
 * @param warning_threshold_min Umbral en minutos para mostrar warning (0 = sin warning)
 * @param permut_limit Límite de permutaciones (0 = sin límite)
 * @param test_limit Límite de ejecuciones totales (0 = sin límite)
 * @return true si se mostró warning, false en caso contrario
 */
bool estimate_execution_time(ExecutionMode mode, int count, int avg_test_time_ms, int warning_threshold_min, int permut_limit, int test_limit);

// ============================================================
// Funciones auxiliares
// ============================================================

/**
 * Convierte un ExecutionMode a string
 * @param mode Modo de ejecución
 * @return String con el nombre del modo
 */
const char* execution_mode_to_string(ExecutionMode mode);

/**
 * Convierte un event type a string
 * @param type Tipo de evento
 * @return String con el nombre del evento
 */
const char* event_type_to_string(test_event_type_t type);

#endif /* TEST_UTILS_H */
