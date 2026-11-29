/*
 * FILE:    deadlock.c
 * TOPIC:   Question 12 – Deadlock Demonstration
 * COMPILE (Linux):  gcc -fopenmp -o deadlock deadlock.c
 * COMPILE (macOS):  gcc -Xclang -fopenmp \
 *                       -isystem $(brew --prefix libomp)/include \
 *                       -L$(brew --prefix libomp)/lib -lomp \
 *                       -o deadlock deadlock.c
 *   NOTE: -isystem suppresses lint warnings from inside Homebrew's omp.h.
 *   Our code produces zero warnings; all warnings came from the library header.
 *
 * WARNING: This program HANGS intentionally to demonstrate a deadlock!
 *          Run it, observe the output, then kill it with Ctrl+C.
 *
 * PURPOSE: Show all 4 Coffman conditions for deadlock in a live program.
 *   Thread A acquires Lock A, then waits for Lock B.
 *   Thread B acquires Lock B, then waits for Lock A.
 *   Neither can proceed → circular wait → deadlock → program freezes forever.
 */

#include <stdio.h>
/*  ^ #include = preprocessor directive: paste the file before compilation.
      stdio.h = "Standard Input/Output" – declares printf() and fflush(). */

#include <omp.h>
/*  ^ OpenMP header. Declares omp_lock_t, omp_init_lock, omp_set_lock,
      omp_unset_lock, omp_destroy_lock, and omp_get_thread_num. */

#ifdef _WIN32
/*  ^ #ifdef = "if macro is defined." _WIN32 is auto-defined on Windows.
      This block is compiled ONLY when building on Windows. */

  #include <windows.h>
  /*  ^ Windows API header. Declares Sleep() and DWORD. Windows-only. */

  #define sleep(s) Sleep((DWORD)((s) * 1000))
  /*  ^ #define = macro: replace sleep(s) with Sleep(…) on Windows.
        Linux sleep(seconds); Windows Sleep(milliseconds) → multiply by 1000.
        (DWORD) = cast to Windows unsigned 32-bit integer (required by Sleep()). */

#else
  #include <unistd.h>
  /*  ^ POSIX header (Linux/macOS). Declares sleep(seconds). */
#endif
/*  ^ #endif = closes the #ifdef block. */


/* ── GLOBAL LOCK VARIABLES ──────────────────────────────────────────────── */

omp_lock_t lockA, lockB;
/*  ^ omp_lock_t = opaque OpenMP lock type (declared in <omp.h>).
      lockA = our name for Lock A (represents Resource A, e.g., Account 1 mutex).
      lockB = our name for Lock B (represents Resource B, e.g., Account 2 mutex).
      GLOBAL: declared outside all functions → both thread_A() and thread_B()
              can access both locks without passing them as parameters.
      , (comma) = declares two variables of the same type in one statement.
      Both start uninitialised until omp_init_lock() is called in main(). */


/* ── THREAD A FUNCTION ──────────────────────────────────────────────────── */

void thread_A(void)
/*  ^ void  = return type: this function returns nothing.
      thread_A = our descriptive name: the function run by Thread 0.
      void  = no parameters. */
{
    printf("[A] acquiring Lock A\n"); fflush(stdout);
    /*  ^ printf() = print to stdout. "[A]" identifies Thread A in the log.
          fflush(stdout) = FORCE the output buffer to the terminal right now.
            stdout = standard output stream (the terminal).
            Why fflush: printf writes to a BUFFER first (for performance).
            If the program freezes (deadlock), the buffer may never flush
            automatically → we would see no output. fflush guarantees we see
            this message BEFORE the program hangs.
          ; (semicolon) = statement terminator in C. Two statements on one line
            are both terminated by semicolons. */

    omp_set_lock(&lockA);
    /*  ^ omp_set_lock() = Step 2: ACQUIRE lockA.
          & = address-of: &lockA gives the memory address of lockA.
          At this point: lockA is free (no other thread holds it yet).
          Thread A acquires lockA SUCCESSFULLY and continues.
          After this line: Thread A OWNS lockA. */

    printf("[A] got Lock A -- sleeping 1 s\n"); fflush(stdout);
    /*  ^ Confirms Thread A has lockA. fflush ensures we see this before sleeping. */

    sleep(1);
    /*  ^ sleep(1) = suspend Thread A for 1 second.
          CRITICAL PURPOSE: gives Thread B time to acquire lockB before Thread A
          tries to acquire lockB. Without this sleep the race might resolve
          accidentally without deadlock. The sleep makes deadlock 100% guaranteed. */

    printf("[A] trying Lock B (will block forever)\n"); fflush(stdout);
    /*  ^ Announces that Thread A is about to request lockB.
          "(will block forever)" = we know from code analysis this will deadlock.
          fflush = show this message before Thread A freezes. */

    omp_set_lock(&lockB);
    /*  ^ omp_set_lock() = attempt to ACQUIRE lockB.
          RESULT: Thread B already holds lockB (it acquired it while A was sleeping).
          omp_set_lock BLOCKS here – Thread A sits and waits, doing nothing,
          holding lockA, waiting for Thread B to release lockB.
          Thread B NEVER releases lockB because Thread B is ALSO blocked (below).
          → Thread A waits here FOREVER. This line never returns.
          ← DEADLOCK STARTS HERE for Thread A. */

    /* The next two lines are NEVER REACHED because we blocked above. */
    omp_unset_lock(&lockB);
    /*  ^ Would release lockB (Step 3) – but this line is unreachable. */
    omp_unset_lock(&lockA);
    /*  ^ Would release lockA – also unreachable. */
}


