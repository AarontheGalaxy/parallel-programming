/*
 * FILE:    no_deadlock.c
 * TOPIC:   Question 13 – Deadlock Prevention via Lock Ordering
 * COMPILE (Linux):  gcc -fopenmp -o no_deadlock no_deadlock.c
 * COMPILE (macOS):  gcc -Xclang -fopenmp \
 *                       -isystem $(brew --prefix libomp)/include \
 *                       -L$(brew --prefix libomp)/lib -lomp \
 *                       -o no_deadlock no_deadlock.c
 *   NOTE: -isystem prevents lint warnings from inside Homebrew's omp.h.
 *   Zero warnings come from our own code.
 *
 * PURPOSE: Fix the deadlock from deadlock.c using LOCK ORDERING.
 *   The single change: BOTH threads now acquire locks in the SAME order
 *   (Lock A first, then Lock B). This breaks the circular-wait condition
 *   and guarantees the program always finishes.
 *
 * THE ONE-LINE FIX:
 *   deadlock.c:    Thread B did lockB → lockA  (opposite to Thread A)
 *   no_deadlock.c: Thread B does lockA → lockB  (same order as Thread A)
 */

#include <stdio.h>
/*  ^ #include = preprocessor directive: paste the named file's contents here.
      stdio.h = "Standard Input/Output" – declares printf() and fflush(). */

#include <omp.h>
/*  ^ OpenMP header. Declares omp_lock_t, all lock API functions,
      and omp_get_thread_num(). */

#ifdef _WIN32
/*  ^ #ifdef _WIN32 = compile the following only on Windows systems.
      _WIN32 is automatically defined by Microsoft's and MinGW compilers. */

  #include <windows.h>
  /*  ^ Windows API header: declares Sleep() and DWORD. Windows-only. */

  #define sleep(s) Sleep((DWORD)((s) * 1000))
  /*  ^ #define macro: map POSIX sleep(seconds) to Windows Sleep(milliseconds).
        (DWORD) = cast to unsigned 32-bit int required by Sleep(). */

#else
  #include <unistd.h>
  /*  ^ POSIX header (Linux/macOS): declares sleep(seconds). */
#endif
/*  ^ #endif = closes the #ifdef _WIN32 block. */


/* ── GLOBAL LOCK VARIABLES ──────────────────────────────────────────────── */

omp_lock_t lockA, lockB;
/*  ^ omp_lock_t = opaque OpenMP lock type (from <omp.h>).
      lockA = Lock A – LEVEL 1 resource. In the resource hierarchy,
              every thread must always acquire lockA BEFORE lockB.
      lockB = Lock B – LEVEL 2 resource. May only be acquired while holding lockA.
      GLOBAL: both thread functions below need access to both locks.
      , (comma) = declare two variables of the same type in one statement.
      Both are uninitialised until omp_init_lock() is called in main(). */


/* ── THREAD A FUNCTION (FIXED) ──────────────────────────────────────────── */

void thread_A_fixed(void)
/*  ^ void  = returns nothing to the caller.
      thread_A_fixed = our name: the fixed version of Thread A's function.
      void  = no parameters. */
{
    omp_set_lock(&lockA);
    /*  ^ omp_set_lock() = Step 2: ACQUIRE lockA.
          & = address-of operator: &lockA gives lockA's memory address.
          Thread A acquires lockA FIRST (level 1 → must be acquired before level 2).
          If Thread B also wants lockA (it will), one of them wins immediately;
          the other BLOCKS here until the winner releases lockA.
          CRUCIALLY: the blocking thread holds NO other lock while waiting.
          This breaks Coffman condition 2 (Hold and Wait). */

    printf("[A] got Lock A\n");
    /*  ^ printf() = print to stdout. Declared in <stdio.h>.
          Confirms Thread A successfully acquired lockA. \n = newline. */

    sleep(1);
    /*  ^ sleep(1) = suspend Thread A for 1 second.
          Simulates Thread A doing some work while holding lockA
          (e.g., reading account 1 data before accessing account 2). */

    omp_set_lock(&lockB);
    /*  ^ omp_set_lock() = ACQUIRE lockB (level 2 lock).
          Thread A now holds lockA AND acquires lockB.
          WHY THIS IS SAFE (no deadlock possible):
            Thread B, if it reached this point, would FIRST try lockA (same order).
            But Thread A holds lockA, so Thread B is BLOCKED at omp_set_lock(&lockA).
            Thread B cannot possibly hold lockB while waiting for lockA,
            so lockB is FREE → Thread A acquires lockB immediately.
          No circular wait → no deadlock. */

    printf("[A] got Lock B -- working\n");
    /*  ^ Thread A now holds BOTH locks. It can safely access both resources. */

    omp_unset_lock(&lockB);
    /*  ^ omp_unset_lock() = Step 3: RELEASE lockB.
          & = address-of: pass lockB's address to the function.
          Release the LAST-acquired lock FIRST (reverse order of acquisition).
          This is good practice: mirrors stack-like (LIFO) resource management. */

    omp_unset_lock(&lockA);
    /*  ^ Release lockA (the first-acquired lock, released last).
          After this call Thread A holds NO locks.
          If Thread B was blocked at omp_set_lock(&lockA), it now acquires lockA
          and proceeds through its own lock-then-work-then-release sequence. */

    printf("[A] released both locks\n");
    /*  ^ Confirms Thread A has released both resources. */
}


/* ── THREAD B FUNCTION (FIXED) ──────────────────────────────────────────── */

