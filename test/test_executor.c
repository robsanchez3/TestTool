/* test_executor.c - Ejecutor de tests con múltiples modos de ejecución */
#include "test_executor.h"
#include "test_loader.h"
#include "test.h"
#include "test_logger.h"
#include "debug_print.h"
#include "event_sim.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <limits.h>
#include <stdarg.h>

// Ejecuta un test individual por su índice en el registry
bool execute_test_by_index(int index) {
    if (index < 0 || index >= g_test_registry_count) {
        debug_printf(0, "# ERROR: Test index %d out of range (0-%d)\n", 
                    index, g_test_registry_count - 1);
        return false;
    }
    
    TestDescriptor* test = &g_test_registry[index];
    
    debug_printf(1, "\n========================================\n");
    debug_printf(1, "# Executing Test [%d]: %s\n", index, test->name);
    debug_printf(1, "#   CFG: %s\n", test->cfg_file);
    debug_printf(1, "#   LOG: %s\n", test->log_file);
    debug_printf(1, "#   Events: %d\n", test->event_count);
    debug_printf(1, "========================================\n");
    
    // Obtener número global del test antes de ejecutar
    int global_test_num = get_test_count();
    
    // Log test start
    test_logger_write_test_start(index, global_test_num, test);
    
    // Obtener contadores antes de ejecutar
    int passed_before = get_test_passed_count();
    int failed_before = get_test_failed_count();
    
    // Usar la nueva función que trabaja directamente con TestDescriptor
    execute_test_descriptor(test);
    
    // Determinar resultado comparando contadores
    int passed_after = get_test_passed_count();
    int failed_after = get_test_failed_count();
    
    bool test_passed = (passed_after > passed_before);
    bool test_failed = (failed_after > failed_before);
    
    // Log test result
    if (test_passed) {
        test_logger_write_test_result(index, global_test_num, true, NULL);
    } else if (test_failed) {
        test_logger_write_test_result(index, global_test_num, false, "Test failed");
    }
    
    return true;
}

// Ejecuta una secuencia de tests por índice
static int execute_sequence(int* indices, int count, const ExecutionConfig* config) {
    int executed = 0;
    
    for (int i = 0; i < count; i++) {
        // Guardar contador de fallos antes del test
        int failed_before = get_test_failed_count();
        
        if (execute_test_by_index(indices[i])) {
            executed++;
            
            // Verificar si el test falló y si debemos detener
            int failed_after = get_test_failed_count();
            if (config && config->stop_on_error && failed_after > failed_before) {
                debug_printf(0, "# Test failed. Stopping execution (STOP_ON_ERROR=1)\n");
                break;
            }
        }
    }
    
    return executed;
}

// Ejecuta tests en modo SEQUENTIAL
static int execute_sequential(const ExecutionConfig* config) {
    int executed = 0;
    
    if (config->specific_count > 0) {
        // Verificar si specific_indices fue inicializado explícitamente
        // Detectamos esto si algún índice está fuera de rango válido
        bool indices_initialized = true;
        
        for (int i = 0; i < config->specific_count && i < MAX_TESTS; i++) {
            if (config->specific_indices[i] < 0 || config->specific_indices[i] >= g_test_registry_count) {
                // Índice fuera de rango -> no fue inicializado correctamente
                indices_initialized = false;
                break;
            }
        }
        
        if (!indices_initialized) {
            // Generar índices automáticamente: 0, 1, 2, ..., N-1
            int count = config->specific_count;
            
            // Validar que no exceda el número de tests disponibles
            if (count > g_test_registry_count) {
                debug_printf(0, "# WARNING: specific_count (%d) exceeds available tests (%d)\n",
                           count, g_test_registry_count);
                debug_printf(0, "#          Adjusting to %d tests\n", g_test_registry_count);
                count = g_test_registry_count;
            }
            
            debug_printf(1, "# Executing first %d tests in sequential order\n", count);
            
            int* indices = (int*)malloc(count * sizeof(int));
            for (int i = 0; i < count; i++) {
                indices[i] = i;
            }
            
            executed = execute_sequence(indices, count, config);
            free(indices);
        } else {
            // Usar índices especificados
            debug_printf(1, "# Executing %d specific tests in sequential order\n", 
                        config->specific_count);
            executed = execute_sequence((int*)config->specific_indices, config->specific_count, config);
        }
    } else {
        // Ejecutar todos los tests en orden
        debug_printf(1, "# Executing all %d tests in sequential order\n", 
                    g_test_registry_count);
        
        int* indices = (int*)malloc(g_test_registry_count * sizeof(int));
        for (int i = 0; i < g_test_registry_count; i++) {
            indices[i] = i;
        }
        
        executed = execute_sequence(indices, g_test_registry_count, config);
        free(indices);
    }
    
    return executed;
}

