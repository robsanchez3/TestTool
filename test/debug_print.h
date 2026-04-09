#ifndef DEBUG_PRINT_H
#define DEBUG_PRINT_H

#include <stdio.h>
#include <stdarg.h>

// Niveles de debug:
// 0 = Siempre visible (mensajes críticos/errores)
// 1 = Información general
// 2 = Información detallada
// 3 = Información de debug completa
// 4+ = Información muy detallada/trace

// Nivel de debug global (modificable en tiempo de ejecución)
extern int g_debug_level;

// Función para establecer el nivel de debug
void set_debug_level(int level);

// Función para obtener el nivel de debug actual
int get_debug_level(void);

// Wrapper para printf con nivel de debug
// Si level <= g_debug_level, el mensaje se imprime
static inline void debug_printf(int level, const char *format, ...) {
    if (level <= g_debug_level) {
        va_list args;
        va_start(args, format);
        vprintf(format, args);
        va_end(args);
    }
}

// Macros de conveniencia para diferentes niveles
#define DEBUG_ALWAYS(...)   debug_printf(0, __VA_ARGS__)  // Siempre visible
#define DEBUG_INFO(...)     debug_printf(1, __VA_ARGS__)  // Información general
#define DEBUG_DETAIL(...)   debug_printf(2, __VA_ARGS__)  // Detallado
#define DEBUG_VERBOSE(...)  debug_printf(3, __VA_ARGS__)  // Muy detallado
#define DEBUG_TRACE(...)    debug_printf(4, __VA_ARGS__)  // Trace completo

#endif // DEBUG_PRINT_H
