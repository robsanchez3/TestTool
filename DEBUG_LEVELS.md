# Sistema de Niveles de Debug

## Descripción

El sistema de debug utiliza niveles para controlar qué mensajes se muestran durante la ejecución.

## Niveles de Debug

- **Nivel 0 (ALWAYS)**: Mensajes críticos y errores que siempre se muestran
- **Nivel 1 (INFO)**: Información general del flujo del programa
- **Nivel 2 (DETAIL)**: Información detallada y advertencias
- **Nivel 3 (VERBOSE)**: Mensajes de debug detallados
- **Nivel 4+ (TRACE)**: Información de traza muy detallada

## Configuración

El nivel de debug se configura en `main.c` usando:

```c
set_debug_level(nivel);
```

### Ejemplos:

```c
set_debug_level(0);   // Solo errores críticos
set_debug_level(1);   // Errores + información general
set_debug_level(2);   // Errores + info + advertencias
set_debug_level(99);  // Ver todos los mensajes (valor por defecto)
```

## Uso en el Código

### Método 1: Función debug_printf()

```c
debug_printf(nivel, "Formato %d\n", valor);
```

### Método 2: Macros de conveniencia

```c
DEBUG_ALWAYS("Error crítico\n");      // Nivel 0
DEBUG_INFO("Cargando archivo\n");     // Nivel 1
DEBUG_DETAIL("Advertencia\n");        // Nivel 2
DEBUG_VERBOSE("Debug detallado\n");   // Nivel 3
DEBUG_TRACE("Traza completa\n");      // Nivel 4
```

## Comportamiento

Un mensaje se muestra si: **nivel_del_mensaje <= nivel_configurado**

Ejemplos:
- `debug_printf(0, ...)` → Se ve siempre (cualquier nivel configurado)
- `debug_printf(1, ...)` → Se ve si nivel >= 1
- `debug_printf(3, ...)` → Se ve solo si nivel >= 3

## Distribución Actual de Niveles

### Nivel 0 (ALWAYS) - Errores Críticos
- Error al cargar log
- No se encontró respuesta para comando
- Comandos mandatorios fuera de orden
- Más comandos mandatorios de los esperados

### Nivel 1 (INFO) - Información General
- Log cargado correctamente
- Inicio de supervisión de mandatorios
- Fin de supervisión de mandatorios
- Archivos de configuración cargados

### Nivel 2 (DETAIL) - Advertencias
- Comando solicitado más veces de las disponibles
- No se programaron eventos adicionales

### Nivel 3 (VERBOSE) - Debug Detallado
- Respuestas devueltas para comandos mandatorios
- Detalles del procesamiento

## Ejemplo de Uso

```c
// En main.c
int main() {
    set_debug_level(1);  // Solo ver info general y errores
    
    do_test(...);
    
    return 0;
}
```

Para desarrollo normal, usar `set_debug_level(99)` para ver todo.
Para producción o tests limpios, usar `set_debug_level(0)` o `set_debug_level(1)`.
