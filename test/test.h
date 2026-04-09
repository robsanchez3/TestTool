#define END_TEST -1
#ifndef TEST_H
#define TEST_H

#include "event_sim.h"
#include "test_registry.h"
#include <stdarg.h>

void no_test(const char *file1, const char *file2, ...);
void do_test(const char *file1, const char *file2, ...);
void execute_test_descriptor(const TestDescriptor* desc);
void set_internal_fsm_debug(int level);
void print_test_summary(void);
void reset_test_counters(void);
void set_fsm_genration_mode(int mode);
void reset_O3_fsm_state(void);

// Getter functions for test counters
int get_test_count(void);
int get_test_passed_count(void);
int get_test_failed_count(void);

// Warning registration
void add_test_warning(const char* message);

#endif
