#include "Typedef.h"
#include "Ticks.h"

void dep_o3_delay_ms(uint32 ms){
    AdvanceTicks(ms);
}