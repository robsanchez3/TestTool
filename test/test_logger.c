/* test_logger.c - Implementación del sistema de logging de tests */
#include "test_logger.h"
#include <stdio.h>
#include <time.h>
#include <string.h>
#include <stdarg.h>

// Variables globales del logger
static FILE* log_file_handle = NULL;
static bool logging_to_file = false;
static time_t start_time = 0;

// Obtener timestamp en formato [YYYY-MM-DD HH:MM:SS]
static void get_timestamp(char* buffer, size_t size) {
    time_t now = time(NULL);
    struct tm* t = localtime(&now);
    strftime(buffer, size, "%Y-%m-%d %H:%M:%S", t);
}

// Escribir mensaje con timestamp y nivel a stdout y archivo
static void log_write(const char* level, const char* format, ...) {
    char timestamp[32];
    get_timestamp(timestamp, sizeof(timestamp));
    
    va_list args;
    
    // Escribir a stdout
    printf("[%s] [%s] ", timestamp, level);
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    printf("\n");
    
    // Escribir a archivo si está habilitado
    if (logging_to_file && log_file_handle != NULL) {
        fprintf(log_file_handle, "[%s] [%s] ", timestamp, level);
        va_start(args, format);
        vfprintf(log_file_handle, format, args);
        va_end(args);
        fprintf(log_file_handle, "\n");
        fflush(log_file_handle);
    }
}

// Inicializar el logger
void test_logger_init(const char* log_file) {
    if (log_file != NULL && strlen(log_file) > 0) {
        log_file_handle = fopen(log_file, "w");
        if (log_file_handle != NULL) {
            logging_to_file = true;
            start_time = time(NULL);
        } else {
            printf("WARNING: Could not open log file: %s\n", log_file);
            logging_to_file = false;
        }
    } else {
        logging_to_file = false;
    }
}

// Cerrar el logger
void test_logger_close(void) {
    if (log_file_handle != NULL) {
        fclose(log_file_handle);
        log_file_handle = NULL;
    }
    logging_to_file = false;
}

// Convertir ExecutionMode a string
static const char* execution_mode_to_string(ExecutionMode mode) {
    switch (mode) {
        case SEQUENTIAL:     return "SEQUENTIAL";
        case REVERSE:        return "REVERSE";
        case RANDOM:         return "RANDOM";
        case PERMUTATIONS:   return "PERMUTATIONS";
        case RANDOM_SUBSET:  return "RANDOM_SUBSET";
        default:             return "UNKNOWN";
    }
}

// Escribir header de ejecución
void test_logger_write_header(const ExecutionConfig* config) {
    log_write("INFO", "========================================");
    log_write("INFO", "Test Execution Started");
    log_write("INFO", "========================================");
    log_write("INFO", "Execution Mode: %s", execution_mode_to_string(config->mode));
    log_write("INFO", "Tests in Registry: %d", g_test_registry_count);
    
    if (config->specific_count > 0) {
        log_write("INFO", "Tests to Execute: %d", config->specific_count);
    } else {
        log_write("INFO", "Tests to Execute: All (%d)", g_test_registry_count);
    }
    
    if (config->permut_limit > 0) {
        log_write("INFO", "Permutation Limit: %d", config->permut_limit);
    }
    
    if (config->test_limit > 0) {
        log_write("INFO", "Test Execution Limit: %d", config->test_limit);
    }
    
    log_write("INFO", "Stop on Error: %s", config->stop_on_error ? "Yes" : "No");
    log_write("INFO", "Log to File: %s", config->log_to_file ? "Yes" : "No");
    
    if (config->log_to_file) {
        log_write("INFO", "Log File: %s", config->log_file);
    }
    
    log_write("INFO", "========================================");
}

// Escribir inicio de test
void test_logger_write_test_start(int test_index, int global_test_num, const TestDescriptor* desc) {
    log_write("INFO", "");
    log_write("INFO", "--- Test #%d (Global #%d): %s ---", test_index, global_test_num, desc->name);
    log_write("INFO", "  CFG File: %s", desc->cfg_file);
    log_write("INFO", "  LOG File: %s", desc->log_file);
    log_write("INFO", "  Events: %d", desc->event_count);
    
    // Mostrar eventos programados
    for (int i = 0; i < desc->event_count; i++) {
        const char* event_type = "UNKNOWN";
        switch (desc->events[i].type) {
            case TEST_EVENT_ENTER:   event_type = "ENTER";   break;
            case TEST_EVENT_CANCEL:  event_type = "CANCEL";  break;
            case TEST_EVENT_GENERIC: event_type = "GENERIC"; break;
        }
        log_write("INFO", "    [%d] %s at tick %u", i, event_type, desc->events[i].tick);
    }
}

// Escribir resultado de test
void test_logger_write_test_result(int test_index, int global_test_num, bool passed, const char* error_msg) {
    if (passed) {
        log_write("PASS", "Test #%d (Global #%d): PASSED", test_index, global_test_num);
    } else {
        if (error_msg != NULL && strlen(error_msg) > 0) {
            log_write("FAIL", "Test #%d (Global #%d): FAILED - %s", test_index, global_test_num, error_msg);
        } else {
            log_write("FAIL", "Test #%d (Global #%d): FAILED", test_index, global_test_num);
        }
    }
}

// Escribir resumen final
void test_logger_write_summary(int total, int passed, int failed, int skipped) {
    time_t end_time = time(NULL);
    double duration = difftime(end_time, start_time);
    
    printf("\n");
    log_write("INFO", "========================================");
    log_write("INFO", "Test Execution Summary");
    log_write("INFO", "========================================");
    log_write("INFO", "Total Tests Executed: %d", total);
    log_write("INFO", "Tests Passed: %d", passed);
    log_write("INFO", "Tests Failed: %d", failed);
    
    if (skipped > 0) {
        log_write("INFO", "Tests Skipped: %d", skipped);
    }
    
    if (total > 0) {
        double success_rate = (double)passed / total * 100.0;
        log_write("INFO", "Success Rate: %.2f%%", success_rate);
    }
    
    log_write("INFO", "Total Duration: %.0f seconds", duration);
    log_write("INFO", "========================================");
}

// Escribir mensaje de stop on error
void test_logger_write_stop_on_error(int test_num) {
    log_write("WARN", "Execution stopped at test #%d due to error (stop_on_error enabled)", test_num);
}

// Verificar si el logger está activo
bool test_logger_is_active(void) {
    return logging_to_file && (log_file_handle != NULL);
}
