/*
 * FILE:    bank_race.c
 * TOPIC:   Question 6 – Race Condition in Banking (NO synchronization)
 * COMPILE (Linux):  gcc -fopenmp -o bank_race bank_race.c
 * COMPILE (macOS):  gcc -Xclang -fopenmp \
 *                       -isystem $(brew --prefix libomp)/include \
 *                       -L$(brew --prefix libomp)/lib -lomp \
 *                       -o bank_race bank_race.c
 *   NOTE: use -isystem (not -I) for the libomp include path.
 *   -I tells the compiler to warn about code inside that header too.
 *   -isystem marks it as a system header, so only OUR code is checked.
 *   All lint warnings you saw came from omp.h itself, NOT from our code.
 *
 * PURPOSE: Show what happens when 4 threads withdraw money concurrently
 *          WITHOUT any lock or synchronization.  The final balance is
 *          almost always WRONG (not 600) – this is called a RACE CONDITION.
 */

#include <stdio.h>
/*  ^ #include = preprocessor directive.
      Before the compiler runs, the preprocessor copies the entire content
      of the named file into this file at this exact position.
      stdio.h = "Standard Input/Output" – the header that declares:
        printf()  – print text to the terminal
        fflush()  – force the output buffer to flush immediately
        stdout    – the standard output stream (the terminal)
      Without this line: compiler error "implicit declaration of printf". */

#include <omp.h>
/*  ^ omp.h = the OpenMP header file.
      Declares omp_get_thread_num() and other OpenMP API functions.
      The #pragma omp directives below work via the -fopenmp compiler flag,
      but the function omp_get_thread_num() needs this header to be declared.
      Without it: compiler warning/error about undeclared function. */

#ifdef _WIN32
/*  ^ #ifdef = "if defined" – conditional compilation.
      _WIN32 is a macro that the compiler defines automatically when you
      build on a Windows machine (32-bit OR 64-bit – the name is misleading).
      The code between #ifdef and #else is included ONLY on Windows.
      On Linux/macOS this entire block is invisible to the compiler. */

  #include <windows.h>
  /*  ^ Windows-specific header. Declares Sleep() and the DWORD type.
        Included only when _WIN32 is defined (i.e., only on Windows). */

  #define usleep(us) Sleep((DWORD)((us) / 1000))
  /*  ^ #define = macro definition. Tells the preprocessor:
        every time you see   usleep(something)   in the code,
        replace it textually with  Sleep((DWORD)((something)/1000))
        Why: Linux has usleep(microseconds). Windows has Sleep(milliseconds).
        (DWORD) = a C cast – converts the value to the Windows DWORD type
                  (unsigned 32-bit integer required by Sleep()).
        /1000   = converts microseconds to milliseconds. */

#else
/*  ^ #else = the "otherwise" branch of #ifdef.
      Everything below runs on non-Windows systems (Linux, macOS). */

  #include <unistd.h>
  /*  ^ POSIX standard header (Linux/macOS).
        Declares usleep(microseconds) and sleep(seconds).
        POSIX = "Portable Operating System Interface" – a standard for
        Unix-like operating systems. */

#endif
/*  ^ #endif = closes the #ifdef block. Required to end every #ifdef. */


/* ── GLOBAL SHARED VARIABLE ─────────────────────────────────────────────── */

int balance = 1000;
/*  ^ int    = integer data type. Whole numbers, 32 bits, range ±2 billion.
      balance = variable name (we chose this name – it represents bank balance).
      = 1000  = initialise to 1000 (starting account balance in dollars).
      GLOBAL: declared outside all functions → stored in the DATA SEGMENT.
      The data segment is ONE shared region of memory. Every thread that
      runs this program reads and writes the SAME address for 'balance'.
      This shared access without a lock is what causes the race condition. */


/* ── MAIN FUNCTION ──────────────────────────────────────────────────────── */