// Ejecuta tests en modo REVERSE
static int execute_reverse(const ExecutionConfig* config) {
    int executed = 0;
    
    if (config->specific_count > 0) {
        // Verificar si specific_indices fue inicializado explícitamente
        bool indices_initialized = true;
        
        for (int i = 0; i < config->specific_count && i < MAX_TESTS; i++) {
            if (config->specific_indices[i] < 0 || config->specific_indices[i] >= g_test_registry_count) {
                indices_initialized = false;
                break;
            }
        }
        
        if (!indices_initialized) {
            // Generar índices automáticamente: N-1, N-2, ..., 1, 0
            int count = config->specific_count;
            
            // Validar que no exceda el número de tests disponibles
            if (count > g_test_registry_count) {
                debug_printf(0, "# WARNING: specific_count (%d) exceeds available tests (%d)\n",
                           count, g_test_registry_count);
                debug_printf(0, "#          Adjusting to %d tests\n", g_test_registry_count);
                count = g_test_registry_count;
            }
            
            debug_printf(1, "# Executing first %d tests in reverse order\n", count);
            
            int* indices = (int*)malloc(count * sizeof(int));
            for (int i = 0; i < count; i++) {
                indices[i] = count - 1 - i;
            }
            
            executed = execute_sequence(indices, count, config);
            free(indices);
        } else {
            // Ejecutar tests específicos en orden inverso
            debug_printf(1, "# Executing %d specific tests in reverse order\n", 
                        config->specific_count);
            
            int* reversed = (int*)malloc(config->specific_count * sizeof(int));
            for (int i = 0; i < config->specific_count; i++) {
                reversed[i] = config->specific_indices[config->specific_count - 1 - i];
            }
            
            executed = execute_sequence(reversed, config->specific_count, config);
            free(reversed);
        }
    } else {
        // Ejecutar todos en orden inverso
        debug_printf(1, "# Executing all %d tests in reverse order\n", 
                    g_test_registry_count);
        
        int* indices = (int*)malloc(g_test_registry_count * sizeof(int));
        for (int i = 0; i < g_test_registry_count; i++) {
            indices[i] = g_test_registry_count - 1 - i;
        }
        
        executed = execute_sequence(indices, g_test_registry_count, config);
        free(indices);
    }
    
    return executed;
}

