/* test_utils.c - Implementación de utilidades para el sistema de tests */
#include "test_utils.h"
#include "debug_print.h"
#include "event_sim.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <sys/stat.h>

// Referencia al registry global
extern TestDescriptor g_test_registry[MAX_TESTS];
extern int g_test_registry_count;

// ============================================================
// Funciones matemáticas y algoritmos
// ============================================================

long long factorial(int n) {
    if (n < 0) return -1;  // Factorial no definido para negativos
    if (n > 20) return -1; // Overflow para long long
    
    long long result = 1;
    for (int i = 2; i <= n; i++) {
        result *= i;
    }
    return result;
}

void factorial_warning(int n, int limit) {
    long long fact = factorial(n);
    
    if (fact < 0) {
        debug_printf(0, "# WARNING: %d! causes overflow (too large to calculate)\n", n);
        debug_printf(0, "#          Consider using permut_limit or test_limit to restrict execution\n");
        return;
    }
    
    if (fact > limit) {
        debug_printf(0, "# WARNING: %d! = %lld permutations exceeds limit of %d\n", 
                    n, fact, limit);
        debug_printf(0, "#          Only first %d permutations will be executed\n", limit);
    }
}

void shuffle_array(int* arr, int size) {
    if (!arr || size <= 1) return;
    
    // Inicializar generador aleatorio si no se ha hecho
    static bool seeded = false;
    if (!seeded) {
        srand((unsigned int)time(NULL));
        seeded = true;
    }
    
    // Fisher-Yates shuffle
    for (int i = size - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int temp = arr[i];
        arr[i] = arr[j];
        arr[j] = temp;
    }
}

// ============================================================
// Funciones de validación
// ============================================================

// Verifica si un archivo existe
static bool file_exists(const char* path) {
    if (!path || path[0] == '\0') return false;
    
    struct stat buffer;
    return (stat(path, &buffer) == 0);
}

bool validate_test_descriptor(const TestDescriptor* desc) {
    if (!desc) {
        debug_printf(0, "# ERROR: NULL test descriptor\n");
        return false;
    }
    
    bool valid = true;
    
    // Validar ID
    if (desc->id < 0) {
        debug_printf(0, "# ERROR: Test '%s' has invalid ID: %d\n", desc->name, desc->id);
        valid = false;
    }
    
    // Validar nombre
    if (desc->name[0] == '\0') {
        debug_printf(0, "# ERROR: Test ID %d has empty name\n", desc->id);
        valid = false;
    }
    
    // Validar cfg_file
    if (desc->cfg_file[0] == '\0') {
        debug_printf(0, "# ERROR: Test '%s' has empty cfg_file\n", desc->name);
        valid = false;
    } else if (!file_exists(desc->cfg_file)) {
        debug_printf(0, "# ERROR: Test '%s' cfg_file not found: %s\n", 
                    desc->name, desc->cfg_file);
        valid = false;
    }
    
    // Validar log_file
    if (desc->log_file[0] == '\0') {
        debug_printf(0, "# ERROR: Test '%s' has empty log_file\n", desc->name);
        valid = false;
    } else if (!file_exists(desc->log_file)) {
        debug_printf(0, "# ERROR: Test '%s' log_file not found: %s\n", 
                    desc->name, desc->log_file);
        valid = false;
    }
    
    // Validar eventos
    if (desc->event_count < 0 || desc->event_count > MAX_EVENTS_PER_TEST) {
        debug_printf(0, "# ERROR: Test '%s' has invalid event_count: %d (max: %d)\n", 
                    desc->name, desc->event_count, MAX_EVENTS_PER_TEST);
        valid = false;
    }
    
    // Validar cada evento
    for (int i = 0; i < desc->event_count; i++) {
        if (desc->events[i].tick < 0) {
            debug_printf(0, "# WARNING: Test '%s' event %d has negative tick: %ld\n", 
                        desc->name, i, desc->events[i].tick);
        }
    }
    
    return valid;
}

int validate_test_registry(void) {
    if (g_test_registry_count <= 0) {
        debug_printf(0, "# ERROR: Test registry is empty\n");
        return 0;
    }
    
    debug_printf(1, "# Validating %d tests in registry...\n", g_test_registry_count);
    
    int valid_count = 0;
    int error_count = 0;
    
    for (int i = 0; i < g_test_registry_count; i++) {
        if (validate_test_descriptor(&g_test_registry[i])) {
            valid_count++;
        } else {
            error_count++;
            debug_printf(0, "# Test [%d] '%s' validation FAILED\n", 
                        i, g_test_registry[i].name);
        }
    }
    
    debug_printf(1, "# Validation complete: %d valid, %d errors\n", 
                valid_count, error_count);
    
    return valid_count;
}

// ============================================================
// Funciones de diagnóstico y debug
// ============================================================

