#include "sim_com_o3.h"
#include <stdio.h>
#include "log_parser.h"
#include <string.h>
#include <stdlib.h>
#include "debug_print.h"
#include "event_sim.h"
#include "../fakes/Ticks.h"

#define RX_SIM_BUFFER_SIZE 512
#define MAX_COMMAND_TRACK 256
#define MAX_MANDATORIES 128

LogData g_logData;
static int g_log_loaded = 0;
static char rx_sim_buffer[RX_SIM_BUFFER_SIZE];
static int rx_sim_head = 0, rx_sim_tail = 0;
static int last_command_idx = 0; // Para buscar la siguiente aparición
static struct {
    char cmd[MAX_COMMAND_LEN];
    int count;           // Número de veces que se ha usado este comando
    int total_in_log;    // Total de apariciones en el log
} command_track[MAX_COMMAND_TRACK];
static int command_track_size = 0;
static char mandatories[MAX_MANDATORIES][MAX_COMMAND_LEN];
static int mandatories_count = 0;
#define MAX_EXPECTED_MANDATORIES 4096
static char expected_mandatories[MAX_EXPECTED_MANDATORIES][MAX_COMMAND_LEN];
static int expected_mandatories_line[MAX_EXPECTED_MANDATORIES];  // Números de línea correspondientes
static int expected_mandatories_count = 0;
static int current_expected_idx = 0;
// Variables de supervisión de mandatorios
static int supervision_done = 0;
static int supervision_started = 0;
static int forced_error_mode = 0;  // Indica si estamos en modo error forzado
static int last_processed_log_line = 0;  // Última línea del .log procesada
static int is_first_test = 1;  // Indica si es el primer test de la ejecución
static int consecutive_heartbeats = 0;  // Contador de heartbeats consecutivos
#define HEARTBEAT_THRESHOLD 60  // Número de heartbeats para considerar FSM en estado idle

static void load_mandatories(const char *path);
static int is_mandatory(const char *cmd);
static void count_command_occurrences_in_log(void);
static void force_error(void);
static uint32_t get_ticks_for_command(const char *cmd);

static TEST_O3_STATE g_test_o3_state = TEST_O3_NOT_STARTED;
TEST_O3_STATE sim_com_o3_get_state(void) {
    return g_test_o3_state;
}

void sim_com_o3_set_state(TEST_O3_STATE state) {
    g_test_o3_state = state;
}

int sim_com_o3_get_last_log_line(void) {
    return last_processed_log_line;
}

static void rx_sim_push(const char *data) {
    while (*data) {
        rx_sim_buffer[rx_sim_head] = *data++;
        rx_sim_head = (rx_sim_head + 1) % RX_SIM_BUFFER_SIZE;
    }
}

void sim_com_o3_reset(void) {
        supervision_done = 0;
        supervision_started = 0;
        forced_error_mode = 0;  // Resetear modo error forzado
        last_processed_log_line = 0;  // Resetear contador de línea
        consecutive_heartbeats = 0;  // Resetear contador de heartbeats
    memset(&g_logData, 0, sizeof(g_logData));
    g_log_loaded = 0;
    memset(rx_sim_buffer, 0, sizeof(rx_sim_buffer));
    rx_sim_head = rx_sim_tail = 0;
    last_command_idx = 0;
    memset(command_track, 0, sizeof(command_track));
    command_track_size = 0;
    memset(mandatories, 0, sizeof(mandatories));
    mandatories_count = 0;
    memset(expected_mandatories, 0, sizeof(expected_mandatories));
    expected_mandatories_count = 0;
    current_expected_idx = 0;
    g_test_o3_state = TEST_O3_NOT_STARTED;
}

