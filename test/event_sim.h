#ifndef TEST_EVENT_SIM_H
#define TEST_EVENT_SIM_H

// Tipos de evento simulables para test
typedef enum {
	TEST_EVENT_ENTER = 0,
	TEST_EVENT_CANCEL = 1,
	TEST_EVENT_GENERIC = 2
} test_event_type_t;

// Simula un evento: pone a 1 el campo correspondiente de GLB_FsmEvents
void simulate_event(test_event_type_t event_type);

// Permite programar un evento para que se ejecute tras un número de ticks
void schedule_test_event(test_event_type_t event_type, unsigned int tick_target);
// Permite programar un evento automático (inicio de test)
void schedule_auto_test_event(test_event_type_t event_type, unsigned int tick_target);
// Debe llamarse periódicamente para comprobar y disparar eventos programados
void process_scheduled_test_events(unsigned int current_ticks);

// Reinicia el estado de los eventos simulados
void event_sim_reset(void);

#endif