// Ejecuta tests en modo RANDOM
static int execute_random(const ExecutionConfig* config) {
    int executed = 0;
    int count;
    int* indices;
    
    // Inicializar generador aleatorio
    srand((unsigned int)time(NULL));
    
    if (config->specific_count > 0) {
        // Verificar si specific_indices fue inicializado explícitamente
        bool indices_initialized = true;
        
        for (int i = 0; i < config->specific_count && i < MAX_TESTS; i++) {
            if (config->specific_indices[i] < 0 || config->specific_indices[i] >= g_test_registry_count) {
                indices_initialized = false;
                break;
            }
        }
        
        if (!indices_initialized) {
            // Generar índices automáticamente: 0, 1, 2, ..., N-1
            count = config->specific_count;
            
            // Validar que no exceda el número de tests disponibles
            if (count > g_test_registry_count) {
                debug_printf(0, "# WARNING: specific_count (%d) exceeds available tests (%d)\n",
                           count, g_test_registry_count);
                debug_printf(0, "#          Adjusting to %d tests\n", g_test_registry_count);
                count = g_test_registry_count;
            }
            
            indices = (int*)malloc(count * sizeof(int));
            for (int i = 0; i < count; i++) {
                indices[i] = i;
            }
            
            debug_printf(1, "# Randomizing first %d tests\n", count);
        } else {
            // Aleatorizar tests específicos
            count = config->specific_count;
            indices = (int*)malloc(count * sizeof(int));
            
            // Copiar índices específicos
            for (int i = 0; i < count; i++) {
                indices[i] = config->specific_indices[i];
            }
            
            debug_printf(1, "# Randomizing %d specific tests\n", count);
        }
    } else {
        // Aleatorizar todos los tests
        count = g_test_registry_count;
        indices = (int*)malloc(count * sizeof(int));
        
        for (int i = 0; i < count; i++) {
            indices[i] = i;
        }
        
        debug_printf(1, "# Randomizing all %d tests\n", count);
    }
    
    // Fisher-Yates shuffle
    for (int i = count - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int temp = indices[i];
        indices[i] = indices[j];
        indices[j] = temp;
    }
    
    debug_printf(1, "# Executing %d tests in random order\n", count);
    executed = execute_sequence(indices, count, config);
    
    free(indices);
    return executed;
}

// Genera la siguiente permutación lexicográfica
// Retorna true si existe, false si ya era la última permutación
static bool next_permutation(int* arr, int n) {
    // 1. Encontrar el elemento más grande arr[i] tal que arr[i] < arr[i+1]
    int i = n - 2;
    while (i >= 0 && arr[i] >= arr[i + 1]) {
        i--;
    }
    
    // Si no existe, ya es la última permutación
    if (i < 0) {
        return false;
    }
    
    // 2. Encontrar el elemento más grande arr[j] mayor que arr[i]
    int j = n - 1;
    while (arr[j] <= arr[i]) {
        j--;
    }
    
    // 3. Intercambiar arr[i] y arr[j]
    int temp = arr[i];
    arr[i] = arr[j];
    arr[j] = temp;
    
    // 4. Invertir la secuencia desde arr[i+1] hasta el final
    int left = i + 1;
    int right = n - 1;
    while (left < right) {
        temp = arr[left];
        arr[left] = arr[right];
        arr[right] = temp;
        left++;
        right--;
    }
    
    return true;
}

// Calcula factorial (con límite para evitar overflow)
static long long factorial(int n) {
    if (n > 20) return -1; // Overflow, retornar -1
    
    long long result = 1;
    for (int i = 2; i <= n; i++) {
        result *= i;
    }
    return result;
}