/* ── THREAD B FUNCTION ──────────────────────────────────────────────────── */

void thread_B(void)
/*  ^ void  = returns nothing.
      thread_B = function run by Thread 1.
      void  = no parameters. */
{
    printf("[B] acquiring Lock B\n"); fflush(stdout);
    /*  ^ Thread B announces it wants lockB.
          fflush(stdout) = force output to appear before any blocking occurs. */

    omp_set_lock(&lockB);
    /*  ^ Thread B acquires lockB SUCCESSFULLY (no one else holds it yet).
          After this line: Thread B OWNS lockB.
          Note the REVERSE ORDER vs Thread A: Thread A did lockA→lockB;
          Thread B does lockB→lockA. This REVERSAL is what creates the deadlock. */

    printf("[B] got Lock B -- sleeping 1 s\n"); fflush(stdout);
    /*  ^ Confirms Thread B has lockB. */

    sleep(1);
    /*  ^ sleep(1) = suspend Thread B for 1 second.
          Gives Thread A time to acquire lockA and then attempt lockB.
          With both threads having slept, we guarantee:
            Thread A holds lockA, waiting for lockB.
            Thread B holds lockB, waiting for lockA.
          → Classic circular wait → deadlock. */

    printf("[B] trying Lock A (will block forever)\n"); fflush(stdout);
    /*  ^ Thread B announces it wants lockA.
          fflush = show this message before Thread B freezes. */

    omp_set_lock(&lockA);
    /*  ^ omp_set_lock() = attempt to ACQUIRE lockA.
          RESULT: Thread A already holds lockA (it acquired it while B was sleeping).
          This call BLOCKS – Thread B waits here forever.
          Thread A NEVER releases lockA because Thread A is also blocked (above).
          → Thread B waits here FOREVER.
          ← DEADLOCK IS NOW COMPLETE: A waits for B, B waits for A. */

    /* NEVER REACHED */
    omp_unset_lock(&lockA);
    omp_unset_lock(&lockB);
}


/* ── MAIN FUNCTION ──────────────────────────────────────────────────────── */

int main(void)
/*  ^ int  = return type (exit code).
      main  = program entry point.
      void  = no command-line arguments. */
{
    omp_init_lock(&lockA);
    /*  ^ omp_init_lock() = Step 1: INITIALISE lockA.
          Sets lockA to the unlocked (free) state.
          & = address-of: pass lockA's memory address to the function.
          Must be called before any thread uses lockA. */

    omp_init_lock(&lockB);
    /*  ^ omp_init_lock() = Step 1: INITIALISE lockB.
          Same as above but for lockB. Both locks start unlocked. */

    printf("=== Deadlock Demonstration ===\n\n"); fflush(stdout);
    /*  ^ Print heading. fflush ensures it appears before threads start. */

    #pragma omp parallel num_threads(2)
    /*  ^ #pragma omp parallel = OpenMP directive: fork 2 threads.
          num_threads(2) = clause: create exactly 2 threads (IDs: 0 and 1).
          Both threads execute the { } block below concurrently. */
    {
        if (omp_get_thread_num() == 0) thread_A();
        /*  ^ if = conditional: execute the next statement only when true.
              omp_get_thread_num() = returns this thread's ID (0 or 1).
              == 0 = equality check: is this Thread 0?
              == compares values (do not confuse with = which assigns).
              thread_A() = call the thread_A function (defined above).
              Thread 0 runs thread_A (acquires lockA first). */

        else                           thread_B();
        /*  ^ else = alternative: runs when the if-condition was false.
              Only Thread 1 reaches this (because Thread 0 took the if branch).
              thread_B() = call thread_B (acquires lockB first).
              Thread 1 runs thread_B (acquires lockB first). */
    }
    /* ^ End of parallel region. THE PROGRAM NEVER REACHES THIS BRACE.
         Both threads are blocked inside omp_set_lock() waiting for each other.
         The parallel region cannot end because not all threads finished. */

    /* LINES BELOW ARE NEVER EXECUTED: */
    omp_destroy_lock(&lockA);
    omp_destroy_lock(&lockB);
    return 0;
}

/*
 * WHY DEADLOCK OCCURS – step-by-step timeline:
 *
 *   Time | Thread A (T0)                    | Thread B (T1)
 *   -----+----------------------------------+----------------------------------
 *    t0  | omp_set_lock(lockA) ✓ acquired   |
 *    t1  | sleeping 1 second…               | omp_set_lock(lockB) ✓ acquired
 *    t2  | still sleeping…                  | sleeping 1 second…
 *    t3  | omp_set_lock(lockB) → BLOCKS ✗   | still sleeping…
 *        | (lockB held by T1)               |
 *    t4  | [frozen, waiting for T1]         | omp_set_lock(lockA) → BLOCKS ✗
 *        |                                  | (lockA held by T0)
 *    t5  | [frozen forever]                 | [frozen forever]  ← DEADLOCK
 *
 * ALL FOUR COFFMAN CONDITIONS ARE MET:
 *   1. Mutual Exclusion  – lockA and lockB each allow only one holder.
 *   2. Hold and Wait     – T0 holds lockA while waiting for lockB.
 *   3. No Preemption     – OpenMP cannot forcibly take lockA from T0.
 *   4. Circular Wait     – T0 waits for T1; T1 waits for T0. Cycle!
 *
 * THE FIX: see no_deadlock.c – both threads acquire locks in the SAME order.
 */
