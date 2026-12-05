/* The Switch's CPU at 1785 MHz while the launcher runs, the clock the console itself takes while it loads: the core,
 * the neighbours' workers and the drawing share three cores at 1020 MHz otherwise.  Put back as it was at the end.
 * Through clkrst (firmware 8.0.0 and later); without it, the clock stays as the system has it.  A file of its own:
 * <switch.h> names Thread and Mutex as mGBA's headers do. */
#include <switch.h>
#include <stdio.h>

#undef ORACLES_SWITCH_OVERCLOCK   /* off whatever the build defines */
#define ORACLES_SWITCH_OVERCLOCK 0   /* 1: ask the CPU for 1785 MHz at start */

void oracles_switch_step(const char *what);   /* main.c */

static ClkrstSession cpu_clock;
static u32 cpu_clock_before;
static int session_open, clock_set;

void oracles_switch_overclock(void)
{
    if (!ORACLES_SWITCH_OVERCLOCK) { oracles_switch_step("overclock: off, clock unchanged"); return; }
    oracles_switch_step("overclock: CPU to 1785 MHz");
    if (!hosversionAtLeast(8, 0, 0) || R_FAILED(clkrstInitialize())) { oracles_switch_step("overclock: no clkrst, clock unchanged"); return; }
    if (R_FAILED(clkrstOpenSession(&cpu_clock, PcvModuleId_CpuBus, 3))) {
        clkrstExit();
        oracles_switch_step("overclock: no CPU session, clock unchanged");
        return;
    }
    session_open = 1;
    if (R_FAILED(clkrstGetClockRate(&cpu_clock, &cpu_clock_before))) cpu_clock_before = 1020000000;
    clock_set = R_SUCCEEDED(clkrstSetClockRate(&cpu_clock, 1785000000));
    oracles_switch_step(clock_set ? "overclock: done" : "overclock: refused, clock unchanged");
}

void oracles_switch_clock_back(void)
{
    if (!session_open) return;
    if (clock_set) clkrstSetClockRate(&cpu_clock, cpu_clock_before);
    clkrstCloseSession(&cpu_clock);
    clkrstExit();
    session_open = clock_set = 0;
}

/* Every 600 frames shown: what each stage cost and the process's memory, in the log. */
void oracles_switch_report(int filter, unsigned long long frames, double upload, double draw, double present, double worst_upload, double worst_draw, double worst_present)
{
    u64 used = 0, total = 0;
    svcGetInfo(&used, InfoType_UsedMemorySize, CUR_PROCESS_HANDLE, 0);
    svcGetInfo(&total, InfoType_TotalMemorySize, CUR_PROCESS_HANDLE, 0);
    char line[220];
    snprintf(line, sizeof line, "stats: filter %d, %llu frames: upload %.2f, draw %.2f, present %.2f ms (worst %.1f, %.1f, %.1f); memory %llu of %llu MB",
             filter, frames, upload, draw, present, worst_upload, worst_draw, worst_present, (unsigned long long)(used >> 20), (unsigned long long)(total >> 20));
    oracles_switch_step(line);
}