int main(void)
/*  ^ int  = the return type of main(). main() must return an integer.
             The integer is the EXIT CODE sent to the operating system.
             0 = success, non-zero = error (POSIX and Windows convention).
      main = the special function name where program execution begins.
             Every C program must have exactly one main() function.
      void = inside the parameter list, void means "no arguments".
             int main(void) accepts zero command-line arguments.
             (Alternatively written as int main() in some styles.) */
{
    printf("Initial balance : %d\n", balance);
    /*  ^ printf() = "print formatted" – declared in <stdio.h>.
          Prints text to the terminal (stdout).
          "Initial balance : %d\n"  = the FORMAT STRING:
            %d   = format specifier: insert a decimal integer here.
            \n   = escape sequence: newline character (move to next line).
          balance = the argument that replaces %d in the output.
          Result: prints  "Initial balance : 1000"  then goes to next line. */

    printf("Expected result : 600\n\n");
    /*  ^ Same printf. "Expected result : 600" is a literal string (no %d).
          \n\n = two newlines = one blank line after the text.
          Why 600: 4 threads × $100 = $400 withdrawn → 1000 - 400 = 600.
          We print this BEFORE running the threads so we can compare. */


    for (int run = 1; run <= 5; run++)
    /*  ^ for = a counted loop (runs the body a fixed number of times).
          Structure:  for (initialiser ; condition ; update) { body }
          int run = 1  → create a local integer variable 'run', set to 1.
          run <= 5     → keep looping WHILE run is less than or equal to 5.
          run++        → after each iteration, add 1 to run (post-increment).
          So this loop executes 5 times: run = 1, 2, 3, 4, 5.
          We run the race 5 times so we can see that the result changes
          each time – proving non-determinism (i.e., the race condition). */
    {
        balance = 1000;
        /*  ^ Reset the shared balance to 1000 at the start of each run.
              Without this, run 2 would start from whatever broken value
              run 1 left behind.
              = 1000 : simple assignment operator, stores 1000 into balance. */

        #pragma omp parallel num_threads(4)
        /*  ^ #pragma = a compiler directive (a hint/instruction to the compiler,
                        not a C statement – it starts with # like preprocessor).
              omp      = OpenMP (the parallelism library we are using).
              parallel = directive: create a PARALLEL REGION.
                         The compiler forks the program into multiple threads.
                         Every thread executes the { } block concurrently.
              num_threads(4) = CLAUSE on the parallel directive.
                         Requests exactly 4 threads numbered 0, 1, 2, 3.
                         Threads run simultaneously on different CPU cores
                         (or time-sliced on the same core). */
        {
            int tid = omp_get_thread_num();
            /*  ^ int tid = a LOCAL integer variable named 'tid'.
                  LOCAL: declared inside { } → lives on this thread's STACK.
                  The stack is private per-thread; no other thread shares it.
                  omp_get_thread_num() = OpenMP API function (from <omp.h>).
                    Returns the calling thread's unique integer ID.
                    Values: 0, 1, 2, or 3 (one per thread in this program).
                  = (assignment): store the returned value into 'tid'. */

            int local = balance;
            /*  ^ int local = another LOCAL variable, private to this thread.
                  balance   = the GLOBAL shared variable (see declaration above).
                  This line READS the current value of 'balance' into 'local'.
                  THIS IS THE DANGEROUS STEP: the read is not protected by a lock.
                  If two threads reach this line at the same time, both read
                  the SAME value (e.g., both read 1000) before either has written.
                  ── READ STEP (step 1 of 3 in the race) ─────────────────────── */

            usleep(tid * 10);
            /*  ^ usleep() = suspend this thread for a number of MICROSECONDS.
                  (1 second = 1,000,000 microseconds)
                  tid * 10 = thread 0 sleeps 0 µs, thread 1 sleeps 10 µs,
                             thread 2 sleeps 20 µs, thread 3 sleeps 30 µs.
                  * = multiplication operator.
                  PURPOSE: deliberately widen the race window.
                  With a delay, multiple threads are more likely to have
                  all read 'balance' before any of them writes back.
                  In production code you would NEVER add artificial delays –
                  this is only to make the race visible for demonstration. */

            local -= 100;
            /*  ^ -= = subtract-assign operator.
                  local -= 100  is exactly the same as  local = local - 100.
                  Subtracts 100 from the thread's PRIVATE copy of the balance.
                  This step is safe – we are only touching our own stack variable.
                  ── MODIFY STEP (step 2 of 3 in the race) ───────────────────── */

            balance = local;
            /*  ^ Write the modified local value BACK to the shared global.
                  This is the most dangerous step: if two threads computed
                  "1000 - 100 = 900" and both now write 900, only ONE
                  withdrawal is reflected even though TWO happened.
                  The second write silently overwrites the first.
                  ── WRITE STEP (step 3 of 3, where data is lost) ────────────── */

            fflush(stdout);
            /*  ^ fflush() = "flush" the output buffer immediately.
                  stdout   = the standard output stream (the terminal).
                  printf() does not always write directly to the screen;
                  it first writes to a BUFFER (a memory region) for performance.
                  The buffer is normally flushed only when full or when \n appears.
                  With multiple threads printing simultaneously, unflushed output
                  can appear out of order or not at all.
                  fflush(stdout) forces everything in the buffer to the screen now. */

            printf("  [Run %d][T%d] balance = %d\n", run, tid, balance);
            /*  ^ Print a log entry showing which run, which thread, and
                  what value that thread sees in 'balance' after its write.
                  [Run %d] – 1st %d is replaced by 'run' (the loop counter).
                  [T%d]    – 2nd %d is replaced by 'tid' (the thread ID).
                  balance = %d – 3rd %d is replaced by current 'balance'.
                  Note: the 'balance' printed here may already have been
                  overwritten again by another thread between line "balance=local"
                  and this printf – illustrating how chaotic the race is. */
        }
        /* ^ Closing brace of #pragma omp parallel block.
             When every thread reaches this brace, the OpenMP runtime waits
             for ALL threads to finish (an implicit barrier), then JOINS them
             back into one single thread.  Only the main (master) thread
             continues past this point. */

        printf("  [Run %d] Final: %d  (expected 600)\n\n", run, balance);
        /*  ^ Printed AFTER the parallel region ends (only one thread here).
              Shows the final balance for this run.
              Almost always NOT 600 – the race condition corrupted the value. */
    }
    /* ^ Closing brace of the for loop. Increments 'run' and checks condition. */

    return 0;
    /*  ^ Return the integer 0 to the operating system.
          0 = conventional exit code for "program finished successfully".
          The OS (Linux shell, Windows cmd) can check this value with $? or %ERRORLEVEL%. */
}

/*
 * WHY THE BALANCE IS WRONG – race condition explained with a timeline:
 *
 *   Time | Thread 0             | Thread 1
 *   -----+----------------------+---------------------
 *    t1  | local = balance(1000)|                      ← both read 1000
 *    t2  |                      | local = balance(1000)
 *    t3  | local -= 100  → 900  |
 *    t4  |                      | local -= 100  → 900
 *    t5  | balance = 900        |
 *    t6  |                      | balance = 900        ← T1 overwrites T0!
 *
 *   Result: balance = 900, but TWO withdrawals of 100 happened.
 *   One withdrawal is LOST. The bank loses money.
 *
 * FIX: see bank_critical.c (critical section) and bank_lock.c (explicit lock).
 */
