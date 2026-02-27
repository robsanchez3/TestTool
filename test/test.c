#include "test.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "sim_com_o3.h"
#include "log_parser.h"
#include "debug_print.h"
#include "event_sim.h"
#include "test_registry.h"
#include "C:\Roberto\O3\OztDUI_UsbFlash\Drivers\O3\Fsm_o3\fsm_o3_operation.h"

#define MAX_FAILED_TESTS 10
#define MAX_WARNINGS 50

static int g_test_count = 0;
static int g_test_passed = 0;
static int g_test_failed = 0;
static int g_test_warnings = 0;

typedef struct {
    int test_number;
    char log_file[256];
    char comments[512];
} FailedTestInfo;

typedef struct {
    int test_number;
    char message[512];
} WarningInfo;

static FailedTestInfo g_failed_tests[MAX_FAILED_TESTS];
static int g_failed_test_count = 0;

static WarningInfo g_warnings[MAX_WARNINGS];
static int g_warning_count = 0;

extern LogData g_logData;  // Definido en sim_com_o3.c
extern FSM_O3_OPERATION_T GLB_fsm_o3;

// Estructura auxiliar para ejecutar tests
typedef struct {
    const char* cfg_file;
    const char* log_file;
    TestEvent* events;
    int event_count;
} TestExecutionParams;

// Función interna que contiene la lógica común de ejecución
static int internal_do_test(const TestExecutionParams* params) {
    debug_printf(1, "\n# Test %02d - Cfg: %s, Log: %s\n", g_test_count, params->cfg_file, params->log_file);

    // Reset del sistema
    sim_com_o3_reset();
    event_sim_reset();

    // Programar eventos
    for (int i = 0; i < params->event_count; i++) {
        debug_printf(1, "# Event %d, Tick %u\n", params->events[i].type, params->events[i].tick);
        schedule_test_event(params->events[i].type, GetTicks() + params->events[i].tick);
    }
    
    if (params->event_count == 0) {
        debug_printf(1, "# Warning: No additional events were scheduled.\n");
    }

    // Cargar configuración e inicializar log
    parse_cfg_and_update_fsm(params->cfg_file);
    sim_COM_O3_InitLog(params->log_file);
    
    // Verificar si hubo error al cargar el log
    if (sim_com_o3_get_state() == TEST_O3_ERROR) {
        debug_printf(0, "# Test aborted: Could not load log file\n");
        if (g_failed_test_count < MAX_FAILED_TESTS) {
            g_failed_tests[g_failed_test_count].test_number = g_test_count;
            strncpy(g_failed_tests[g_failed_test_count].log_file, params->log_file, sizeof(g_failed_tests[g_failed_test_count].log_file) - 1);
            g_failed_tests[g_failed_test_count].log_file[sizeof(g_failed_tests[g_failed_test_count].log_file) - 1] = '\0';
            snprintf(g_failed_tests[g_failed_test_count].comments, sizeof(g_failed_tests[g_failed_test_count].comments), "Could not open log file");
            g_failed_test_count++;
        }
        return 1;  // Retornar 1 = fallo
    }
    
    // Loop principal de ejecución
    while(1) {
        fsm_o3_main();
        AdvanceTicks(1);
        process_scheduled_test_events(GetTicks());
        TEST_O3_STATE state = sim_com_o3_get_state();
        
        if (state == TEST_O3_FINISHED) {
            debug_printf(1, "# Test finished successfully (ticks: %u)\n", GetTicks());
            
            // Generar evento CANCEL automático al finalizar el test
            debug_printf(2, "# Auto-generating CANCEL event\n");
            simulate_event(TEST_EVENT_CANCEL);
            
            reset_O3_fsm_state();
            return 0;  // Retornar 0 = éxito
        }
        
        if (state == TEST_O3_ERROR) {
            debug_printf(0, "# Test terminated due to error\n");
            if (g_failed_test_count < MAX_FAILED_TESTS) {
                g_failed_tests[g_failed_test_count].test_number = g_test_count;
                strncpy(g_failed_tests[g_failed_test_count].log_file, params->log_file, sizeof(g_failed_tests[g_failed_test_count].log_file) - 1);
                g_failed_tests[g_failed_test_count].log_file[sizeof(g_failed_tests[g_failed_test_count].log_file) - 1] = '\0';
                g_failed_tests[g_failed_test_count].comments[0] = '\0';
                for (int c = 0; c < g_logData.comment_count && c < 5; c++) {
                    if (c > 0) strcat(g_failed_tests[g_failed_test_count].comments, " | ");
                    strncat(g_failed_tests[g_failed_test_count].comments, g_logData.comments[c], sizeof(g_failed_tests[g_failed_test_count].comments) - strlen(g_failed_tests[g_failed_test_count].comments) - 1);
                }
                g_failed_test_count++;
            }

            for(int i=0; i<250; i++) {
                fsm_o3_main();
                AdvanceTicks(7);
            }
            reset_O3_fsm_state();
            return 1;  // Retornar 1 = fallo
        }
    }
}

void no_test(const char *file1, const char *file2, ...) {}

