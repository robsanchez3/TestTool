/* log_parser.c - Parser para ficheros .log de la FSM
 * Lee comandos y respuestas, soporta búsqueda y aparición
 * Soporta formato:
 *   {comando}\r\n
 *   {@respuesta}\r\n o {#error}\r\n
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "log_parser.h"
#include "debug_print.h"

// Carga el .log y parsea comandos y respuestas
int parse_log(const char *filename, LogData *logData) {
    FILE *f = fopen(filename, "r");
    if (!f) return -1;
    char line[512];
    int idx = 0;
    int line_num = 0;  // Contador de líneas del archivo
    logData->comment_count = 0;  // Inicializar contador de comentarios
    while (fgets(line, sizeof(line), f) && idx < MAX_ENTRIES) {
        line_num++;
        if (line[0] == '#') {
            debug_printf(1, "%s", line); // Mostrar comentarios en pantalla
            // Almacenar comentario
            if (logData->comment_count < MAX_COMMENTS) {
                strncpy(logData->comments[logData->comment_count], line, MAX_COMMENT_LEN-1);
                logData->comments[logData->comment_count][MAX_COMMENT_LEN-1] = '\0';
                // Eliminar salto de línea
                char *p = logData->comments[logData->comment_count];
                while (*p) {
                    if (*p == '\n' || *p == '\r') { *p = '\0'; break; }
                    p++;
                }
                logData->comment_count++;
            }
            continue;
        }
        if (line[0] == '{' && line[1] != '@' && line[1] != '#') {
            strncpy(logData->entries[idx].command, line, MAX_COMMAND_LEN-1);
            logData->entries[idx].command[MAX_COMMAND_LEN-1] = '\0';
            logData->entries[idx].line_number = line_num;
            // Leer siguiente línea como respuesta
            if (fgets(line, sizeof(line), f)) {
                line_num++;
                strncpy(logData->entries[idx].response, line, MAX_RESPONSE_LEN-1);
                logData->entries[idx].response[MAX_RESPONSE_LEN-1] = '\0';
            } else {
                logData->entries[idx].response[0] = '\0';
            }
            idx++;
        }
    }
    logData->count = idx;
    fclose(f);
    return 0;
}

// Busca la aparición n de un comando (con soporte de comodín '*')
int find_command(const LogData *logData, const char *pattern, int occurrence) {
    int found = 0;
    int last_idx = -1;
    for (int i = 0; i < logData->count; ++i) {
        if (match_pattern(logData->entries[i].command, pattern)) {
            found++;
            last_idx = i;
            if (found == occurrence) return i;
        }
    }
    // Si no hay suficientes ocurrencias, devuelve la última encontrada
    if (found > 0) return last_idx;
    return -1;
}

// Coincidencia con comodín '*' (solo soporta un '*')
int match_pattern(const char *str, const char *pattern) {
    // Limpiar saltos de línea y retorno de carro
    char clean_str[MAX_COMMAND_LEN];
    strncpy(clean_str, str, MAX_COMMAND_LEN-1);
    clean_str[MAX_COMMAND_LEN-1] = '\0';
    char *p = clean_str;
    while (*p) {
        if (*p == '\n' || *p == '\r') { *p = '\0'; break; }
        p++;
    }
    const char *star = strchr(pattern, '*');
    if (!star) return strcmp(clean_str, pattern) == 0;
    int prefix_len = star - pattern;
    if (strncmp(clean_str, pattern, prefix_len) != 0) return 0;
    // Si el '*' es el último carácter del patrón, acepta cualquier sufijo
    if (star[1] == '\0') return 1;
    // Si no, compara el sufijo después del '*'
    size_t str_len = strlen(clean_str);
    size_t suffix_len = strlen(star + 1);
    if (str_len < prefix_len + suffix_len) return 0;
    return strcmp(clean_str + str_len - suffix_len, star + 1) == 0;
}

// Ejemplo de uso
#ifdef TEST_LOG_PARSER
int main() {
    LogData logData;
    if (parse_log("../log/test.log", &logData) != 0) {
        debug_printf(0, "Error opening log\n");
        return 1;
    }
    int idx = find_command(&logData, "{CMD2*}", 2);
    if (idx >= 0) {
        debug_printf(1, "Response: %s\n", logData.entries[idx].response);
    }
    return 0;
}
#endif
