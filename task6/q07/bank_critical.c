/*
 * FILE:    bank_critical.c
 * TOPIC:   Question 7 – Banking System using #pragma omp critical
 * COMPILE (Linux):  gcc -fopenmp -o bank_critical bank_critical.c
 * COMPILE (macOS):  gcc -Xclang -fopenmp \
 *                       -isystem $(brew --prefix libomp)/include \
 *                       -L$(brew --prefix libomp)/lib -lomp \
 *                       -o bank_critical bank_critical.c
 *   NOTE: -isystem suppresses lint warnings that come from inside omp.h
 *   (a Homebrew library file we cannot edit). Our own code has zero warnings.
 *
 * PURPOSE: Fix the race condition from bank_race.c by wrapping the
 *          balance update in a CRITICAL SECTION (#pragma omp critical).
 *          Result is ALWAYS correct (600) no matter how threads are scheduled.
 */

#include <stdio.h>
/*  ^ #include = preprocessor directive: paste the named file's contents here.
      stdio.h = "Standard Input/Output" header.
      Declares: printf() – print formatted text to the terminal.
      Without this: compiler error "implicit declaration of printf". */

#include <omp.h>
/*  ^ OpenMP header file.
      Declares: omp_get_thread_num() – get the current thread's integer ID.
      The #pragma omp directives are understood by the -fopenmp compiler flag,
      but API functions like omp_get_thread_num still need this header. */


/* ── GLOBAL SHARED VARIABLE ─────────────────────────────────────────────── */

int balance = 1000;
/*  ^ int    = signed 32-bit integer type (range: −2,147,483,648 to +2,147,483,647).
      balance = our chosen variable name for the bank account balance.
      = 1000  = initial value (the account starts with $1000).
      GLOBAL: declared outside any function → ONE single copy in memory,
      shared by ALL threads. Every thread reads/writes the same address.
      This is the variable we must protect with the critical section. */


/* ── MAIN FUNCTION ──────────────────────────────────────────────────────── */

