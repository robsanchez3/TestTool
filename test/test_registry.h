#ifndef TEST_REGISTRY_H
#define TEST_REGISTRY_H

#include "event_sim.h"
#include <stdbool.h>

#define MAX_TESTS 256
#define MAX_EVENTS_PER_TEST 16

// Modos de ejecución de tests
typedef enum {
    SEQUENTIAL,      // Orden secuencial 0→N-1
    REVERSE,         // Orden inverso N-1→0
    RANDOM,          // Orden aleatorio
    PERMUTATIONS,    // Todas las permutaciones posibles
    RANDOM_SUBSET    // Subconjunto aleatorio
} ExecutionMode;

// Evento programado en un test
typedef struct {
    test_event_type_t type;  // ENTER, CANCEL, GENERIC
    unsigned int tick;       // Tick en el que ejecutar (relativo)
} TestEvent;

// Descriptor completo de un test
typedef struct {
    int id;                          // Identificador único
    char name[128];                  // Nombre descriptivo
    char cfg_file[256];              // Ruta al archivo .cfg
    char log_file[256];              // Ruta al archivo .log
    TestEvent events[MAX_EVENTS_PER_TEST];  // Eventos programados
    int event_count;                 // Número de eventos
} TestDescriptor;

// Configuración de ejecución
typedef struct {
    ExecutionMode mode;              // Modo de ejecución
    int permut_limit;                // Límite de permutaciones (0 = sin límite)
    int test_limit;                  // Límite total de tests ejecutados (0 = sin límite)
    bool stop_on_error;              // Parar al primer error
    bool log_to_file;                // Escribir resultados a archivo
    char log_file[256];              // Ruta del archivo de log
    int specific_count;              // Número de tests específicos a ejecutar
    int specific_indices[MAX_TESTS]; // Índices de tests específicos
} ExecutionConfig;

// Registry global de tests
extern TestDescriptor g_test_registry[MAX_TESTS];
extern int g_test_registry_count;

#endif // TEST_REGISTRY_H
