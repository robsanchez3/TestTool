/* test_executor.h - Ejecutor de tests con múltiples modos de ejecución */
#ifndef TEST_EXECUTOR_H
#define TEST_EXECUTOR_H

#include "test_registry.h"

// Ejecuta los tests según la configuración especificada
// Retorna el número de tests ejecutados (éxito o fallo)
int execute_tests(const ExecutionConfig* config);

// Ejecuta un test individual por su índice en el registry
// Retorna true si el test se ejecutó (independiente del resultado)
bool execute_test_by_index(int index);

#endif /* TEST_EXECUTOR_H */