int main(void)
/*  ^ int  = return type: main() returns an integer (the exit code) to the OS.
      main  = special name: program execution always starts here.
              Every C program must have exactly one main() function.
      void  = no parameters: this program accepts no command-line arguments. */
{
    printf("=== Banking System: Critical Section ===\n");
    /*  ^ printf() = "print formatted", declared in <stdio.h>.
          Prints text to the terminal (stdout = standard output stream).
          "=== Banking System: Critical Section ===" = literal string.
          \n = newline escape sequence → cursor moves to the next line.
          No %d or other format specifiers here – just plain text. */

    printf("Initial balance: %d\n\n", balance);
    /*  ^ %d         = format specifier: replaced by the integer argument 'balance'.
          balance     = the global variable (value: 1000) passed as the argument.
          \n\n        = two newlines → one blank line for readability.
          Output: "Initial balance: 1000" followed by a blank line. */


    #pragma omp parallel num_threads(4)
    /*  ^ #pragma    = compiler directive (not a C statement, starts with #).
          omp        = OpenMP (Open Multi-Processing) – the parallel library.
          parallel   = create a PARALLEL REGION: the runtime forks the program
                       into a team of threads. All threads execute the { } block
                       concurrently (at the same time, possibly on different cores).
          num_threads(4) = clause: request exactly 4 threads, numbered 0..3.
                       Without this clause the runtime picks a default count
                       (usually equal to the number of CPU cores). */
    {
        int tid = omp_get_thread_num();
        /*  ^ int tid = a LOCAL variable (declared inside { } → on the thread's STACK).
                  Each thread has its OWN stack, so each thread has its own 'tid'.
                  They do not interfere with each other.
              omp_get_thread_num() = OpenMP runtime function (declared in <omp.h>).
                  Returns the unique integer ID of the calling thread.
                  Thread IDs: 0, 1, 2, 3  (one per thread, in range [0, num_threads-1]).
              = (assignment operator): store the returned value into 'tid'. */

        #pragma omp critical
        /*  ^ #pragma omp critical = CRITICAL SECTION directive.
              This wraps the IMMEDIATELY FOLLOWING BLOCK { } in an automatic
              mutual-exclusion (mutex) lock managed by the OpenMP runtime.
              HOW IT WORKS:
                1. The first thread to arrive ACQUIRES the hidden lock → enters.
                2. Every other thread that arrives BLOCKS here (waits) until
                   the lock is released.
                3. When the inside thread reaches the closing }, the lock is
                   RELEASED automatically.
                4. One waiting thread then acquires the lock and enters.
                5. Repeat until all threads have executed the block.
              GUARANTEE: at most ONE thread executes inside { } at any moment.
              The programmer never calls init/acquire/release/destroy manually
              – the compiler inserts all of that automatically.
              WHY THIS FIXES THE RACE: the read and write of 'balance' are
              both inside the block, so they happen atomically from every other
              thread's point of view. No interleaving is possible. */
        {
            int prev = balance;
            /*  ^ int prev = a LOCAL variable on THIS thread's stack.
                    Saves the balance value BEFORE the withdrawal.
                    Used only to print a clear "before → after" log entry.
                    prev is private to this thread; no other thread can see it.
                    balance = the GLOBAL shared variable (safe to read here because
                    we hold the critical-section lock – no other thread can modify
                    balance while we are inside this block). */

            balance -= 100;
            /*  ^ -= = subtract-assign operator.
                  balance -= 100  is exactly the same as  balance = balance - 100.
                  Subtracts 100 (the withdrawal amount) from the shared balance.
                  SAFE here: we hold the lock, so no other thread can simultaneously
                  read or write 'balance' between our read (above) and this write. */

            printf("  [T%d] %d -> %d  (withdrew 100)\n", tid, prev, balance);
            /*  ^ Print a TRANSACTION HISTORY entry for this thread's withdrawal.
                  [T%d]   – 1st %d: replaced by 'tid'  (e.g., T2).
                  %d      – 2nd %d: replaced by 'prev' (balance before, e.g., 900).
                  -> %d   – 3rd %d: replaced by 'balance' (balance after, e.g., 800).
                  (withdrew 100) – literal text describing what happened.
                  Example output: "  [T2] 900 -> 800  (withdrew 100)" */

        }
        /* ^ End of critical section block. The OpenMP runtime releases the
             hidden lock here. The next waiting thread is now allowed to enter. */

    }
    /* ^ End of parallel region. The runtime waits for ALL 4 threads to finish
         (implicit barrier), then merges them back into one (the main thread).
         Only the main thread continues past this closing brace. */


    printf("\nFinal balance : %d\n", balance);
    /*  ^ \n at the start adds a blank line for readability.
          Prints the balance after all 4 withdrawals.
          With the critical section this is ALWAYS 600. */

    printf("Expected      : 600\n");
    /*  ^ Hardcoded expected value: 1000 - (4 × 100) = 600. */

    printf("Correct       : %s\n", balance == 600 ? "YES" : "NO");
    /*  ^ %s = string format specifier: replaced by a char* (text) argument.
          balance == 600 = equality comparison operator.
              == checks if two values are equal. Returns 1 (true) or 0 (false).
              Do NOT confuse with = (assignment). = stores; == compares.
          ? "YES" : "NO"  = TERNARY OPERATOR (inline if-else).
              Syntax:  condition ? value_if_true : value_if_false
              If balance == 600 is true  → the expression is the string "YES".
              If balance == 600 is false → the expression is the string "NO".
          With the critical section: always prints "YES". */

    return 0;
    /*  ^ Return integer 0 to the OS. 0 = program completed successfully.
          The shell can check this with  echo $?  (Linux) or %ERRORLEVEL% (Windows). */
}

/*
 * WHY THE RESULT IS ALWAYS CORRECT WITH #pragma omp critical:
 *
 *   The critical section makes the three steps (read prev, subtract, write back)
 *   appear as ONE indivisible action from every other thread's perspective.
 *   No matter what order the threads are scheduled, each thread sees the
 *   balance left by the previous one:
 *
 *     Thread 0 enters critical → reads 1000, writes 900 → exits
 *     Thread 2 enters critical → reads 900,  writes 800 → exits
 *     Thread 1 enters critical → reads 800,  writes 700 → exits
 *     Thread 3 enters critical → reads 700,  writes 600 → exits
 *
 *   Final balance = 600. Always.
 *
 * COMPARISON: #pragma omp critical vs omp_lock_t (Question 8)
 *   Critical section:  simpler syntax; lock is hidden/automatic;
 *                      cannot span multiple functions.
 *   omp_lock_t lock:   explicit lifecycle (init/acquire/release/destroy);
 *                      can be passed to and used inside helper functions.
 */
