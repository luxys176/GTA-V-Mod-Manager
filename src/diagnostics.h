#ifndef GTMM_DIAGNOSTICS_H
#define GTMM_DIAGNOSTICS_H

#include <cstdio>
#include <sys/stat.h>

inline void gtmmLog(const char* message)
{
    mkdir("/data/GTAVModManager", 0777);
    FILE* file = fopen("/data/GTAVModManager/GTMM.log", "a");
    if (!file) return;
    fprintf(file, "%s\n", message ? message : "(null)");
    fflush(file);
    fclose(file);
}

inline void gtmmLogCode(const char* message, int code)
{
    mkdir("/data/GTAVModManager", 0777);
    FILE* file = fopen("/data/GTAVModManager/GTMM.log", "a");
    if (!file) return;
    fprintf(file, "%s: %d (0x%08X)\n", message ? message : "(null)", code, (unsigned int)code);
    fflush(file);
    fclose(file);
}

#endif