void sim_COM_O3_InitLog(const char *log_path) {
    if (parse_log(log_path, &g_logData) == 0) {
        g_log_loaded = 1;
        debug_printf(3, "# Log loaded successfully: %s\n", log_path);
        g_test_o3_state = TEST_O3_RUNNING;
        
        // Contar apariciones de comandos en el log
        count_command_occurrences_in_log();
        
        // Programar automáticamente evento ENTER al inicio del test (excepto el primero)
        if (!is_first_test) {
            schedule_auto_test_event(TEST_EVENT_ENTER, GetTicks());
            debug_printf(2, "# Auto-scheduled ENTER event at tick %u\n", GetTicks());
        } else {
            is_first_test = 0;  // Marcar que ya pasó el primer test
            debug_printf(2, "# First test - no auto ENTER event\n");
        }
    } else {
        g_log_loaded = 0;
        debug_printf(0, "# ERROR: Could not load log: %s\n", log_path);
        g_test_o3_state = TEST_O3_ERROR;  // Establecer estado de error
    }
    rx_sim_head = rx_sim_tail = 0;
    last_command_idx = 0;
    load_mandatories("test/config/mandatories.txt");
    expected_mandatories_count = 0;
    current_expected_idx = 0;
    for (int i = 0; i < g_logData.count; ++i) {
        for (int j = 0; j < mandatories_count; ++j) {
            if (match_pattern(g_logData.entries[i].command, mandatories[j])) {
                strncpy(expected_mandatories[expected_mandatories_count], g_logData.entries[i].command, MAX_COMMAND_LEN-1);
                expected_mandatories[expected_mandatories_count][MAX_COMMAND_LEN-1] = '\0';
                char *p = expected_mandatories[expected_mandatories_count];
                while (*p) { if (*p == '\n' || *p == '\r') { *p = '\0'; break; } p++; }
                expected_mandatories_line[expected_mandatories_count] = g_logData.entries[i].line_number;  // Guardar línea
                expected_mandatories_count++;
                break;
            }
        }
        if (expected_mandatories_count >= MAX_EXPECTED_MANDATORIES) {
            debug_printf(0, "# WARNING: Maximum expected mandatories limit (%d) reached. Remaining commands will not be validated.\n", MAX_EXPECTED_MANDATORIES);
            break;
        }
    }
    debug_printf(1, "# Loaded %d mandatory commands from log\n", expected_mandatories_count);
    
    // Debug: mostrar todos los mandatorios esperados
    if (expected_mandatories_count > 0 && expected_mandatories_count <= 50) {
        debug_printf(2, "# Expected mandatory commands:\n");
        for (int i = 0; i < expected_mandatories_count; i++) {
            char clean_exp[MAX_COMMAND_LEN];
            strncpy(clean_exp, expected_mandatories[i], MAX_COMMAND_LEN-1);
            clean_exp[MAX_COMMAND_LEN-1] = '\0';
            char *p = clean_exp;
            while (*p) { if (*p == '\n' || *p == '\r') { *p = '\0'; break; } p++; }
            debug_printf(2, "#   [%d] Line %d: %s\n", i, expected_mandatories_line[i], clean_exp);
        }
    }
}