// Ejecuta tests en modo PERMUTATIONS
static int execute_permutations(const ExecutionConfig* config) {
    int count;
    int* indices;
    
    // Determinar qué tests usar
    if (config->specific_count > 0) {
        // Verificar si specific_indices fue inicializado explícitamente
        bool indices_initialized = true;
        
        for (int i = 0; i < config->specific_count && i < MAX_TESTS; i++) {
            if (config->specific_indices[i] < 0 || config->specific_indices[i] >= g_test_registry_count) {
                indices_initialized = false;
                break;
            }
        }
        
        if (!indices_initialized) {
            // Generar índices automáticamente: 0, 1, 2, ..., N-1
            count = config->specific_count;
            
            // Validar que no exceda el número de tests disponibles
            if (count > g_test_registry_count) {
                debug_printf(0, "# WARNING: specific_count (%d) exceeds available tests (%d)\n",
                           count, g_test_registry_count);
                debug_printf(0, "#          Adjusting to %d tests\n", g_test_registry_count);
                count = g_test_registry_count;
            }
            
            debug_printf(1, "# Generating permutations of first %d tests\n", count);
        } else {
            // Usar índices especificados
            count = config->specific_count;
            debug_printf(1, "# Generating permutations of %d specific tests\n", count);
        }
    } else {
        // Usar todos los tests
        count = g_test_registry_count;
        debug_printf(1, "# Generating permutations of all %d tests\n", count);
    }
    
    // Calcular número total de permutaciones posibles
    long long total_perms = factorial(count);
    if (total_perms < 0) {
        // Overflow: demasiadas permutaciones para calcular
        // Usamos LLONG_MAX como "infinito práctico"
        // La ejecución se controlará estrictamente por test_limit y permut_limit
        total_perms = LLONG_MAX;
        debug_printf(1, "# Total permutations: overflow (21! is too large to calculate)\n");
        debug_printf(1, "# Execution will be controlled by test_limit and permut_limit\n");
    } else {
        debug_printf(1, "# Total permutations: %lld\n", total_perms);
    }
    
    // Determinar cuántas permutaciones ejecutar
    // Si total_perms no cabe en int, usar INT_MAX para evitar overflow
    long long max_perms_as_int = (total_perms > INT_MAX) ? INT_MAX : total_perms;
    int perm_limit = (config->permut_limit > 0) ? config->permut_limit : (int)max_perms_as_int;
    if (perm_limit > max_perms_as_int) perm_limit = (int)max_perms_as_int;
    
    int test_limit = config->test_limit;
    
    debug_printf(1, "# Permutation limit: %s\n", 
               (config->permut_limit > 0) ? "restricted" : "none");
    debug_printf(1, "# Test execution limit: %s\n", 
               (config->test_limit > 0) ? "restricted" : "none");
    debug_printf(1, "# Will execute up to: %d permutations\n", perm_limit);
    if (test_limit > 0) {
        debug_printf(1, "# Will stop after: %d total test executions\n", test_limit);
    }
    
    // Advertencia si no hay límites configurados con overflow de permutaciones
    if (total_perms == LLONG_MAX && test_limit == 0 && config->permut_limit == 0) {
        debug_printf(0, "# WARNING: No limits set with 21! permutations - execution will run indefinitely!\n");
        debug_printf(0, "# STRONGLY recommend setting test_limit or permut_limit\n");
    } else if (count >= 10 && perm_limit == total_perms && test_limit == 0 && total_perms != LLONG_MAX) {
        debug_printf(0, "# WARNING: %d tests = %lld permutations. This will take a VERY long time!\n", 
                   count, total_perms);
        debug_printf(0, "# Consider setting config.permut_limit or config.test_limit\n");
    }
    
    // Crear array de índices inicial
    indices = (int*)malloc(count * sizeof(int));
    
    if (config->specific_count > 0) {
        bool indices_initialized = true;
        for (int i = 0; i < count; i++) {
            if (config->specific_indices[i] < 0 || config->specific_indices[i] >= g_test_registry_count) {
                indices_initialized = false;
                break;
            }
        }
        
        if (!indices_initialized) {
            // Generar 0, 1, 2, ...
            for (int i = 0; i < count; i++) {
                indices[i] = i;
            }
        } else {
            // Copiar índices especificados
            for (int i = 0; i < count; i++) {
                indices[i] = config->specific_indices[i];
            }
        }
    } else {
        // Todos los tests
        for (int i = 0; i < count; i++) {
            indices[i] = i;
        }
    }
    
    // Ejecutar permutaciones
    int perm_num = 0;
    int total_executed = 0;
    const char* stop_reason = "completed all permutations";
    
    do {
        perm_num++;
        
        debug_printf(1, "\n# ========== Permutation %d/%d ==========\n", perm_num, perm_limit);
        debug_printf(2, "# Order: ");
        for (int i = 0; i < count; i++) {
            debug_printf(2, "%d ", indices[i]);
        }
        debug_printf(2, "\n");
        
        // Ejecutar esta permutación
        int executed = execute_sequence(indices, count, config);
        total_executed += executed;
        
        // Verificar límite de tests ejecutados (PRIORIDAD ALTA)
        if (test_limit > 0 && total_executed >= test_limit) {
            stop_reason = "test execution limit reached";
            debug_printf(1, "# Reached test execution limit (%d tests)\n", test_limit);
            break;
        }
        
        // Si hay un error y stop_on_error está activo, detener
        if (config->stop_on_error && executed < count) {
            stop_reason = "error detected (stop_on_error=true)";
            debug_printf(0, "# Stopping permutations due to error (stop_on_error=true)\n");
            break;
        }
        
        // Verificar límite de permutaciones (PRIORIDAD BAJA)
        if (perm_num >= perm_limit) {
            stop_reason = "permutation limit reached";
            debug_printf(1, "# Reached permutation limit (%d permutations)\n", perm_limit);
            break;
        }
        
    } while (next_permutation(indices, count));
    
    debug_printf(1, "\n# ===== PERMUTATION EXECUTION SUMMARY =====\n");
    debug_printf(1, "# Completed: %d permutations\n", perm_num);
    debug_printf(1, "# Total test executions: %d\n", total_executed);
    debug_printf(1, "# Stop reason: %s\n", stop_reason);
    debug_printf(1, "# ==========================================\n");
    
    free(indices);
    return total_executed;
}

