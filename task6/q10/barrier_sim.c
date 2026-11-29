/*
 * FILE:    barrier_sim.c
 * TOPIC:   Question 10 – Barrier Synchronization (3-Phase Pipeline)
 * COMPILE (Linux):  gcc -fopenmp -o barrier_sim barrier_sim.c
 * COMPILE (macOS):  gcc -Xclang -fopenmp \
 *                       -isystem $(brew --prefix libomp)/include \
 *                       -L$(brew --prefix libomp)/lib -lomp \
 *                       -o barrier_sim barrier_sim.c
 *   NOTE: -isystem marks the libomp include path as a system header directory,
 *   suppressing lint warnings that originate inside omp.h (not in our code).
 *
 * PURPOSE: Show #pragma omp barrier in action.
 *   4 worker threads process data in 3 sequential phases:
 *     Phase 1 – Load Data
 *     Phase 2 – Process Data
 *     Phase 3 – Save Results
 *   A barrier between phases guarantees ALL workers finish Phase N before
 *   ANY worker starts Phase N+1. Without barriers a fast thread could
 *   process data that a slow thread hasn't even loaded yet → wrong results.
 */

#include <stdio.h>
/*  ^ #include = preprocessor directive: paste the named file's full contents here.
      stdio.h = "Standard Input/Output" – provides printf(). */

#include <omp.h>
/*  ^ OpenMP header. Provides omp_get_thread_num() and enables #pragma omp
      directives (parallel, barrier, single). */

#ifdef _WIN32
/*  ^ #ifdef _WIN32 = "if the macro _WIN32 is defined."
      _WIN32 is automatically defined by the compiler when building on Windows.
      The block between #ifdef and #else is compiled ONLY on Windows. */

  #include <windows.h>
  /*  ^ Windows API header. Declares Sleep() and DWORD.
        Included only on Windows (inside the #ifdef _WIN32 block). */

  #define sleep(s) Sleep((DWORD)((s) * 1000))
  /*  ^ #define = macro: replace every occurrence of  sleep(s)  with
                  Sleep((DWORD)((s)*1000)).
        Linux sleep(seconds) → Windows Sleep(milliseconds), so we multiply by 1000.
        (DWORD) = cast to Windows unsigned 32-bit integer type (required by Sleep()). */

#else
/*  ^ #else = "otherwise" – compiled on Linux/macOS. */

  #include <unistd.h>
  /*  ^ POSIX header (Linux/macOS). Declares sleep(seconds).
        POSIX = "Portable Operating System Interface" – a standard for Unix systems. */

#endif
/*  ^ #endif = closes the #ifdef _WIN32 conditional block. */


/* ── COMPILE-TIME CONSTANT ──────────────────────────────────────────────── */

#define WORKERS 4
/*  ^ #define = preprocessor macro: replace WORKERS with 4 everywhere.
      Why a macro: change the worker count in one place, affects the whole file.
      Convention: UPPERCASE for macro names to distinguish from variables. */


/* ── MAIN FUNCTION ──────────────────────────────────────────────────────── */