void sim_COM_O3_PutString(uint8_t *Data) {
    if (!g_log_loaded) return;
    
    // Si estamos en modo error forzado, siempre responder con error
    if (forced_error_mode) {
        force_error();
        return;
    }
    
    char clean_cmd[MAX_COMMAND_LEN];
    int i = 0;
    for (; Data[i] && i < MAX_COMMAND_LEN-1; ++i) {
        if (Data[i] == '\r' || Data[i] == '\n') break;
        clean_cmd[i] = Data[i];
    }
    clean_cmd[i] = '\0';
    
    // Detectar heartbeat: si es {* y la supervisión ha comenzado pero no terminado
    if (strncmp(clean_cmd, "{*", 2) == 0) {
        if (supervision_started && !supervision_done) {
            consecutive_heartbeats++;
            debug_printf(3, "# Heartbeat detected [%d/%d]: %s\n", consecutive_heartbeats, HEARTBEAT_THRESHOLD, clean_cmd);
            
            // Si hemos recibido suficientes heartbeats, la FSM está en estado idle estable
            if (consecutive_heartbeats >= HEARTBEAT_THRESHOLD) {
                debug_printf(1, "# FSM in stable idle state after %d heartbeats\n", consecutive_heartbeats);
                
                // Verificar si procesamos todos los mandatory commands
                if (current_expected_idx < expected_mandatories_count) {
                    debug_printf(0, "# WARNING: Processed %d of %d mandatory commands before entering idle\n", current_expected_idx, expected_mandatories_count);
                    // Registrar warning en el sistema de tests
                    extern void add_test_warning(const char* message);
                    char warning_msg[256];
                    snprintf(warning_msg, sizeof(warning_msg), "Processed %d of %d mandatory commands before entering idle", 
                             current_expected_idx, expected_mandatories_count);
                    add_test_warning(warning_msg);
                } else {
                    debug_printf(1, "# Processed %d of %d mandatory commands before entering idle\n", current_expected_idx, expected_mandatories_count);
                }
                
                debug_printf(1, "# Test considered FINISHED (FSM reached stable state)\n");
                supervision_done = 1;
                g_test_o3_state = TEST_O3_FINISHED;
            }
        }
        // Para heartbeats, buscar respuesta y salir temprano
        int occurrence = get_command_occurrence(clean_cmd);
        int idx = find_command(&g_logData, clean_cmd, occurrence);
        if (idx >= 0) {
            rx_sim_push(g_logData.entries[idx].response);
        }
        uint32_t ticks = get_ticks_for_command(clean_cmd);
        AdvanceTicks(ticks);
        return;
    } else {
        // Resetear contador si recibimos comando no-heartbeat
        if (consecutive_heartbeats > 0) {
            debug_printf(3, "# Non-heartbeat command received, resetting heartbeat counter\n");
            consecutive_heartbeats = 0;
        }
    }
    if (!is_mandatory(clean_cmd)) {
        // Debug: si ya terminó la supervisión y seguimos recibiendo comandos
        if (supervision_done) {
            debug_printf(3, "# Non-mandatory command after supervision done: %s\n", clean_cmd);
        }
        // Obtener el número de ocurrencia actual para este comando
        int occurrence = get_command_occurrence(clean_cmd);
        
        // Buscar la respuesta correspondiente a esta ocurrencia
        int idx = find_command(&g_logData, clean_cmd, occurrence);
        
        // Si no existe esa ocurrencia, usar la última disponible
        if (idx < 0) {
            // Buscar cuántas hay en total
            int tracker_idx = -1;
            for (int j = 0; j < command_track_size; j++) {
                if (strcmp(command_track[j].cmd, clean_cmd) == 0) {
                    tracker_idx = j;
                    break;
                }
            }
            
            if (tracker_idx >= 0 && command_track[tracker_idx].total_in_log > 0) {
                // Usar la última aparición
                idx = find_command(&g_logData, clean_cmd, command_track[tracker_idx].total_in_log);
                debug_printf(0, "# WARNING: Command '%s' requested %d times but log only has %d. Using last response.\n", 
                       clean_cmd, occurrence, command_track[tracker_idx].total_in_log);
            }
        }
        
        int found = 0;
        if (idx >= 0) {
            rx_sim_push(g_logData.entries[idx].response);
            last_processed_log_line = g_logData.entries[idx].line_number;  // Actualizar última línea procesada
//          printf("# Returning response #%d for command: %s\n", occurrence, clean_cmd);
            found = 1;
        }
        
        if (!found) {
            debug_printf(0, "# ERROR: No response found in log for command: %s\n", clean_cmd);
            g_test_o3_state = TEST_O3_ERROR;
            return;
        }
    } else {
        if (!supervision_done) {
            if (current_expected_idx >= expected_mandatories_count) {
                debug_printf(0, "# ERROR: Received more mandatory commands than expected. Got: %s\n", clean_cmd);
                g_test_o3_state = TEST_O3_ERROR;
                return;
            }
            if (match_pattern(clean_cmd, expected_mandatories[current_expected_idx])) {
                if (!supervision_started && current_expected_idx == 0) {
                    char first_cmd[MAX_COMMAND_LEN];
                    strncpy(first_cmd, clean_cmd, MAX_COMMAND_LEN-1);
                    first_cmd[MAX_COMMAND_LEN-1] = '\0';
                    char *p = first_cmd;
                    while (*p) { if (*p == '\n' || *p == '\r') { *p = '\0'; break; } p++; }
                    debug_printf(3, "# START OF MANDATORY SUPERVISION: First mandatory received: %s\n", first_cmd);
                    supervision_started = 1;
                }
                current_expected_idx++;
                debug_printf(2, "# Mandatory command match [%d/%d]: %s\n", current_expected_idx, expected_mandatories_count, clean_cmd);
                if (current_expected_idx == expected_mandatories_count) {
                    char last_cmd[MAX_COMMAND_LEN];
                    strncpy(last_cmd, clean_cmd, MAX_COMMAND_LEN-1);
                    last_cmd[MAX_COMMAND_LEN-1] = '\0';
                    char *p = last_cmd;
                    while (*p) { if (*p == '\n' || *p == '\r') { *p = '\0'; break; } p++; }
                    debug_printf(1, "# All %d mandatory commands verified. Last mandatory received: %s\n", expected_mandatories_count, last_cmd);
                    debug_printf(1, "# Marking test as FINISHED at tick=%u\n", GetTicks());
                    supervision_done = 1;
                    g_test_o3_state = TEST_O3_FINISHED;
                } else {
                    // Mostrar cuál es el siguiente mandatorio esperado
                    char next_exp[MAX_COMMAND_LEN];
                    strncpy(next_exp, expected_mandatories[current_expected_idx], MAX_COMMAND_LEN-1);
                    next_exp[MAX_COMMAND_LEN-1] = '\0';
                    char *p = next_exp;
                    while (*p) { if (*p == '\n' || *p == '\r') { *p = '\0'; break; } p++; }
                    debug_printf(2, "# Next expected mandatory [%d]: %s (from log line %d)\n", current_expected_idx, next_exp, expected_mandatories_line[current_expected_idx]);
                }
            } else {
                char exp_clean[MAX_COMMAND_LEN], got_clean[MAX_COMMAND_LEN];
                strncpy(exp_clean, expected_mandatories[current_expected_idx], MAX_COMMAND_LEN-1);
                exp_clean[MAX_COMMAND_LEN-1] = '\0';
                char *p = exp_clean;
                while (*p) { if (*p == '\n' || *p == '\r') { *p = '\0'; break; } p++; }
                strncpy(got_clean, clean_cmd, MAX_COMMAND_LEN-1);
                got_clean[MAX_COMMAND_LEN-1] = '\0';
                p = got_clean;
                while (*p) { if (*p == '\n' || *p == '\r') { *p = '\0'; break; } p++; }
                
                // Obtener número de línea del comando esperado
                int expected_line = expected_mandatories_line[current_expected_idx];
                
                debug_printf(0, "# ERROR: Mandatory command out of order (log line %d). Expected: %s, Got: %s\n", expected_line, exp_clean, got_clean);
                
                // Activar modo error forzado para que todos los comandos siguientes respondan con error
                forced_error_mode = 1;
                
                // Enviar respuesta errónea para forzar error en la FSM y llevarla a un estado conocido
                force_error();
                
                g_test_o3_state = TEST_O3_ERROR;
                return;
            }
        }
        
        // Para mandatorios también usar el sistema de ocurrencias
        int occurrence = get_command_occurrence(clean_cmd);
        
        // Debug: si ya terminó la supervisión y recibimos mandatorio
        if (supervision_done) {
            debug_printf(3, "# Mandatory command after supervision done: %s\n", clean_cmd);
        }
        
        int idx = find_command(&g_logData, clean_cmd, occurrence);
        
        // If that occurrence doesn't exist, use the last available
        if (idx < 0) {
            int tracker_idx = -1;
            for (int j = 0; j < command_track_size; j++) {
                if (strcmp(command_track[j].cmd, clean_cmd) == 0) {
                    tracker_idx = j;
                    break;
                }
            }
            
            if (tracker_idx >= 0 && command_track[tracker_idx].total_in_log > 0) {
                idx = find_command(&g_logData, clean_cmd, command_track[tracker_idx].total_in_log);
                debug_printf(0, "# WARNING: Mandatory command '%s' requested %d times but log only has %d. Using last response.\n", 
                       clean_cmd, occurrence, command_track[tracker_idx].total_in_log);
            }
        }
        
        int found = 0;
        if (idx >= 0) {
            rx_sim_push(g_logData.entries[idx].response);
            last_processed_log_line = g_logData.entries[idx].line_number;  // Actualizar última línea procesada
            debug_printf(3, "# Returning response #%d for mandatory command (line %d): %s\n", occurrence, g_logData.entries[idx].line_number, clean_cmd);
            found = 1;
        }
        if (!found) {
            debug_printf(0, "# ERROR: No response found in log for mandatory command: %s\n", clean_cmd);
        }
    }
    
    // Avanzar ticks según el tipo de comando recibido
    uint32_t ticks = get_ticks_for_command(clean_cmd);
    AdvanceTicks(ticks);
}

