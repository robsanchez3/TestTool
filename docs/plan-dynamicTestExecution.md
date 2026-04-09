# Plan: Sistema de Gestión Dinámica de Tests

## TL;DR
Implementar un sistema declarativo de tests con ejecución configurable mediante archivo externo. Los tests se cargan desde un archivo de configuración y pueden ejecutarse en orden secuencial, inverso, aleatorio, o permutaciones controladas. El sistema coexiste con las llamadas directas a `do_test()` para mantener compatibilidad.

## Steps

### 1. Crear estructura de datos para TestDescriptor
**Archivo**: `test/test_registry.h`

- Struct `TestDescriptor` con:
  - `int id` - identificador único del test
  - `char name[128]` - nombre descriptivo
  - `char cfg_file[256]` - ruta al archivo .cfg
  - `char log_file[256]` - ruta al archivo .log
  - `TestEvent events[MAX_EVENTS_PER_TEST]` - array de eventos (ej: 16 eventos max)
  - `int event_count` - número de eventos programados

- Struct `TestEvent` con:
  - `test_event_type_t type` - tipo de evento (ENTER/CANCEL/GENERIC)
  - `long tick` - tick en el que ejecutar el evento

- Enum `ExecutionMode` con valores:
  - `SEQUENTIAL` - orden secuencial 0→N-1
  - `REVERSE` - orden inverso N-1→0
  - `RANDOM` - orden aleatorio
  - `PERMUTATIONS` - todas las permutaciones posibles
  - `RANDOM_SUBSET` - subconjunto aleatorio

- Struct `ExecutionConfig` con:
  - `ExecutionMode mode` - modo de ejecución
  - `int limit` - límite de iteraciones/permutaciones
  - `bool stop_on_error` - parar al primer error (true) o continuar (false)
  - `bool log_to_file` - escribir resultados a archivo
  - `char log_file[256]` - ruta del archivo de log (ej: "test_results.log")

- Array global `TestDescriptor g_test_registry[MAX_TESTS]` (ej: 256 tests max)
- Contador `int g_test_registry_count`

### 2. Implementar parser de tests desde archivo
**Archivo**: `test/test_loader.c` + `test/test_loader.h`

- Función `int load_tests_from_file(const char* filename)` para leer archivo de configuración
- Formato CSV con columnas:
  ```
  test_id,test_name,cfg_path,log_path,event1:tick1,event2:tick2,...
  ```
- Ejemplo línea:
  ```
  T001,Quick Init,log/config/continuo.cfg,log/Quick_init_00.log,
  T002,Manual Syringe,log/config/manual_syringe_20.cfg,log/ManualSyringe100_20_gm0.log,ENTER:15000,GENERIC:25000,CANCEL:30000
  ```
- Parsear eventos separados por comas, formato `EVENT_TYPE:TICK`
- Validar existencia de archivos cfg/log
- Popular `g_test_registry[]` con tests cargados
- Retornar número de tests cargados o -1 en error

### 3. Crear ejecutor de tests con modos
**Archivo**: `test/test_executor.c` + `test/test_executor.h`

- Función `void execute_tests(ExecutionConfig* config)` como punto de entrada principal
  - Acepta `ExecutionConfig` con todas las opciones de ejecución
  - Abre archivo de log si `config->log_to_file` es true
  - Escribe header con timestamp, modo, configuración
  
- Función `int execute_test_by_index(int index)` que:
  - Obtiene `TestDescriptor` del registry
  - Transforma eventos a varargs
  - Llama a `do_test()` con parámetros del descriptor
  - Retorna 0=éxito, 1=fallo
  - Escribe resultado a pantalla y/o archivo según configuración
  
- `int execute_sequential(ExecutionConfig* config)` - itera índices 0→N-1
  - Si `stop_on_error` y test falla, retornar inmediatamente
  - Si no, continuar hasta el final
  - Retornar número total de tests fallidos
  
- `int execute_reverse(ExecutionConfig* config)` - itera índices N-1→0 con misma lógica stop-on-error
- `int execute_random(ExecutionConfig* config)` - genera orden aleatorio con shuffle y ejecuta hasta limit iteraciones
  - Cada iteración puede parar temprano si stop_on_error y hay fallo
  
- `int execute_permutations(ExecutionConfig* config)` - genera permutaciones de índices
  - Usar algoritmo Heap o Johnson-Trotter para generar permutaciones eficientemente
  - Safety: calcular N!, advertir si > max_count, ejecutar solo max_count primeras
  - Cada permutación puede parar temprano si stop_on_error

### 4. Adaptar do_test() para compatibilidad
**Archivo**: `test/test.c`

