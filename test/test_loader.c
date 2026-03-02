/* test_loader.c - Carga tests desde archivo CSV */
#include "test_loader.h"
#include "debug_print.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

// Registry global de tests
TestDescriptor g_test_registry[MAX_TESTS];
int g_test_registry_count = 0;

// Detecta el delimitador del CSV (coma o punto y coma)
static char detect_csv_delimiter(const char* line) {
    int comma_count = 0;
    int semicolon_count = 0;
    
    for (const char* p = line; *p; p++) {
        if (*p == ',') comma_count++;
        else if (*p == ';') semicolon_count++;
    }
    
    // Si hay más punto y comas que comas, usar punto y coma
    if (semicolon_count > comma_count) {
        debug_printf(2, "# CSV delimiter detected: semicolon (;)\n");
        return ';';
    }
    
    debug_printf(2, "# CSV delimiter detected: comma (,)\n");
    return ',';
}

// Elimina espacios al inicio y final de un string
static char* trim_whitespace(char* str) {
    if (!str) return str;
    
    // Eliminar espacios al inicio
    while (*str == ' ' || *str == '\t' || *str == '\r' || *str == '\n') {
        str++;
    }
    
    // Si la cadena está vacía
    if (*str == '\0') return str;
    
    // Eliminar espacios al final
    char* end = str + strlen(str) - 1;
    while (end > str && (*end == ' ' || *end == '\t' || *end == '\r' || *end == '\n')) {
        *end = '\0';
        end--;
    }
    
    return str;
}

// Convierte string de evento a enum
static test_event_type_t parse_event_type(const char* str) {
    if (strcmp(str, "ENTER") == 0) return TEST_EVENT_ENTER;
    if (strcmp(str, "CANCEL") == 0) return TEST_EVENT_CANCEL;
    if (strcmp(str, "GENERIC") == 0) return TEST_EVENT_GENERIC;
    return TEST_EVENT_ENTER; // Default
}

// Valida que los archivos del test existan
static bool validate_test_files(const char* cfg_file, const char* log_file) {
    FILE* f = fopen(cfg_file, "r");
    if (!f) {
        debug_printf(0, "# ERROR: Config file not found: %s\n", cfg_file);
        return false;
    }
    fclose(f);
    
    f = fopen(log_file, "r");
    if (!f) {
        debug_printf(0, "# ERROR: Log file not found: %s\n", log_file);
        return false;
    }
    fclose(f);
    
    return true;
}

// Parsea eventos de formato "EVENT:TICK,EVENT:TICK,..." o "EVENT:TICK;EVENT:TICK;..."
static int parse_events(const char* events_str, TestEvent* events, int max_events, char delimiter) {
    if (!events_str || strlen(events_str) == 0) {
        return 0; // Sin eventos
    }
    
    char buffer[1024];
    strncpy(buffer, events_str, sizeof(buffer) - 1);
    buffer[sizeof(buffer) - 1] = '\0';
    
    // Hacer trim del buffer completo primero
    char* trimmed = trim_whitespace(buffer);
    if (strlen(trimmed) == 0) {
        return 0; // Solo espacios
    }
    
    char delim_str[2] = {delimiter, '\0'};
    int count = 0;
    char* token = strtok(trimmed, delim_str);
    
    while (token && count < max_events) {
        // Hacer trim del token
        token = trim_whitespace(token);
        
        // Si está vacío después del trim, skip
        if (strlen(token) == 0) {
            token = strtok(NULL, delim_str);
            continue;
        }
        
        // Buscar el separador ':'
        char* colon = strchr(token, ':');
        if (!colon) {
            debug_printf(0, "# WARNING: Invalid event format (missing ':'): %s\n", token);
            token = strtok(NULL, delim_str);
            continue;
        }
        
        *colon = '\0';
        char* event_type_str = trim_whitespace(token);
        char* tick_str = trim_whitespace(colon + 1);
        
        events[count].type = parse_event_type(event_type_str);
        events[count].tick = (unsigned int)atol(tick_str);
        
        debug_printf(3, "# Parsed event: %s at tick %u\n", event_type_str, events[count].tick);
        
        count++;
        token = strtok(NULL, delim_str);
    }
    
    return count;
}

