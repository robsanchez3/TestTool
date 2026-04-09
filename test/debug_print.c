#include "debug_print.h"

// Nivel de debug global - inicializado a 99 para ver todos los mensajes
int g_debug_level = 99;

void set_debug_level(int level) {
    g_debug_level = level;
    printf("# Debug level set to: %d\n", level);
}

int get_debug_level(void) {
    return g_debug_level;
}