void sim_COM_O3_Send(uint8_t *Data) {}
void sim_COM_O3_SendConst(const char *Data) {}
void sim_COM_O3_PollRx(void) {}

uint8_t sim_COM_O3_GetChar(uint8_t *data) {
    static char prev = 0;
    if (rx_sim_tail == rx_sim_head) return 0;
    char c = rx_sim_buffer[rx_sim_tail];
    if (c == '\n' && prev != '\r') c = '\r';
    if (data) *data = c;
    prev = c;
    rx_sim_tail = (rx_sim_tail + 1) % RX_SIM_BUFFER_SIZE;
    return 1;
}

uint8_t sim_COM_O3_DataAvailable(void) {
    return (rx_sim_tail != rx_sim_head) ? 1 : 0;
}

int get_command_occurrence(const char *cmd) {
    for (int i = 0; i < command_track_size; ++i) {
        if (strcmp(command_track[i].cmd, cmd) == 0) {
            command_track[i].count++;
            return command_track[i].count;
        }
    }
    if (command_track_size < MAX_COMMAND_TRACK) {
        strncpy(command_track[command_track_size].cmd, cmd, MAX_COMMAND_LEN-1);
        command_track[command_track_size].cmd[MAX_COMMAND_LEN-1] = '\0';
        command_track[command_track_size].count = 1;
        command_track[command_track_size].total_in_log = 0; // Se contará en count_command_occurrences_in_log
        command_track_size++;
        return 1;
    }
    return 1;
}

