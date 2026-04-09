
#include "Ticks.h"

static uint32 g_ticks_counter = 0;

void AdvanceTicks(uint32 tikcs){
    g_ticks_counter += tikcs;
    while(tikcs--){
        fsm_o3_timeHandler();
    }
}

uint32 GetTicks(void) {
    return g_ticks_counter;
}

void ResetTicks(void) {
    g_ticks_counter = 0;
}