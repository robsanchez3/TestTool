/* test_logger.h - Sistema de logging de resultados de tests */
#ifndef TEST_LOGGER_H
#define TEST_LOGGER_H

#include "test_registry.h"
#include <stdbool.h>

// Inicializar el logger y abrir archivo de log
void test_logger_init(const char* log_file);

// Cerrar el archivo de log
void test_logger_close(void);

// Escribir header con información de configuración
void test_logger_write_header(const ExecutionConfig* config);

// Escribir inicio de ejecución de un test
void test_logger_write_test_start(int test_index, int global_test_num, const TestDescriptor* desc);

// Escribir resultado de un test
void test_logger_write_test_result(int test_index, int global_test_num, bool passed, const char* error_msg);

// Escribir resumen final de ejecución
void test_logger_write_summary(int total, int passed, int failed, int skipped);

// Escribir mensaje cuando se detiene por error
void test_logger_write_stop_on_error(int test_num);

// Verificar si el logger está activo
bool test_logger_is_active(void);

#endif // TEST_LOGGER_H