void thread_B_fixed(void)
/*  ^ void  = returns nothing.
      thread_B_fixed = the fixed version of Thread B's function.
      void  = no parameters. */
{
    omp_set_lock(&lockA);
    /*  ^ omp_set_lock() = Step 2: ACQUIRE lockA.
          Thread B ALSO acquires lockA FIRST – the SAME ORDER as Thread A.
          THIS IS THE CRITICAL CHANGE FROM deadlock.c.
          In deadlock.c, Thread B acquired lockB first (reverse order).
          Here, Thread B acquires lockA first (same order as Thread A).
          If Thread A currently holds lockA, Thread B BLOCKS here.
          Thread B holds NO lock while waiting → Hold-and-Wait eliminated.
          No circular dependency → no deadlock. */

    printf("[B] got Lock A\n");
    /*  ^ Confirms Thread B acquired lockA. */

    sleep(1);
    /*  ^ sleep(1) = pause Thread B for 1 second while holding lockA.
          Simulates work on resource A before needing resource B. */

    omp_set_lock(&lockB);
    /*  ^ Thread B acquires lockB (level 2).
          By the time Thread B reaches here, Thread A has already finished
          (acquired lockA → acquired lockB → released lockB → released lockA).
          So lockB is free → Thread B acquires it immediately. */

    printf("[B] got Lock B -- working\n");
    /*  ^ Thread B holds both locks and does its work. */

    omp_unset_lock(&lockB);
    /*  ^ Release lockB first (reverse of acquisition order). */

    omp_unset_lock(&lockA);
    /*  ^ Release lockA second. Thread B now holds no locks. */

    printf("[B] released both locks\n");
    /*  ^ Confirms Thread B finished. Program can now proceed normally. */
}


/* ── MAIN FUNCTION ──────────────────────────────────────────────────────── */

int main(void)
/*  ^ int  = return type (exit code integer).
      main  = program entry point.
      void  = no arguments. */
{
    omp_init_lock(&lockA);
    /*  ^ omp_init_lock() = Step 1: INITIALISE lockA to the unlocked state.
          & = address-of: pass lockA's memory address.
          Must be called before any thread uses lockA. */

    omp_init_lock(&lockB);
    /*  ^ Same: initialise lockB to the unlocked state.
          Both locks must be initialised before the parallel region. */

    printf("=== Deadlock Prevention: Lock Ordering ===\n\n");
    /*  ^ Print the simulation heading. \n\n = blank line after. */

    #pragma omp parallel num_threads(2)
    /*  ^ #pragma omp parallel = OpenMP directive: fork 2 threads.
          num_threads(2) = create exactly 2 threads (IDs: 0 and 1).
          Both threads execute the { } block concurrently. */
    {
        if (omp_get_thread_num() == 0) thread_A_fixed();
        /*  ^ if = conditional execution.
              omp_get_thread_num() = returns this thread's ID (0 or 1).
              == 0 = equality check: is this Thread 0? (== is comparison, not assignment)
              thread_A_fixed() = call the fixed Thread A function.
              Thread 0 runs thread_A_fixed(). */

        else                           thread_B_fixed();
        /*  ^ else = runs when the if was false (i.e., Thread 1).
              thread_B_fixed() = call the fixed Thread B function.
              Thread 1 runs thread_B_fixed(). */
    }
    /* ^ End of parallel region. THIS LINE IS REACHED (unlike deadlock.c).
         Both threads complete their work and exit the block.
         The OpenMP runtime joins (merges) them back into the main thread. */

    printf("\nProgram completed -- no deadlock.\n");
    /*  ^ THIS LINE IS REACHED. Proof the program did not hang.
          \n at start = blank line before the message. */

    omp_destroy_lock(&lockA);
    /*  ^ omp_destroy_lock() = Step 4: free resources held by lockA.
          Called after all threads are done (outside the parallel region).
          & = address-of: pass lockA's memory address. */

    omp_destroy_lock(&lockB);
    /*  ^ Same: free resources held by lockB. */

    return 0;
    /*  ^ Return 0 = success. The OS receives this exit code. */
}

/*
 * SAFE EXECUTION TRACE:
 *
 *   Time | Thread A (T0)                     | Thread B (T1)
 *   -----+-----------------------------------+----------------------------------
 *    t0  | omp_set_lock(lockA) ✓ acquired    |
 *    t1  | sleeping 1 second…                | omp_set_lock(lockA) → BLOCKS
 *        |                                   | (lockA held by T0; T1 holds NOTHING)
 *    t2  | omp_set_lock(lockB) ✓ acquired    | [still waiting for lockA]
 *    t3  | working with both locks           | [still waiting for lockA]
 *    t4  | omp_unset_lock(lockB)             | [still waiting for lockA]
 *    t5  | omp_unset_lock(lockA) → RELEASED  |
 *    t6  | [done]                            | omp_set_lock(lockA) ✓ acquired
 *    t7  |                                   | sleeping 1 second…
 *    t8  |                                   | omp_set_lock(lockB) ✓ acquired
 *    t9  |                                   | working with both locks
 *   t10  |                                   | omp_unset_lock(lockB), (lockA)
 *   t11  |                                   | [done]
 *
 * KEY INSIGHT: Thread B BLOCKS at lockA (not at lockB), holding nothing.
 * Because it holds nothing while waiting, there is no circular dependency.
 *
 * PREVENTION STRATEGIES:
 *   1. Lock Ordering    – used here: all threads acquire in the same order.
 *   2. Try-Lock Timeout – use omp_test_lock (non-blocking); backoff and retry.
 *   3. All-or-Nothing   – acquire all needed locks atomically or none.
 *   4. Banker's Algorithm – OS tracks state and only grants "safe" requests.
 */
