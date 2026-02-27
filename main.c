#include <stdio.h>
#include <string.h>
#include "test/sim_com_o3.h"
#include "fakes/Ticks.h"
#include "test/cfg_parser.h"
#include "test/event_sim.h"
#include "test/test.h"
#include "test/debug_print.h"
#include "test/test_loader.h"
#include "test/test_executor.h"
#include "test/test_registry.h"
#include "test/test_utils.h"

#include "C:\Roberto\O3\OztDUI_UsbFlash\Drivers\O3\Fsm_o3\fsm_o3.h"
#include "C:\Roberto\O3\OztDUI_UsbFlash\Drivers\O3\Fsm_o3\fsm_o3_operation.h"

// ============================================================
// TEST EXECUTION CONFIGURATION
// ============================================================

// Activar sistema de tests desde archivo CSV (1) o usar llamadas directas (0)
#define USE_TEST_FILE 0

// Configuración de ejecución cuando USE_TEST_FILE = 1
#define EXECUTION_MODE SEQUENTIAL      // SEQUENTIAL, REVERSE, RANDOM, PERMUTATIONS, RANDOM_SUBSET
#define SPECIFIC_COUNT 0               // 0 = todos los tests, N = primeros N tests
#define PERMUT_LIMIT 0                 // 0 = sin límite, N = máximo N permutaciones
#define TEST_LIMIT 4000               // 0 = sin límite, N = máximo N ejecuciones totales
#define STOP_ON_ERROR 1                // 0 = continuar, 1 = parar al primer error
#define LOG_TO_FILE 1                  // 0 = solo pantalla, 1 = pantalla + archivo
#define LOG_FILE_PATH "test_results.log"
#define AVG_TEST_TIME_MS 50            // Tiempo promedio estimado por test en milisegundos
#define WARNING_THRESHOLD_MIN 1        // Umbral para mostrar warning (en minutos, default=7 días=10080 min)

// ============================================================
        

extern FSM_O3_OPERATION_T GLB_fsm_o3;

