#include "Typedef.h"
#include "Ticks.h"

void Delay_o3_ms(uint32 ms){
    AdvanceTicks(ms);
}