void do_test(const char *file1, const char *file2, ...) {
    g_test_count++;
    
    if (!file1 || !file2) {
        debug_printf(0, "# Error: At least two parameters are required (file path).\n");
        g_test_failed++;
        return;
    }

    // Parsear eventos de varargs y crear array de TestEvent
    TestEvent events[MAX_EVENTS_PER_TEST];
    int event_count = 0;
    
    va_list args;
    va_start(args, file2);
    while (event_count < MAX_EVENTS_PER_TEST) {
        int event = va_arg(args, int);
        if (event == END_TEST) {
            break;
        }
        unsigned int tick = va_arg(args, unsigned int);
        events[event_count].type = event;
        events[event_count].tick = tick;
        event_count++;
    }
    va_end(args);

    // Crear parámetros de ejecución
    TestExecutionParams params = {
        .cfg_file = file1,
        .log_file = file2,
        .events = events,
        .event_count = event_count
    };

    // Ejecutar test usando lógica común
    int result = internal_do_test(&params);
    
    // Actualizar contadores
    if (result == 0) {
        g_test_passed++;
    } else {
        g_test_failed++;
    }
}

// Nueva función para ejecutar test desde TestDescriptor
void execute_test_descriptor(const TestDescriptor* desc) {
    g_test_count++;
    
    if (!desc) {
        debug_printf(0, "# Error: Invalid test descriptor (NULL).\n");
        g_test_failed++;
        return;
    }

    // Crear parámetros de ejecución desde el descriptor
    TestExecutionParams params = {
        .cfg_file = desc->cfg_file,
        .log_file = desc->log_file,
        .events = (TestEvent*)desc->events,  // Cast para compatibilidad
        .event_count = desc->event_count
    };

    // Ejecutar test usando lógica común
    int result = internal_do_test(&params);
    
    // Actualizar contadores
    if (result == 0) {
        g_test_passed++;
    } else {
        g_test_failed++;
    }
}

void print_test_summary(void) {
    debug_printf(0, "\n");
    debug_printf(0, "- TEST SUMMARY\n");
    debug_printf(0, "- Total tests: %d.  Passed: %d  -  Warnings: %d  -  Failed: %d\n", g_test_count, g_test_passed, g_test_warnings, g_test_failed);
    
    if (g_test_failed > 0) {
        debug_printf(0, "\n- Failed tests:\n");
        for (int i = 0; i < g_failed_test_count && i < MAX_FAILED_TESTS; i++) {
            debug_printf(0, "-   Test %02d: %s", g_failed_tests[i].test_number, g_failed_tests[i].log_file);
            if (g_failed_tests[i].comments[0] != '\0') {
                // Eliminar '#' y espacios al principio del comentario
                char *comment_ptr = g_failed_tests[i].comments;
                while (*comment_ptr && (*comment_ptr == '#' || *comment_ptr == ' ')) {
                    comment_ptr++;
                }
                debug_printf(0, ". %s\n", comment_ptr);
            } else {
                debug_printf(0, "\n");
            }
        }
        
        if (g_test_failed > MAX_FAILED_TESTS) {
            debug_printf(0, "-   ... and %d more failed test(s) not listed\n", 
                        g_test_failed - MAX_FAILED_TESTS);
        }
    } else {
        debug_printf(0, "\n- All tests passed successfully!\n");
    }    
    if (g_warning_count > 0) {
        debug_printf(0, "\n- Warnings (%d):\n", g_warning_count);
        for (int i = 0; i < g_warning_count && i < MAX_WARNINGS; i++) {
            debug_printf(0, "-   Test %02d: %s\n", g_warnings[i].test_number, g_warnings[i].message);
        }
        if (g_warning_count > MAX_WARNINGS) {
            debug_printf(0, "-   ... and %d more warning(s) not listed\n", g_warning_count - MAX_WARNINGS);
        }
    }
    debug_printf(0, "\n\n\n");
}

void reset_test_counters(void) {
    g_test_count = 0;
    g_test_passed = 0;
    g_test_failed = 0;
    g_test_warnings = 0;
    g_failed_test_count = 0;
    g_warning_count = 0;
    memset(g_failed_tests, 0, sizeof(g_failed_tests));
    memset(g_warnings, 0, sizeof(g_warnings));
}

void set_internal_fsm_debug(int level) {
    printf("# Setting internal FSM debug level to %d\n", level);
        GLB_fsm_o3.DebLevel = level; // Nivel de debug detallado
}

// Getter functions for test counters
int get_test_count(void) {
    return g_test_count;
}

int get_test_passed_count(void) {
    return g_test_passed;
}

int get_test_failed_count(void) {
    return g_test_failed;
}

void add_test_warning(const char* message) {
    if (g_warning_count < MAX_WARNINGS) {
        g_warnings[g_warning_count].test_number = g_test_count;
        strncpy(g_warnings[g_warning_count].message, message, sizeof(g_warnings[g_warning_count].message) - 1);
        g_warnings[g_warning_count].message[sizeof(g_warnings[g_warning_count].message) - 1] = '\0';
        g_warning_count++;
    }
    g_test_warnings++;
}
void set_fsm_genration_mode(int mode) {
    GLB_fsm_o3.GenerationMode = mode;
}
void reset_O3_fsm_state(void){
    GLB_fsm_o3.CurrentState = &GLB_fsm_o3.States[STATE_WAITING_FOR_PROTOCOL];
    GLB_fsm_o3.LastState = GLB_fsm_o3.CurrentState;
}