// Ejecuta tests según la configuración
int execute_tests(const ExecutionConfig* config) {
    if (!config) {
        debug_printf(0, "# ERROR: NULL configuration\n");
        return 0;
    }
    
    if (g_test_registry_count == 0) {
        debug_printf(0, "# ERROR: No tests loaded in registry\n");
        return 0;
    }
    
    // Inicializar logger si está habilitado
    if (config->log_to_file) {
        test_logger_init(config->log_file);
    }
    
    // Escribir header de ejecución
    test_logger_write_header(config);
    
    printf("\n");
    printf("=====================================================\n");
    printf("      TEST EXECUTION (Step 3)                       \n");
    printf("=====================================================\n");
    printf("# Mode: ");
    
    // Guardar contadores iniciales
    int initial_count = get_test_count();
    int initial_passed = get_test_passed_count();
    int initial_failed = get_test_failed_count();
    
    int executed = 0;
    
    switch (config->mode) {
        case SEQUENTIAL:
            printf("SEQUENTIAL\n");
            executed = execute_sequential(config);
            break;
        case REVERSE:
            printf("REVERSE\n");
            executed = execute_reverse(config);
            break;
        case RANDOM:
            printf("RANDOM\n");
            executed = execute_random(config);
            break;
        case PERMUTATIONS:
            printf("PERMUTATIONS\n");
            executed = execute_permutations(config);
            break;
        case RANDOM_SUBSET:
            printf("RANDOM_SUBSET (NOT IMPLEMENTED YET)\n");
            debug_printf(0, "# ERROR: RANDOM_SUBSET mode not implemented yet\n");
            executed = 0;
            break;
        default:
            printf("UNKNOWN\n");
            debug_printf(0, "# ERROR: Unknown execution mode: %d\n", config->mode);
            executed = 0;
            break;
    }
    
    // Calcular totales
    int total_executed = get_test_count() - initial_count;
    int total_passed = get_test_passed_count() - initial_passed;
    int total_failed = get_test_failed_count() - initial_failed;
    int total_skipped = 0;  // Por ahora no hay tests skipped
    
    // Escribir resumen final
    test_logger_write_summary(total_executed, total_passed, total_failed, total_skipped);
    
    // Cerrar logger
    if (config->log_to_file) {
        test_logger_close();
    }
    
    return executed;
}
