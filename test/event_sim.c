#include "event_sim.h"
#include <stdio.h>
#include <string.h>
#include "debug_print.h"
#include "sim_com_o3.h"
#include "C:\Roberto\O3\OztDUI_UsbFlash\Drivers\O3\Fsm_o3\fsm_o3_operation.h"

#define MAX_SCHEDULED_EVENTS 8

// Extern de la variable global de eventos
extern FSM_O3_EVENT_T GLB_FsmEvents;

// Esta función debe ser adaptada según los campos reales de FSM_O3_EVENT_T y los tipos de evento
// Implementación usando el enum local y actuando sobre GLB_FsmEvents
void simulate_event(test_event_type_t event_type) {
    switch (event_type) {
        case TEST_EVENT_ENTER:
            GLB_FsmEvents.Enter = 1;
            debug_printf(3, "# ENTER event simulated\n");
            break;
        case TEST_EVENT_CANCEL:
            GLB_FsmEvents.Cancel = 1;
            debug_printf(3, "# CANCEL event simulated\n");
            break;
        case TEST_EVENT_GENERIC:
            GLB_FsmEvents.Generic = 1;
            debug_printf(3, "# GENERIC event simulated\n");
            break;
        default:
            debug_printf(3, "# Unrecognized event type: %d\n", event_type);
            break;
    }
}

typedef struct {
    test_event_type_t event_type;
    unsigned int tick_target;
    int active;
    int is_auto;  // 1 si es evento automático, 0 si fue programado por usuario
} scheduled_event_t;

static scheduled_event_t scheduled_events[MAX_SCHEDULED_EVENTS];

void schedule_test_event(test_event_type_t event_type, unsigned int tick_target) {
    for (int i = 0; i < MAX_SCHEDULED_EVENTS; ++i) {
        if (!scheduled_events[i].active) {
            scheduled_events[i].event_type = event_type;
            scheduled_events[i].tick_target = tick_target;
            scheduled_events[i].active = 1;
            scheduled_events[i].is_auto = 0;  // Evento manual
            debug_printf(2, "# Event scheduled in slot[%d]: type=%d for tick=%u\n", i, event_type, tick_target);
            return;
        }
    }
    debug_printf(0, "# ERROR: No hay espacio para más eventos programados\n");
}

void schedule_auto_test_event(test_event_type_t event_type, unsigned int tick_target) {
    for (int i = 0; i < MAX_SCHEDULED_EVENTS; ++i) {
        if (!scheduled_events[i].active) {
            scheduled_events[i].event_type = event_type;
            scheduled_events[i].tick_target = tick_target;
            scheduled_events[i].active = 1;
            scheduled_events[i].is_auto = 1;  // Evento automático
            debug_printf(2, "# Auto event scheduled in slot[%d]: type=%d for tick=%u\n", i, event_type, tick_target);
            return;
        }
    }
    debug_printf(0, "# ERROR: No hay espacio para m\u00e1s eventos programados\n");
}

void process_scheduled_test_events(unsigned int current_ticks) {
    for (int i = 0; i < MAX_SCHEDULED_EVENTS; ++i) {
        if (scheduled_events[i].active && scheduled_events[i].tick_target <= current_ticks) {
            simulate_event(scheduled_events[i].event_type);
            int is_auto = scheduled_events[i].is_auto;
            scheduled_events[i].active = 0;
            int log_line = sim_com_o3_get_last_log_line();
            if (log_line > 0) {
                if (is_auto) {
                    debug_printf(1, "# Start event processed: type=%d at tick=%u\n", scheduled_events[i].event_type, current_ticks);
                } else {
                    debug_printf(1, "# Event %d processed: type=%d at tick=%u\n", i, scheduled_events[i].event_type, current_ticks);
                }
            } else {
                if(current_ticks > 1000){
                    if (is_auto) {
                        debug_printf(1, "# Start event processed: type=%d at tick=%u\n", scheduled_events[i].event_type, current_ticks);
                    } else {
                        debug_printf(1, "# Event %d processed: type=%d at tick=%u\n", i, scheduled_events[i].event_type, current_ticks);
                    }
                }
            }
        }
    }
}

void event_sim_reset(void) {
    debug_printf(2, "# Resetting event system - clearing all %d event slots\n", MAX_SCHEDULED_EVENTS);
    
    // Limpiar eventos de la FSM
    GLB_FsmEvents.Enter = 0;
    GLB_FsmEvents.Cancel = 0;
    GLB_FsmEvents.Generic = 0;
    debug_printf(2, "# GLB_FsmEvents cleared\n");
    
    // Limpiar lista de eventos programados
    for (int i = 0; i < MAX_SCHEDULED_EVENTS; ++i) {
        if (scheduled_events[i].active) {
            debug_printf(2, "#   Slot[%d] was active: type=%d, tick=%u, is_auto=%d - CLEARING\n", 
                        i, scheduled_events[i].event_type, scheduled_events[i].tick_target, scheduled_events[i].is_auto);
        }
        scheduled_events[i].active = 0;
        scheduled_events[i].event_type = 0;
        scheduled_events[i].tick_target = 0;
        scheduled_events[i].is_auto = 0;
    }
    debug_printf(2, "# Event system reset complete\n");
}
