#include <stdio.h>
#include <stdlib.h>
#include <ncurses.h>
#include "resources.h"


bool checkSpecsAvailability(CpuCycleInfo* cpuCycleInfo){
    /* Function to check existence of OS files for ram and CPU monitorin (should fail on HPC) */

    bool areMachineSpecsAvail = true;

    FILE* ramFile = fopen(RAM_FILE_PATH, "r");
    FILE* cpuFile = fopen(CPU_FILE_PATH, "r");

    if (!ramFile || !cpuFile) {
        areMachineSpecsAvail = false;
    } else {
        fclose(ramFile);
    }

    if ( fscanf(cpuFile, "cpu %llu %llu %llu %llu", &(cpuCycleInfo->lastTotalUser), &(cpuCycleInfo->lastTotalUserLow), &(cpuCycleInfo->lastTotalSys), &(cpuCycleInfo->lastTotalIdle)) != 4 ) {
        endwin();
        fprintf(stderr, "Error reading the cpu file %s\n", CPU_FILE_PATH);
        exit(ERR_CPU_FILE);
    }

    fclose(cpuFile);

    return areMachineSpecsAvail;
}



void measureUsageRam(DisplayInfo* displayInfo) {
    /* Function to measure the RAM percentage used by the program */

    char buf_1[BUFSIZE_SPECS], buf_2[BUFSIZE_SPECS];
    unsigned long ramTot;
    unsigned long ramFree;
    unsigned long ramAvail;

    /* Open OS file with ram info */
    FILE* ramFile = fopen(RAM_FILE_PATH, "r");

    /* Read ram info */
    if ( fscanf(ramFile, "%s%lu%s", buf_1, &ramTot, buf_2) != 3 ) { endwin(); fprintf(stderr, "Error reading the memory file %s\n", RAM_FILE_PATH); exit(ERR_RAM_FILE); }
    if ( fscanf(ramFile, "%s%lu%s", buf_1, &ramFree, buf_2) != 3 ) { endwin(); fprintf(stderr, "Error reading the memory file %s\n", RAM_FILE_PATH); exit(ERR_RAM_FILE); }
    if ( fscanf(ramFile, "%s%lu%s", buf_1, &ramAvail, buf_2) != 3 ) { endwin(); fprintf(stderr, "Error reading the memory file %s\n", RAM_FILE_PATH); exit(ERR_RAM_FILE); }

    fclose(ramFile);

    displayInfo->usedRam = (ramTot - ramAvail) * 100 / ramTot;

    return;
}



void measureUsageCpu(DisplayInfo* displayInfo, CpuCycleInfo* cpuCycleInfo){

    unsigned long long totalUser, totalUserLow, totalSys, totalIdle;
    unsigned long long numCycles;

    /* Open OS file with CPU info */
    FILE* cpuFile = fopen(CPU_FILE_PATH, "r");

    /* Read CPU info */
    if ( fscanf(cpuFile, "cpu %llu %llu %llu %llu", &totalUser, &totalUserLow, &totalSys, &totalIdle) != 4 ) {
        endwin();
        fprintf(stderr, "Error reading the cpu file %s\n", CPU_FILE_PATH);
        exit(ERR_CPU_FILE);
    }

    fclose(cpuFile);

    /* Check for overflow or no calculations done */
    if (totalUser < cpuCycleInfo->lastTotalUser || totalUserLow < cpuCycleInfo->lastTotalUserLow || totalSys < cpuCycleInfo->lastTotalSys || totalIdle < cpuCycleInfo->lastTotalIdle){
        endwin();
        fprintf(stderr, "Error: the CPU number of operations in the %s file is decreasing in time, possible overflow.\n", CPU_FILE_PATH);
        exit(ERR_OVERFLOW);
    } else if (totalUser == cpuCycleInfo->lastTotalUser && totalUserLow && cpuCycleInfo->lastTotalUserLow && totalSys == cpuCycleInfo->lastTotalSys && totalIdle == cpuCycleInfo->lastTotalIdle) {
        displayInfo->usedCpu = 0;
    } else{
        numCycles = (totalUser - cpuCycleInfo->lastTotalUser) + (totalUserLow - cpuCycleInfo->lastTotalUserLow) + (totalSys - cpuCycleInfo->lastTotalSys);
        displayInfo->usedCpu = numCycles * 100 / (numCycles + totalIdle - cpuCycleInfo->lastTotalIdle);
    }

    cpuCycleInfo->lastTotalUser = totalUser;
    cpuCycleInfo->lastTotalUserLow = totalUserLow;
    cpuCycleInfo->lastTotalSys = totalSys;
    cpuCycleInfo->lastTotalIdle = totalIdle;

    return;
}



void updateRamCpuInfo(DisplayInfo* displayInfo, bool areMachineSpecsAvail, struct timeval* displayTime, CpuCycleInfo* cpuCycleInfo){
    /* Function to update RAM and CPU info, when required */

    if (!areMachineSpecsAvail) {
        return;
    }

    struct timeval currTime;
    gettimeofday(&currTime, 0);

    int delay = currTime.tv_sec - displayTime->tv_sec;
    if ( delay < REFRESH_RAM_CPU_INTERVAL && displayInfo->usedRam != 0) {
        return;
    }

    measureUsageRam(displayInfo);
    measureUsageCpu(displayInfo, cpuCycleInfo);
    *displayTime = currTime;
    displayInfo->updateMode = FULL_SCREEN;

    return;
}