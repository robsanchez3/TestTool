/* test_log_parser.c - Prueba del parser con Test_00.log real */
#include "log_parser.h"

int main() {
    LogData logData;
    if (parse_log("log/Test_00.log", &logData) != 0) {
        printf("Error opening log\n");
        return 1;
    }
    printf("Total commands found: %d\n", logData.count);
    // Prueba: buscar la segunda aparición de {SG,0,5F
    int idx = find_command(&logData, "{SG,0,5F", 2);
    if (idx >= 0) {
        printf("Command: %sResponse: %s\n", logData.entries[idx].command, logData.entries[idx].response);
    } else {
        printf("Second occurrence of {SG,0,5F not found\n");
    }
    // Prueba con comodín: buscar la primera aparición de {AFS,0,*,03
    idx = find_command(&logData, "{AFS,0,*,03", 1);
    if (idx >= 0) {
        printf("Command: %sResponse: %s\n", logData.entries[idx].command, logData.entries[idx].response);
    } else {
        printf("{AFS,0,*,03 not found\n");
    }
    // Prueba con comodín: buscar la primera aparición de {RST,02
    idx = find_command(&logData, "{RST,02", 1);
    if (idx >= 0) {
        printf("Command: %sResponse: %s\n", logData.entries[idx].command, logData.entries[idx].response);
    } else {
        printf("{RST,02 not found\n");
    }
    // Prueba: comodín al final
    idx = find_command(&logData, "{O3S*", 1);
    if (idx >= 0) {
        printf("Command (wildcard at end): %sResponse: %s\n", logData.entries[idx].command, logData.entries[idx].response);
    } else {
        printf("{O3S* with wildcard at end not found\n");
    }
    return 0;
}
