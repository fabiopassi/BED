#ifndef RESOURCES_H
#define RESOURCES_H


#include "global_macros.h"
#include "data_structs.h"
#include <sys/time.h>


/* Constants and macros */
#define BUFSIZE_SPECS 128
#define RAM_FILE_PATH "/proc/meminfo"
#define CPU_FILE_PATH "/proc/stat"


/* Function headers */
bool checkSpecsAvailability(CpuCycleInfo* cpuCycleInfo);
void measureUsageRam(DisplayInfo* displayInfo);
void measureUsageCpu(DisplayInfo* displayInfo, CpuCycleInfo* cpuCycleInfo);
void updateRamCpuInfo(DisplayInfo* displayInfo, bool areMachineSpecsAvail, struct timeval* displayTime, CpuCycleInfo* cpuCycleInfo);


#endif