static int is_mandatory(const char *cmd) {
    for (int i = 0; i < mandatories_count; ++i) {
        if (match_pattern(cmd, mandatories[i])) return 1;
    }
    return 0;
}

static void load_mandatories(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) return;
    char line[256];
    while (fgets(line, sizeof(line), f) && mandatories_count < MAX_MANDATORIES) {
        if (line[0] == '#' || line[0] == '\n' || line[0] == '\r') continue;
        char *p = line;
        while (*p) { if (*p == '\n' || *p == '\r') { *p = '\0'; break; } p++; }
        if (strlen(line) == 0) continue;
        strncpy(mandatories[mandatories_count], line, MAX_COMMAND_LEN-1);
        mandatories[mandatories_count][MAX_COMMAND_LEN-1] = '\0';
        mandatories_count++;
    }
    fclose(f);
}

// Función para contar cuántas veces aparece cada comando en el log
static void count_command_occurrences_in_log(void) {
    // Reiniciar contadores
    for (int i = 0; i < command_track_size; i++) {
        command_track[i].count = 0;
        command_track[i].total_in_log = 0;
    }
    command_track_size = 0;
    
    // Contar apariciones en el log
    for (int log_idx = 0; log_idx < g_logData.count; log_idx++) {
        const char *cmd = g_logData.entries[log_idx].command;
        
        // Buscar si ya tenemos este comando en el tracker
        int found = 0;
        for (int i = 0; i < command_track_size; i++) {
            if (strcmp(command_track[i].cmd, cmd) == 0) {
                command_track[i].total_in_log++;
                found = 1;
                break;
            }
        }
        
        // Si no existe, crear nuevo tracker
        if (!found && command_track_size < MAX_COMMAND_TRACK) {
            strncpy(command_track[command_track_size].cmd, cmd, MAX_COMMAND_LEN - 1);
            command_track[command_track_size].cmd[MAX_COMMAND_LEN - 1] = '\0';
            command_track[command_track_size].count = 0;
            command_track[command_track_size].total_in_log = 1;
            command_track_size++;
        }
    }
    
    // Debug: mostrar conteo
    // printf("# Command occurrences in log:\n");
    // for (int i = 0; i < command_track_size; i++) {
    //    printf("#   %s: %d times\n", command_track[i].cmd, command_track[i].total_in_log);
    //}
}

// Enviar una respuesta errónea para forzar error en la FSM y llevarla a un estado conocido
static void force_error(void) {
/*
    const char *error_response = "{@,*,00,00\r";
    rx_sim_push(error_response);
    debug_printf(3, "# Error response sent: {@,*,00,00\n");
  */  
    const char *error_response = "{@,ERCLR,00,5D\r";
    rx_sim_push(error_response);
    debug_printf(3, "# Error response sent: {@,ERCLR,00,5D\n");

}

// Determinar cuántos ticks avanzar según el comando recibido
static uint32_t get_ticks_for_command(const char *cmd) {
    // {O3SSTT y {O3SSTR -> 1000
    if (strncmp(cmd, "{O3SSTT", 7) == 0 || strncmp(cmd, "{O3SSTR", 7) == 0) {
        return 1000;
    }
    // {SG,0 -> 1505
    if (strncmp(cmd, "{SG,0", 5) == 0 || strncmp(cmd, "{*", 2) == 0) {
        return 1505;
    }
    // {SGA -> 42
    if (strncmp(cmd, "{SGA", 4) == 0) {
        return 42;
    }
    // Resto -> 25
    return 25;
}