void print_test_descriptor(int index) {
    if (index < 0 || index >= g_test_registry_count) {
        debug_printf(0, "# ERROR: Test index %d out of range (0-%d)\n", 
                    index, g_test_registry_count - 1);
        return;
    }
    
    TestDescriptor* test = &g_test_registry[index];
    
    printf("\n========================================\n");
    printf("  TEST DESCRIPTOR [%d]\n", index);
    printf("========================================\n");
    printf("  ID:              %d\n", test->id);
    printf("  Name:            %s\n", test->name);
    printf("  CFG file:        %s\n", test->cfg_file);
    printf("  LOG file:        %s\n", test->log_file);
    printf("  Event count:     %d\n", test->event_count);
    
    if (test->event_count > 0) {
        printf("  Events:\n");
        for (int i = 0; i < test->event_count; i++) {
            printf("    [%d] %s at tick %ld\n", 
                  i, 
                  event_type_to_string(test->events[i].type),
                  test->events[i].tick);
        }
    }
    
    printf("  Files exist:\n");
    printf("    CFG: %s\n", file_exists(test->cfg_file) ? "YES" : "NO");
    printf("    LOG: %s\n", file_exists(test->log_file) ? "YES" : "NO");
    printf("========================================\n\n");
}

bool estimate_execution_time(ExecutionMode mode, int count, int avg_test_time_ms, int warning_threshold_min, int permut_limit, int test_limit) {
    if (count <= 0) {
        debug_printf(0, "# Cannot estimate time: no tests\n");
        return false;
    }
    
    // Tiempo promedio por test (default: 5 segundos)
    if (avg_test_time_ms <= 0) {
        avg_test_time_ms = 5000;
    }
    
    long long total_tests = 0;
    long long limited_tests = 0;
    const char* mode_str = execution_mode_to_string(mode);
    
    switch (mode) {
        case SEQUENTIAL:
        case REVERSE:
            total_tests = count;
            break;
            
        case RANDOM:
            // Depende de test_limit, asumimos count iteraciones
            total_tests = count;
            break;
            
        case PERMUTATIONS: {
            long long fact = factorial(count);
            if (fact < 0) {
                // Overflow: calcular si hay límites configurados
                printf("# Execution time estimate for %s mode with %d tests:\n", 
                      mode_str, count);
                printf("#   Too many permutations to calculate (overflow)\n");
                
                if (test_limit > 0 || permut_limit > 0) {
                    // Hay límites: calcular estimación basada en ellos
                    long long estimated_tests = 0;
                    
                    if (test_limit > 0 && permut_limit > 0) {
                        // Ambos límites: usar el más restrictivo
                        long long tests_from_permut = (long long)permut_limit * count;
                        estimated_tests = (test_limit < tests_from_permut) ? test_limit : tests_from_permut;
                    } else if (test_limit > 0) {
                        // Solo test_limit
                        estimated_tests = test_limit;
                    } else {
                        // Solo permut_limit
                        estimated_tests = (long long)permut_limit * count;
                    }
                    
                    // Calcular tiempo estimado
                    long long est_ms = estimated_tests * avg_test_time_ms;
                    long long est_seconds = est_ms / 1000;
                    long long est_minutes = est_seconds / 60;
                    long long est_hours = est_minutes / 60;
                    
                    printf("#   With configured limits, will execute approximately: %lld tests\n", estimated_tests);
                    printf("#   Estimated time with limits: ");
                    if (est_hours > 0) {
                        printf("%lld hours, %lld minutes\n", est_hours, est_minutes % 60);
                    } else if (est_minutes > 0) {
                        printf("%lld minutes, %lld seconds\n", est_minutes, est_seconds % 60);
                    } else {
                        printf("%lld seconds\n", est_seconds);
                    }
                    
                    return true;  // Mostrar warning para confirmar
                } else {
                    // Sin límites: mostrar advertencia grave
                    printf("#   Execution could take DAYS or WEEKS\n");
                    printf("#   STRONGLY recommend using permut_limit or test_limit\n");
                    return true;
                }
            }
            total_tests = fact;
            // Aplicar límite de permutaciones si está configurado
            if (permut_limit > 0 && permut_limit < total_tests) {
                limited_tests = permut_limit;
            }
            break;
        }
            
        case RANDOM_SUBSET:
            total_tests = count;
            break;
            
        default:
            debug_printf(0, "# Unknown execution mode for time estimate\n");
            return false;
    }
    
    // Aplicar test_limit si está configurado
    if (limited_tests == 0) {
        limited_tests = total_tests;
    }
    if (test_limit > 0 && test_limit < limited_tests) {
        limited_tests = test_limit;
    }
    
    // Calcular tiempo total sin límites
    long long total_ms = total_tests * avg_test_time_ms;
    long long total_seconds = total_ms / 1000;
    long long total_minutes = total_seconds / 60;
    long long total_hours = total_minutes / 60;
    long long total_days = total_hours / 24;
    
    // Calcular tiempo con límites
    long long limited_ms = limited_tests * avg_test_time_ms;
    long long limited_seconds = limited_ms / 1000;
    long long limited_minutes = limited_seconds / 60;
    long long limited_hours = limited_minutes / 60;
    long long limited_days = limited_hours / 24;
    
    printf("# Execution time estimate for %s mode with %d tests:\n", 
          mode_str, count);
    printf("#   Total tests to run: %lld\n", total_tests);
    printf("#   Average test time: %d ms (%.1f seconds)\n", 
          avg_test_time_ms, avg_test_time_ms / 1000.0);
    printf("#   Estimated time: ", total_tests);
    
    bool warning_shown = false;
    
    // Determinar qué tiempo usar para el warning
    // Si hay límites activos, usar el tiempo limitado
    long long effective_minutes = (limited_tests < total_tests) ? limited_minutes : total_minutes;
    long long effective_hours = (limited_tests < total_tests) ? limited_hours : total_hours;
    long long effective_days = (limited_tests < total_tests) ? limited_days : total_days;
    long long effective_seconds = (limited_tests < total_tests) ? limited_seconds : total_seconds;
    
    if (total_days > 0) {
        printf("%lld days, %lld hours\n", 
              total_days, total_hours % 24);
        if (warning_threshold_min > 0 && total_minutes > warning_threshold_min) {
            printf("#   WARNING: Execution will exceed %d minutes (%.1f minutes / %.1f hours / %.1f days)!\n",
                   warning_threshold_min,
                   (float)total_minutes,
                   total_minutes / 60.0,
                   total_minutes / 1440.0);
            // Solo marcar warning si el tiempo efectivo también excede el umbral
            if (effective_minutes > warning_threshold_min) {
                warning_shown = true;
            }
        }
    } else if (total_hours > 0) {
        printf("%lld hours, %lld minutes\n", 
              total_hours, total_minutes % 60);
        if (warning_threshold_min > 0 && total_minutes > warning_threshold_min) {
            printf("#   WARNING: Execution will exceed %d minutes (%.1f minutes / %.1f hours / %.1f days)!\n",
                   warning_threshold_min,
                   (float)total_minutes,
                   total_minutes / 60.0,
                   total_minutes / 1440.0);
            // Solo marcar warning si el tiempo efectivo también excede el umbral
            if (effective_minutes > warning_threshold_min) {
                warning_shown = true;
            }
        }
    } else if (total_minutes > 0) {
        printf("%lld minutes, %lld seconds\n", 
              total_minutes, total_seconds % 60);
        if (warning_threshold_min > 0 && total_minutes > warning_threshold_min) {
            printf("#   WARNING: Execution will exceed %d minutes (%.1f minutes / %.1f hours / %.1f days)!\n",
                   warning_threshold_min,
                   (float)total_minutes,
                   total_minutes / 60.0,
                   total_minutes / 1440.0);
            // Solo marcar warning si el tiempo efectivo también excede el umbral
            if (effective_minutes > warning_threshold_min) {
                warning_shown = true;
            }
        }
    } else {
        printf("%lld seconds\n", total_seconds);
    }
    
    // Mostrar tiempo con límites si es diferente
    if (limited_tests < total_tests) {
        printf("#   Estimated time with limits: ");
        if (limited_days > 0) {
            printf("%lld days, %lld hours\n", 
                  limited_days, limited_hours % 24);
        } else if (limited_hours > 0) {
            printf("%lld hours, %lld minutes\n", 
                  limited_hours, limited_minutes % 60);
        } else if (limited_minutes > 0) {
            printf("%lld minutes, %lld seconds\n", 
                  limited_minutes, limited_seconds % 60);
        } else {
            printf("%lld seconds\n", limited_seconds);
        }
    }
    
    return warning_shown;
}

// ============================================================
// Funciones auxiliares
// ============================================================

const char* execution_mode_to_string(ExecutionMode mode) {
    switch (mode) {
        case SEQUENTIAL:    return "SEQUENTIAL";
        case REVERSE:       return "REVERSE";
        case RANDOM:        return "RANDOM";
        case PERMUTATIONS:  return "PERMUTATIONS";
        case RANDOM_SUBSET: return "RANDOM_SUBSET";
        default:            return "UNKNOWN";
    }
}

const char* event_type_to_string(test_event_type_t type) {
    switch (type) {
        case TEST_EVENT_ENTER:   return "ENTER";
        case TEST_EVENT_CANCEL:  return "CANCEL";
        case TEST_EVENT_GENERIC: return "GENERIC";
        default:                 return "UNKNOWN";
    }
}