int main(void)
/*  ^ int  = return type: main() returns an integer exit code to the OS.
      main  = program entry point – where execution begins.
      void  = no arguments (this program takes no command-line input). */
{
    printf("=== Barrier Synchronization: 3-Phase Pipeline ===\n\n");
    /*  ^ printf() = print formatted text to stdout (the terminal).
          Declared in <stdio.h>. Literal string printed as-is.
          \n\n = two newlines = blank line after the heading. */


    #pragma omp parallel num_threads(WORKERS)
    /*  ^ #pragma omp parallel = OpenMP directive: fork a team of threads.
          num_threads(WORKERS) = clause: create exactly WORKERS (4) threads.
              Thread IDs will be: 0, 1, 2, 3.
          All 4 threads execute the following { } block concurrently.
          Threads run in parallel; barriers inside coordinate them. */
    {
        int tid = omp_get_thread_num();
        /*  ^ int = 32-bit integer data type.
              tid = our variable name (short for "thread id").
              omp_get_thread_num() = OpenMP API function (from <omp.h>).
                  Returns the unique integer ID of the calling thread.
                  Thread 0 gets 0, thread 1 gets 1, thread 2 gets 2, thread 3 gets 3.
              LOCAL variable: each thread has its own stack → each thread has
              its own private copy of 'tid'. No sharing, no race condition here. */


        /* ═══════════════════════════════════════════════════════════════════
         * PHASE 1: Load Data
         * ═══════════════════════════════════════════════════════════════════ */

        printf("[T%d] Phase 1 -- loading data\n", tid);
        /*  ^ [T%d] = thread label: %d is replaced by 'tid'.
              E.g., thread 2 prints "[T2] Phase 1 -- loading data". */

        sleep(tid % 2 + 1);
        /*  ^ sleep() = POSIX function from <unistd.h>: suspend this thread
                for the given number of SECONDS.
                Simulates I/O work (reading files from disk) taking time.
              tid % 2 = MODULO operator: remainder of tid divided by 2.
                  tid=0 → 0%2 = 0
                  tid=1 → 1%2 = 1
                  tid=2 → 2%2 = 0
                  tid=3 → 3%2 = 1
              + 1 = add 1 to the modulo result.
                  tid=0 → 0+1 = 1 second
                  tid=1 → 1+1 = 2 seconds
                  tid=2 → 0+1 = 1 second
                  tid=3 → 1+1 = 2 seconds
              PURPOSE: give threads DIFFERENT workloads so we can see the
              barrier make fast threads WAIT for slow ones. */

        printf("[T%d] Phase 1 -- load complete\n", tid);
        /*  ^ Each thread prints this when its own loading is done.
              The fast threads (1s) will print before the slow ones (2s).
              But ALL must reach the barrier below before any proceeds. */


        #pragma omp barrier
        /*  ^ #pragma omp barrier = BARRIER synchronization point.
              This is the most important directive in this file.
              WHAT IT DOES:
                Every thread in the team STOPS here and WAITS.
                A thread that arrives early sits idle until the LAST thread
                (the slowest one) also reaches this line.
                Only when ALL 4 threads have arrived does the runtime
                release ALL of them to continue past the barrier.
              WHY IT'S NECESSARY:
                Without the barrier, thread 0 (1s load) might start Phase 2
                before thread 1 (2s load) has finished Phase 1.
                Thread 0 would then process data that thread 1 hasn't loaded yet
                → incorrect results, crashes, undefined behaviour.
              ANALOGY: a starting gate in a relay race – all runners must be
              ready at the line before the gate opens.
              NOTE: ALL threads in the team must encounter the barrier.
              If one thread skips it (e.g., early return), others wait forever
              → DEADLOCK. */

        #pragma omp single
        /*  ^ #pragma omp single = SINGLE directive.
              Exactly ONE thread (whichever arrives first) executes the
              immediately following STATEMENT. All other threads SKIP it.
              Why: we want to print the transition banner exactly ONCE,
              not 4 times (once per thread).
              IMPLICIT BARRIER at the end of single:
                The 3 threads that skipped the statement wait here until
                the 1 thread that executed it finishes.
                Then ALL 4 threads continue together. */
        printf("\n>>> All workers loaded. Starting Phase 2.\n\n");
        /*  ^ Printed by exactly ONE thread (due to #pragma omp single above).
              \n at start = blank line. Transition announcement for the log. */


        /* ═══════════════════════════════════════════════════════════════════
         * PHASE 2: Process Data
         * ═══════════════════════════════════════════════════════════════════ */

        printf("[T%d] Phase 2 -- processing\n", tid);
        /*  ^ Each thread announces it is starting Phase 2.
              Since all threads passed the barrier together, all 4 start here. */

        sleep(1);
        /*  ^ sleep(1) = suspend this thread for 1 second.
              Simulates computation (transforming, analysing, compressing data).
              All 4 threads sleep for 1 second (uniform workload this phase). */

        printf("[T%d] Phase 2 -- processing complete\n", tid);
        /*  ^ Each thread announces Phase 2 completion. */


        #pragma omp barrier
        /*  ^ BARRIER 2 – between Phase 2 and Phase 3.
              Same logic as Barrier 1: all threads must finish processing
              before any thread starts saving.
              Without this barrier: a fast thread might write incomplete
              results to storage (missing data from a slower thread). */

        #pragma omp single
        /*  ^ Again, only ONE thread executes the next statement (the banner).
              The other 3 wait at the implicit barrier at the end of single. */
        printf("\n>>> All workers processed. Starting Phase 3.\n\n");
        /*  ^ Phase-transition banner printed exactly once. */


        /* ═══════════════════════════════════════════════════════════════════
         * PHASE 3: Save Results
         * ═══════════════════════════════════════════════════════════════════ */

        printf("[T%d] Phase 3 -- saving results\n", tid);
        /*  ^ Each thread announces it is writing results to storage. */

        sleep(1);
        /*  ^ Simulates writing to disk, database, or network. 1 second each. */

        printf("[T%d] Phase 3 -- save complete\n", tid);
        /*  ^ Each thread announces its save is done. */

        /* No barrier after Phase 3: the closing } of the parallel region
           acts as an IMPLICIT BARRIER – the main thread waits for all
           worker threads to exit before continuing. */

    }
    /* ^ Closing brace of parallel region.
         OpenMP runtime:
           1. Waits for all 4 threads to reach this brace (implicit barrier).
           2. Joins (merges) all threads back into the main thread.
         Execution continues on the single main thread below. */

    printf("\n=== Pipeline complete. ===\n");
    /*  ^ Printed after ALL threads have finished all 3 phases.
          Confirms the pipeline ran to completion. */

    return 0;
    /*  ^ Return 0 to the OS = success. */
}

/*
 * EXECUTION TIMELINE (shows barrier effect with 4 workers):
 *
 *   Thread | Phase 1 (load)   |[BARRIER 1]| Phase 2 (process) |[BARRIER 2]| Phase 3 (save)
 *   -------+------------------+-----------+-------------------+-----------+----------------
 *   T0     | ██ (1s)          |           | ██ (1s)           |           | ██ (1s)
 *   T1     | ████ (2s)        |  ALL      | ██ (1s)           |  ALL      | ██ (1s)
 *   T2     | ██ (1s)          |  WAIT     | ██ (1s)           |  WAIT     | ██ (1s)
 *   T3     | ████ (2s)        |  →        | ██ (1s)           |  →        | ██ (1s)
 *                                  ↑                                ↑
 *                           all 4 meet here                  all 4 meet here
 *                           T0,T2 wait for T1,T3             (all finish together)
 *
 * KEY POINT: T0 and T2 finish Phase 1 in 1s but cannot start Phase 2 until
 * T1 and T3 finish their 2s load. The barrier enforces this wait.
 */