int main() {

    // Activación del debug del entorno de pruebas
    // 0 = nada
    // 1 = mínimo
    set_debug_level(1);  

    /*
    Initial test. Mandatory.
    */
    ResetTicks();
    set_internal_fsm_debug(D_LEV_NONE);
    do_test("log/config/continuo.cfg", "log/Quick_init_00.log", END_TEST);

    // ============================================================
    // SISTEMA DE EJECUCIÓN DE TESTS
    // ============================================================

#if USE_TEST_FILE
    // MODO ARCHIVO: Cargar y ejecutar tests desde archivo CSV
    printf("\n");
    printf("=====================================================\n");
    printf("      DYNAMIC TEST EXECUTION SYSTEM                 \n");
    printf("=====================================================\n");
    printf("\n");
    
    printf("Loading tests from tests.csv...\n");
    int loaded = load_tests_from_file("tests.csv");
    if (loaded == -2) {
        printf("\nFATAL ERROR: Required test file not found. Test process stopped.\n");
        print_test_summary();
        return 2;
    }
    if (loaded <= 0) {
        printf("ERROR: Failed to load tests from file\n");
        print_test_summary();
        return 1;
    }
    printf("Loaded %d tests successfully\n\n", loaded);
    
    // Configurar ejecución según defines
    ExecutionConfig config = {
        .mode = EXECUTION_MODE,
        .specific_count = SPECIFIC_COUNT,
        .permut_limit = PERMUT_LIMIT,
        .test_limit = TEST_LIMIT,
        .stop_on_error = STOP_ON_ERROR,
        .log_to_file = LOG_TO_FILE
    };
    
    if (LOG_TO_FILE) {
        strncpy(config.log_file, LOG_FILE_PATH, sizeof(config.log_file) - 1);
        config.log_file[sizeof(config.log_file) - 1] = '\0';
    }
    
    // Mostrar configuración
    printf("Execution configuration:\n");
    printf("  Mode: ");
    switch(config.mode) {
        case SEQUENTIAL: printf("SEQUENTIAL\n"); break;
        case REVERSE: printf("REVERSE\n"); break;
        case RANDOM: printf("RANDOM\n"); break;
        case PERMUTATIONS: printf("PERMUTATIONS\n"); break;
        case RANDOM_SUBSET: printf("RANDOM_SUBSET\n"); break;
    }
    
    if (config.specific_count > 0) {
        int effective_count = config.specific_count;
        if (effective_count > loaded) {
            effective_count = loaded;
        }
        printf("  Tests to execute: First %d tests", config.specific_count);
        if (config.specific_count > loaded) {
            printf(" (adjusted to %d - total available)", effective_count);
        }
        printf("\n");
    } else {
        printf("  Tests to execute: ALL (%d tests)\n", loaded);
    }
    
    if (config.mode == PERMUTATIONS) {
        if (config.permut_limit > 0) {
            printf("  Permutation limit: %d\n", config.permut_limit);
        } else {
            printf("  Permutation limit: ALL\n");
        }
        if (config.test_limit > 0) {
            printf("  Test execution limit: %d\n", config.test_limit);
        } else {
            printf("  Test execution limit: NONE\n");
        }
    }
    
    printf("  Stop on error: %s\n", config.stop_on_error ? "YES" : "NO");
    printf("  Log to file: %s", config.log_to_file ? "YES" : "NO");
    if (config.log_to_file) {
        printf(" (%s)", config.log_file);
    }
    printf("\n\n");
    
    // Estimar tiempo de ejecución
    int test_count = (config.specific_count > 0) ? config.specific_count : loaded;
    if (test_count > loaded) test_count = loaded;
    bool warning_shown = estimate_execution_time(config.mode, test_count, AVG_TEST_TIME_MS, WARNING_THRESHOLD_MIN, config.permut_limit, config.test_limit);
    printf("\n");
    
    // Si se mostró warning, pedir confirmación al usuario
    if (warning_shown) {
        printf("Press ENTER to continue or Ctrl+C to cancel...");
        fflush(stdout);
        getchar();
        printf("\n");
    }
    
    // Ejecutar tests
    int executed = execute_tests(&config);
    
    printf("\n");
    printf("=====================================================\n");
    printf("      TEST EXECUTION COMPLETE                       \n");
    printf("=====================================================\n");
    printf("Tests executed: %d\n", executed);
    printf("\n");
    
    print_test_summary();

#else
    // MODO DIRECTO: Llamadas directas a do_test()
    printf("\n");
    printf("=====================================================\n");
    printf("      DIRECT TEST EXECUTION MODE                    \n");
    printf("=====================================================\n");
    printf("\n");
    
#if 1
/*
    Test develop
*/
    // Activar debug interno de la FSM
    set_internal_fsm_debug(D_LEV_ALL);
//  set_internal_fsm_debug(D_LEV_NONE);
//  set_internal_fsm_debug(D_LEV_0 | D_LEV_2 );

    set_fsm_genration_mode(0); 

//	                  SendGenerationCommands(GLB_fsm_o3.GenerationMode, 10);

    do_test("log/config/saline_100_20_30_1.cfg", "log/saline_100_20_30_1_cancel_reinfusion_gm0.log", TEST_EVENT_ENTER, 80000L, TEST_EVENT_CANCEL, 100000L, END_TEST);



    print_test_summary();
    return 0;   
#endif

    /*
    Generation mode 0 tests
    */
    // Activar debug interno de la FSM
    set_internal_fsm_debug(D_LEV_NONE);
    set_fsm_genration_mode(0); 

    do_test("log/config/syringe_20.cfg", "log/Syringe10_20_gm0.log", END_TEST);
    do_test("log/config/syringe_0.cfg", "log/Syringe10_0_not_inseted_gm0.log", END_TEST);
    do_test("log/config/syringe_0.cfg", "log/Syringe10_0_removed_gm0.log", END_TEST);
    do_test("log/config/syringe_0.cfg", "log/Syringe10_0_cancelled_gm0.log", TEST_EVENT_CANCEL, 10000L,END_TEST);

    do_test("log/config/manual_syringe_20.cfg", "log/ManualSyringe100_20_gm0.log", TEST_EVENT_ENTER, 15000L, TEST_EVENT_GENERIC, 25000L, TEST_EVENT_CANCEL, 30000L, END_TEST);

    do_test("log/config/continuo_15_30_1.cfg", "log/continuous_15_30_1_clean_gm0.log", END_TEST);
    do_test("log/config/continuo_15_30_1.cfg", "log/continuous_15_30_1_cancel_after_30_gm0.log", TEST_EVENT_CANCEL, 30000L, END_TEST);
    do_test("log/config/continuo_15_30_1.cfg", "log/continuous_15_30_1_clean_cancel_after_5_gm0.log", TEST_EVENT_CANCEL, 68400L, END_TEST);
    do_test("log/config/continuo_15_30_1.cfg", "log/continuous_15_30_1_clean_extend_once_after_5_gm0.log", TEST_EVENT_ENTER, 68400L, END_TEST);

    do_test("log/config/r_insufflation_1_30_2000.cfg", "log/r_insufflation_1_30_2000_play_15_pause_25_play_35_cancel_45_gm0.log", TEST_EVENT_ENTER, 15000L, TEST_EVENT_ENTER, 25000L, TEST_EVENT_ENTER, 35000L, TEST_EVENT_CANCEL, 45000L, END_TEST);
    do_test("log/config/v_insufflation_20_20_10.cfg", "log/v_insufflation_20_20_10_play_20_pause_30_cancel_40_cancel_45_gm0.log", TEST_EVENT_ENTER, 20000L, TEST_EVENT_ENTER, 30000L, TEST_EVENT_CANCEL, 40000L, END_TEST);

    do_test("log/config/manual_5_15.cfg", "log/manual_5_15_play_20_release_30_cancel_40_gm0.log", TEST_EVENT_ENTER, 20000L, TEST_EVENT_GENERIC, 30000L, TEST_EVENT_CANCEL, 35000L, END_TEST);

    do_test("log/config/vacuum_t_40.cfg", "log/vacuum_t_40_gm0.log", END_TEST);
    do_test("log/config/vacuum_t_40.cfg", "log/vacuum_t_40_pause_play_cancel_gm0.log", TEST_EVENT_ENTER, 10000L, TEST_EVENT_ENTER, 20000L, TEST_EVENT_CANCEL, 30000L,END_TEST);

    do_test("log/config/vacuum_p_700.cfg", "log/vacuum_p_700_gm0.log", END_TEST);
    do_test("log/config/vacuum_p_700.cfg", "log/vacuum_p_700_pause_play_cancel_gm0.log", TEST_EVENT_ENTER, 10000L, TEST_EVENT_ENTER, 20000L, TEST_EVENT_CANCEL, 30000L,END_TEST);

    do_test("log/config/closed_bag10_10_10_1.cfg", "log/closed_bag_10_10_10_1_gm0.log", END_TEST);
    do_test("log/config/closed_bag10_0_10_1.cfg", "log/closed_bag_10_0_10_1_skip_v1_gm0.log", TEST_EVENT_ENTER, 5000L,END_TEST);
    do_test("log/config/closed_bag10_0_10_1.cfg", "log/closed_bag_10_0_10_1_skip_filling_gm0.log", TEST_EVENT_ENTER, 25000L,END_TEST);
    do_test("log/config/closed_bag10_0_10_1.cfg", "log/closed_bag_10_0_10_1_skip_waiting_gm0.log", TEST_EVENT_ENTER, 50000L,END_TEST);
    do_test("log/config/closed_bag10_0_10_1.cfg", "log/closed_bag_10_0_10_1_skip_v2_gm0.log", TEST_EVENT_ENTER, 90000L,END_TEST);
    do_test("log/config/closed_bag10_0_10_1.cfg", "log/closed_bag_10_0_10_1_cancel_v1_gm0.log", TEST_EVENT_ENTER, 5000L,END_TEST);
    do_test("log/config/closed_bag10_0_10_1.cfg", "log/closed_bag_10_0_10_1_cancel_filling_gm0.log", TEST_EVENT_CANCEL, 20000L,END_TEST);
    do_test("log/config/closed_bag10_0_10_1.cfg", "log/closed_bag_10_0_10_1_cancel_waiting_gm0.log", TEST_EVENT_CANCEL, 35000L,END_TEST);
    do_test("log/config/closed_bag10_0_10_1.cfg", "log/closed_bag_10_0_10_1_cancel_v2_gm0.log", TEST_EVENT_CANCEL, 90000L,END_TEST);

    do_test("log/config/open_bag15_20_1_10.cfg", "log/open_bag_15_20_1_10_gm0.log", END_TEST);
    do_test("log/config/open_bag0_20_1_10.cfg", "log/open_bag_0_20_1_10_skip_filling_gm0.log", TEST_EVENT_ENTER, 20000L,END_TEST);
    do_test("log/config/open_bag0_20_1_10.cfg", "log/open_bag_0_20_1_10_skip_vacuum_gm0.log", TEST_EVENT_ENTER, 75000L,END_TEST);
    do_test("log/config/open_bag0_20_1_10.cfg", "log/open_bag_0_20_1_10_cancel_filling_gm0.log", TEST_EVENT_CANCEL, 20000L,END_TEST);
    do_test("log/config/open_bag0_20_1_10.cfg", "log/open_bag_0_20_1_10_cancel_vacuum_gm0.log", TEST_EVENT_CANCEL, 75000L,END_TEST);

    do_test("log/config/dose_15_2001.cfg", "log/dose_15_2001_gm0.log", END_TEST);
    do_test("log/config/dose_15_2001.cfg", "log/dose_15_2001_cancel_gm0.log", TEST_EVENT_CANCEL, 20000L,END_TEST);

    do_test("log/config/saline_100_20_30_1.cfg", "log/saline_100_20_30_1_gm0.log", TEST_EVENT_ENTER, 80000L, END_TEST);
    do_test("log/config/saline_100_20_30_1.cfg", "log/saline_100_20_30_1_cancel_bublig_gm0.log", TEST_EVENT_CANCEL, 20000L, END_TEST);
    do_test("log/config/saline_100_20_30_1.cfg", "log/saline_100_20_30_1_cancel_reinfusion_gm0.log", TEST_EVENT_ENTER, 80000L, TEST_EVENT_CANCEL, 100000L, END_TEST);

    /*
    Generation mode 1 tests
    */
    set_fsm_genration_mode(1); 

    print_test_summary();

#endif

    return 0;
}