- Mantener firma actual de `do_test(const char*, const char*, ...)` sin cambios
- Crear nueva función `void execute_test_descriptor(TestDescriptor* desc)`
- Extraer lógica de ejecución común a función interna `internal_do_test()`
- `execute_test_by_index()` llama a `execute_test_descriptor()`
- Ambas APIs usan mismos contadores globales (g_test_count, g_test_passed, g_test_failed)
- Sin cambios en la API pública

### 5. Integrar en main.c
**Archivo**: `main.c`

- Agregar includes:
  ```c
  #include "test/test_registry.h"
  #include "test/test_executor.h"
  ```

- Sección configurable con defines:
  ```c
  #define USE_TEST_FILE 1
  #define EXECUTION_MODE SEQUENTIAL  // o REVERSE, RANDOM, PERMUTATIONS
  #define EXECUTION_LIMIT 100        // límite de iteraciones/permutaciones
  ```

- Lógica en main():
  ```c
  #if USE_TEST_FILE
      if (load_tests_from_file("tests.csv") > 0) {
          ExecutionConfig config = {
              .mode = EXECUTION_MODE,
              .limit = EXECUTION_LIMIT,
              .stop_on_error = STOP_ON_ERROR,
              .log_to_file = LOG_TO_FILE,
              .log_file = "test_results.log"
          };
          execute_tests(&config);
      }
  #else
      // Llamadas directas actuales a do_test()
      do_test(...);
      do_test(...);
  #endif
  ```

- Nuevos defines de configuración:
  ```c
  #define STOP_ON_ERROR 0        // 0=continuar, 1=parar al primer error
  #define LOG_TO_FILE 1          // 0=solo pantalla, 1=pantalla + archivo
  ```

- Crear archivo ejemplo `tests.csv` en root del proyecto con tests actuales migrados

### 6. Agregar utilidades y validación
**Archivo**: `test/test_utils.c` + `test/test_utils.h`

- `int factorial(int n)` - calcular N! 
- `void factorial_warning(int n, int limit)` - advertir si N! > limit
- `void shuffle_array(int* arr, int size)` - algoritmo Fisher-Yates para orden aleatorio
- `bool validate_test_descriptor(TestDescriptor* desc)` - verificar archivos existen
- `void print_test_registry()` - para debug, listar tests cargados con formato
- `void estimate_execution_time(ExecutionMode mode, int count)` - calcular duración estimada basada en tests históricos

### 7. Implementar sistema de logging de resultados
**Archivo**: `test/test_logger.c` + `test/test_logger.h`

- `void test_logger_init(const char* log_file)` - inicializar logger, abrir archivo
- `void test_logger_close()` - cerrar archivo de log
- `void test_logger_write_header(ExecutionConfig* config)` - escribir header con:
  - Timestamp de inicio
  - Modo de ejecución
  - Número de tests en registry
  - Configuración (stop_on_error, limit, etc)
  
- `void test_logger_write_test_start(int test_num, TestDescriptor* desc)` - log inicio de test:
  - Número de test
  - Nombre del test
  - Archivos cfg/log
  - Eventos programados
  
- `void test_logger_write_test_result(int test_num, bool passed, const char* error_msg)` - log resultado:
  - Número de test
  - Resultado PASS/FAIL
  - Tiempo de ejecución
  - Mensaje de error si aplica
  - Número de ticks ejecutados
  
- `void test_logger_write_summary(int total, int passed, int failed, int skipped)` - log resumen final:
  - Total de tests ejecutados
  - Tests passed/failed/skipped
  - Timestamp de fin
  - Duración total
  - Tasa de éxito
  
- `void test_logger_write_stop_on_error(int test_num)` - log cuando se para por error

- Todas las funciones escriben tanto a `stdout` (pantalla) como al archivo si está habilitado
- Formato del log:
  ```
  [TIMESTAMP] [LEVEL] Mensaje
  Ejemplo: [2026-02-13 14:35:21] [INFO] Test execution started
  ```

## Verification

