#ifndef TEST_LOADER_H
#define TEST_LOADER_H

#include "test_registry.h"

/**
 * Carga tests desde un archivo CSV
 * Formato: test_id,test_name,cfg_path,log_path,event1:tick1,event2:tick2,...
 * 
 * @param filename Ruta al archivo CSV
 * @return Número de tests cargados, o -1 en caso de error
 */
int load_tests_from_file(const char* filename);

/**
 * Limpia el registry de tests (útil para recargar)
 */
void clear_test_registry(void);

/**
 * Imprime el contenido del registry para debug
 */
void print_test_registry(void);

#endif // TEST_LOADER_H
