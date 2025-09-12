### xv6 Scheduler Implementation Report

## 1. Overview
This project extends the default xv6 scheduler to support two additional scheduling policies:

# 1.First-Come First-Serve (FCFS)

# 2.Completely Fair Scheduler (CFS)

The scheduler is selected at compile-time via the SCHEDULER macro in the Makefile. By default, xv6 uses the round-robin (RR) scheduler.


# Compilation examples:

*make clean*
*make qemu SCHEDULER=FCFS*
*make qemu SCHEDULER=CFS*


## 2. Changes Made in the xv6 Repository

# 2.1 Makefile

Added SCHEDULER macro support:

*ifdef SCHEDULER*
*CFLAGS += -DSCHEDULER=$(SCHEDULER)*
*else*
*CFLAGS += -DSCHEDULER=RR  # default round-robin*
*endif*


Allows compiling with a specific scheduler.

# 2.2 proc.h
Added new fields in struct proc:

*// FCFS*
*#ifdef FCFS*
*uint64 ctime; // process creation time*
*#endif*

*// CFS*
*#ifdef CFS*
*int nice;         // nice value (-20 to 19)*
*uint64 weight;    // system weight*
*uint64 vruntime;  // virtual runtime*
*int timeslice;    // time slice*
*#endif*


# 2.3 allocproc() in proc.c

Initialized new fields when a process is created:

*#ifdef FCFS*
*p->ctime = ticks;*
*#endif*

*#ifdef CFS*
*p->nice = 0;           // default nice*
*p->weight = 1024;      // weight for nice=0*
*p->vruntime = 0;       // initial virtual runtime*
*p->timeslice = 0;      // calculated per scheduler*
*#endif*

# 2.4 scheduler() in proc.c

Replaced the original round-robin scheduler with macro-based selection:

# FCFS:

Selects the RUNNABLE process with the earliest creation time (ctime).

Non-preemptive: runs until the process terminates.

# CFS:

Counts number of RUNNABLE processes → determines time slice.

Selects the process with lowest vruntime.

Calculates time slice: slice = max(3, 48 / runnable_count).

Updates vruntime after each time slice:


# Default RR fallback:

If neither FCFS nor CFS is selected, the original round-robin scheduler is used.


# 2.5 Logging and Debugging
procdump() can be used to verify:

Process states

ctime for FCFS

vruntime for CFS

CFS logging prints all RUNNABLE processes and the selected process before each scheduling decision.


## 3. Conclusion
FCFS: Ensures processes run in order of arrival; may cause starvation for short processes if a long process arrives first.

CFS: Tracks CPU usage via vruntime and dynamically schedules the process with the least CPU time relative to its weight.

Logging and schedulertest confirm that processes are scheduled according to the implemented logic, and vruntime updates correctly.