- [ ] Compilar sin errores con `build.bat`
- [ ] Ejecutar con `USE_TEST_FILE 0` - debe funcionar igual que antes con tests en main.c
- [ ] Ejecutar con `USE_TEST_FILE 1` y mode SEQUENTIAL - debe ejecutar todos los tests del CSV en orden
- [ ] Verificar mode REVERSE ejecuta tests en orden inverso (último→primero)
- [ ] Verificar mode RANDOM con limit=10 ejecuta 10 iteraciones con orden aleatorio diferente
- [ ] Verificar mode PERMUTATIONS con 3 tests genera 6 ejecuciones (3! = 6)
- [ ] Verificar límite de seguridad: 10 tests con PERMUTATIONS max_count=50 ejecuta solo 50 de 3,628,800 posibles
- [ ] Verificar que ambos sistemas (viejo y nuevo) comparten contadores de tests passed/failed
- [ ] Verificar `print_test_summary()` funciona correctamente en ambos modos
- [ ] **Verificar STOP_ON_ERROR=1**: con un test que falla temprano, verificar que la ejecución se detiene
- [ ] **Verificar STOP_ON_ERROR=0**: con un test que falla, verificar que continúa ejecutando los siguientes
- [ ] **Verificar LOG_TO_FILE=1**: verificar que se crea archivo `test_results.log` con contenido correcto
- [ ] **Verificar LOG_TO_FILE=0**: verificar que solo aparece output en pantalla, sin archivo
- [ ] Verificar formato del log: timestamps, niveles, información completa de cada test
- [ ] Verificar que el log incluye resumen final con estadísticas
- [ ] Verificar que se logea correctamente cuando se para por error
- [ ] Comparar resultados en pantalla vs archivo - deben ser idénticos

## Decisions

### Archivo CSV vs JSON
**Elegido**: CSV
**Razón**: Simplicidad de parsing en C sin dependencias externas. JSON requeriría librería externa (cJSON, parson) agregando complejidad. CSV es suficiente para la estructura simple de tests.

### Límite de permutaciones
**Obligatorio**: Sí, default max_count=1000 permutaciones
**Razón**: Evitar explosión combinatoria. Con 10 tests hay 3,628,800 permutaciones. El límite protege contra ejecuciones accidentales de días/semanas.

### Compatibilidad híbrida
**Estrategia**: Ambos sistemas coexisten
**Razón**: Permite migración gradual sin romper tests existentes. El código viejo sigue funcionando mientras se migra al nuevo sistema. Reduce riesgo.

### No caching de resultados
**Estado**: Sin implementar por ahora
**Razón**: Por simplicidad inicial. Los tests son relativamente rápidos. Optimización futura: detectar y skip sets de tests ya ejecutados con mismo resultado.

### Ejecución secuencial (no paralela)
**Limitación**: Sin paralelización
**Razón**: La FSM tiene estado global (`GLB_fsm_o3`). Paralelizar requeriría refactoring mayor para aislar estado por test. Se deja como mejora futura.

### Formato de eventos en CSV
**Formato**: `EVENT_TYPE:TICK`
**Ejemplos**: 
- `ENTER:15000` - evento ENTER en tick 15000
- `CANCEL:30000,GENERIC:25000` - múltiples eventos separados por coma
**Mapeo**: Strings "ENTER"/"CANCEL"/"GENERIC" a `test_event_type_t` enum

### Stop on error vs Continue
**Comportamiento**: Configurable vía `ExecutionConfig.stop_on_error`
- `stop_on_error = true`: Al primer test fallido, loguear y retornar inmediatamente. No ejecutar tests restantes.
- `stop_on_error = false`: Ejecutar todos los tests planificados independientemente de fallos.
**Uso típico**: 
- `true` para debugging rápido (encontrar primer fallo)
- `false` para coverage completo (encontrar todos los fallos)

### Sistema de logging
**Dual output**: Todas las funciones de logging escriben simultáneamente a:
1. `stdout` (pantalla) - siempre
2. Archivo de log - solo si `log_to_file = true`

**Ventajas**:
- Monitoreo en tiempo real en pantalla
- Registro persistente para análisis posterior
- Fácil de parsear para herramientas externas

### Validación de archivos
**Implementación**: Verificar existencia al cargar, no al ejecutar
**Razón**: Detect early, fail early. Mejor fallar al inicio del programa que a mitad de una suite de tests.

## Future Enhancements

1. **Test filtering**: Ejecutar subconjunto de tests por pattern matching (ej: "syringe*")
2. **Test groups/tags**: Categorizar tests para ejecución selectiva
3. **Parameterized tests**: Templates de tests con variaciones de parámetros
4. **Test dependencies**: Expresar que test B requiere test A exitoso
5. **Parallel execution**: Refactorizar FSM para permitir ejecución paralela
6. **Result caching**: No re-ejecutar combinaciones ya probadas
7. **Coverage tracking**: Reportar qué comandos del log fueron ejercitados
8. **Time budget**: Parar ejecución después de N minutos
9. **Seed control**: Reproducir secuencias aleatorias con seed específico
10. **JSON/XML output**: Exportar resultados en formatos estándar (JUnit XML, JSON)
11. **Log rotation**: Crear nuevo archivo de log cada día o cada N tests
12. **Log levels**: Configurar verbosidad (ERROR, WARN, INFO, DEBUG)
13. **Email notifications**: Enviar email con resumen al completar suite
14. **Dashboard web**: Visualizar resultados en navegador en tiempo real
15. **Bisect mode**: Búsqueda binaria para encontrar qué test introduce un fallo