// Parsea una línea del CSV
static bool parse_csv_line(char* line, TestDescriptor* desc, char delimiter) {
    // Ignorar líneas vacías y comentarios
    if (!line || line[0] == '\0' || line[0] == '#' || line[0] == '\n' || line[0] == '\r') {
        return false;
    }
    
    // Formato: test_id,test_name,cfg_path,log_path[,events]
    // Los eventos son opcionales
    char* token;
    char* saveptr = NULL;
    char delim_str[2] = {delimiter, '\0'};
    
    // ID
    token = strtok_r(line, delim_str, &saveptr);
    if (!token) return false;
    token = trim_whitespace(token);
    desc->id = atoi(token);
    
    // Name
    token = strtok_r(NULL, delim_str, &saveptr);
    if (!token) return false;
    token = trim_whitespace(token);
    strncpy(desc->name, token, sizeof(desc->name) - 1);
    desc->name[sizeof(desc->name) - 1] = '\0';
    
    // CFG file
    token = strtok_r(NULL, delim_str, &saveptr);
    if (!token) return false;
    token = trim_whitespace(token);
    strncpy(desc->cfg_file, token, sizeof(desc->cfg_file) - 1);
    desc->cfg_file[sizeof(desc->cfg_file) - 1] = '\0';
    
    // Log file
    token = strtok_r(NULL, delim_str, &saveptr);
    if (!token) return false;
    token = trim_whitespace(token);
    strncpy(desc->log_file, token, sizeof(desc->log_file) - 1);
    desc->log_file[sizeof(desc->log_file) - 1] = '\0';
    
    // Events (resto de la línea - opcional)
    token = strtok_r(NULL, "\n\r", &saveptr);
    if (token) {
        desc->event_count = parse_events(token, desc->events, MAX_EVENTS_PER_TEST, delimiter);
    } else {
        desc->event_count = 0;
    }
    
    return true;
}

int load_tests_from_file(const char* filename) {
    FILE* f = fopen(filename, "r");
    if (!f) {
        debug_printf(0, "# ERROR: Cannot open test file: %s\n", filename);
        return -1;
    }
    
    debug_printf(1, "# Loading tests from: %s\n", filename);
    
    // Detectar delimitador en la primera línea válida
    char delimiter = ',';
    char first_line[2048];
    long start_pos = ftell(f);
    
    while (fgets(first_line, sizeof(first_line), f)) {
        // Saltar líneas vacías y comentarios
        char* trimmed = trim_whitespace(first_line);
        if (trimmed[0] != '\0' && trimmed[0] != '#') {
            delimiter = detect_csv_delimiter(first_line);
            break;
        }
        start_pos = ftell(f);
    }
    
    // Volver al inicio del archivo
    fseek(f, 0, SEEK_SET);
    
    g_test_registry_count = 0;
    char line[2048];
    int line_num = 0;
    int loaded = 0;
    
    while (fgets(line, sizeof(line), f) && g_test_registry_count < MAX_TESTS) {
        line_num++;

        TestDescriptor desc;
        memset(&desc, 0, sizeof(desc));

        if (parse_csv_line(line, &desc, delimiter)) {
            // Validar archivos
            FILE* f1 = fopen(desc.cfg_file, "r");
            if (!f1) {
                debug_printf(0, "# ERROR: Test %d (%s) - config file not found: %s (line %d). Stopping test process.\n", desc.id, desc.name, desc.cfg_file, line_num);
                fclose(f);
                return -2;
            }
            fclose(f1);
            FILE* f2 = fopen(desc.log_file, "r");
            if (!f2) {
                debug_printf(0, "# ERROR: Test %d (%s) - log file not found: %s (line %d). Stopping test process.\n", desc.id, desc.name, desc.log_file, line_num);
                fclose(f);
                return -2;
            }
            fclose(f2);

            // Agregar al registry
            g_test_registry[g_test_registry_count] = desc;
            g_test_registry_count++;
            loaded++;

            debug_printf(2, "# Loaded test %d: %s (%d events)\n", 
                       desc.id, desc.name, desc.event_count);
        }
    }
    
    fclose(f);
    
    debug_printf(1, "# Loaded %d tests from %s\n", loaded, filename);
    
    if (loaded == 0) {
        debug_printf(0, "# WARNING: No valid tests found in file\n");
        return 0;
    }
    
    return loaded;
}

void clear_test_registry(void) {
    memset(g_test_registry, 0, sizeof(g_test_registry));
    g_test_registry_count = 0;
    debug_printf(2, "# Test registry cleared\n");
}

void print_test_registry(void) {
    printf("\n========== TEST REGISTRY ==========\n");
    printf("Total tests loaded: %d\n\n", g_test_registry_count);
    
    for (int i = 0; i < g_test_registry_count; i++) {
        TestDescriptor* test = &g_test_registry[i];
        printf("[%2d] ID=%d Name: %s\n", i, test->id, test->name);
        printf("     CFG:  %s\n", test->cfg_file);
        printf("     LOG:  %s\n", test->log_file);
        
        if (test->event_count > 0) {
            printf("     Events (%d):\n", test->event_count);
            for (int j = 0; j < test->event_count; j++) {
                const char* event_name = "UNKNOWN";
                switch (test->events[j].type) {
                    case TEST_EVENT_ENTER: event_name = "ENTER"; break;
                    case TEST_EVENT_CANCEL: event_name = "CANCEL"; break;
                    case TEST_EVENT_GENERIC: event_name = "GENERIC"; break;
                }
                printf("       [%d] %s at tick %u\n", j, event_name, test->events[j].tick);
            }
        } else {
            printf("     Events: None\n");
        }
        printf("\n");
    }
    printf("===================================\n\n");
}
