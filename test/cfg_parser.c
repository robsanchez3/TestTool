#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include "debug_print.h"
#include "C:\Roberto\O3\OztDUI_UsbFlash\Drivers\O3\Fsm_o3\fsm_o3.h"
#include "C:\Roberto\O3\OztDUI_UsbFlash\Drivers\O3\Fsm_o3\fsm_o3_operation.h"

extern FSM_O3_OPERATION_T GLB_fsm_o3;

void parse_cfg_and_update_fsm(const char *filename) {
    FILE *f = fopen(filename, "r");
    if (!f) {
        debug_printf(0, "# ERROR: Could not open configuration file: %s\n", filename);
        return;
    }
    char line[256];
    while (fgets(line, sizeof(line), f)) {
        if (strstr(line, "/*CheatSheet*/")) break;
        if (line[0] == '#') {
            debug_printf(3, "%s", line);
            continue;
        }
        char *p = line;
        while (isspace((unsigned char)*p)) p++;
        if (*p == 0 || *p == '\n' || *p == '\r') continue;
        char key[64], value[64];
        if (sscanf(line, " %63[^= ]%*[ ]=%*[ ]%63s", key, value) == 2) {
            int val = atoi(value);
            if (strcmp(key, "MODE") == 0) {
                GLB_fsm_o3.Option = val;
                debug_printf(3, "# GLB_fsm_o3.Option = %d\n", val);
            } else if (strcmp(key, "CONCENTRATION") == 0) {
                GLB_fsm_o3.ConfiguredO3Concentration = val;
                debug_printf(3, "# GLB_fsm_o3.ConfiguredO3Concentration = %d\n", val);
            } else if (strcmp(key, "FLOW") == 0) {
                GLB_fsm_o3.ConfiguredFlow = val;
                debug_printf(3, "# GLB_fsm_o3.ConfiguredFlow = %d\n", val);
            } else if (strcmp(key, "TIME") == 0) {
                GLB_fsm_o3.ConfiguredTime = val;
                debug_printf(3, "# GLB_fsm_o3.ConfiguredTime = %d\n", val);
            } else if (strcmp(key, "VOLUME") == 0) {
                GLB_fsm_o3.ConfiguredVolume = val;
                debug_printf(3, "# GLB_fsm_o3.ConfiguredVolume = %d\n", val);
            } else if (strcmp(key, "DOSE") == 0) {
                GLB_fsm_o3.ConfiguredDose = val;
                debug_printf(3, "# GLB_fsm_o3.ConfiguredDose = %d\n", val);
            } else if (strcmp(key, "PRESSURE") == 0) {
                GLB_fsm_o3.ConfiguredPressure = val;
                debug_printf(3, "# GLB_fsm_o3.ConfiguredPressure = %d\n", val);
            } else if (strcmp(key, "VACUMM_TIME") == 0) {
                GLB_fsm_o3.ConfiguredVacuumTime = val;
                debug_printf(3, "# GLB_fsm_o3.ConfiguredVacuumTime = %d\n", val);
            } else if (strcmp(key, "VACUUM_PRESSURE") == 0) {
                GLB_fsm_o3.ConfiguredVacuumPressure = val;
                debug_printf(3, "# GLB_fsm_o3.ConfiguredVacuumPressure = %d\n", val);
            } else if (strcmp(key, "MAX_PRESSURE") == 0) {
                GLB_fsm_o3.PressThreshold = val;
                debug_printf(3, "# GLB_fsm_o3.PressThreshold = %d\n", val);
            }
        }
    }
    fclose(f);
}
