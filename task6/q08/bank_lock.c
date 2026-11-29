/*
 * FILE:    bank_lock.c
 * TOPIC:   Question 8 – Banking System using omp_lock_t (explicit lock)
 * COMPILE (Linux):  gcc -fopenmp -o bank_lock bank_lock.c
 * COMPILE (macOS):  gcc -Xclang -fopenmp \
 *                       -isystem $(brew --prefix libomp)/include \
 *                       -L$(brew --prefix libomp)/lib -lomp \
 *                       -o bank_lock bank_lock.c
 *   NOTE: -isystem (not -I) prevents lint warnings from inside omp.h.
 *   Warnings you saw in the linter all came from the Homebrew omp.h file,
 *   not from any code we wrote.
 *
 * PURPOSE: Same banking scenario as bank_critical.c but uses a manually
 *          managed omp_lock_t instead of #pragma omp critical.
 *          Demonstrates all 4 lifecycle steps: INIT → ACQUIRE → RELEASE → DESTROY.
 */

#include <stdio.h>
/*  ^ #include = preprocessor directive: paste the named file's contents here
      before the compiler sees our code.
      stdio.h = "Standard Input/Output" header.
      Declares: printf() – print formatted text to stdout (the terminal).
      Without this line: "implicit declaration of printf" → compile error. */

#include <omp.h>
/*  ^ OpenMP header.
      Declares the omp_lock_t type and all lock management functions:
        omp_init_lock()    – set up the lock (Step 1)
        omp_set_lock()     – acquire / take the lock (Step 2)
        omp_unset_lock()   – release the lock (Step 3)
        omp_destroy_lock() – free lock resources (Step 4)
      Also declares omp_get_thread_num() used below. */


/* ── GLOBAL SHARED VARIABLES ────────────────────────────────────────────── */

int balance = 1000;
/*  ^ int    = signed 32-bit integer data type.
      balance = variable name representing the bank account balance.
      = 1000  = initial value ($1000 starting balance).
      GLOBAL: declared outside all functions → stored in the DATA SEGMENT,
      one shared copy in memory visible to all threads.
      We must protect all accesses with the lock below. */

omp_lock_t bank_lock;
/*  ^ omp_lock_t = an OPAQUE TYPE declared in <omp.h>.
        "Opaque" means we treat it as a black box – we do not need to know
        what is inside (it might be a system mutex handle, a spin-lock integer,
        or something OS-specific). We only interact with it via the 4 API functions.
      bank_lock = our chosen name for this lock object.
      GLOBAL: declared outside all functions so both main() and withdraw()
              can access it without passing it as an argument.
      Starts uninitialised – omp_init_lock() below sets it up. */


/* ── WITHDRAW FUNCTION ───────────────────────────────────────────────────── */

void withdraw(int tid, int amount)
/*  ^ void   = return type: this function returns NOTHING to its caller.
      withdraw = our chosen function name (describes what the function does).
      int tid  = PARAMETER 1: the calling thread's integer ID (for logging).
                 int = 32-bit integer type; tid = parameter name (chosen by us).
                 Parameters are LOCAL variables: each call gets its own copy.
      int amount = PARAMETER 2: how much money to withdraw (e.g., 100).
      This function is called by each thread inside the parallel region. */
{
    omp_set_lock(&bank_lock);
    /*  ^ omp_set_lock() = Step 2 of the lock lifecycle: ACQUIRE the lock.
          Declared in <omp.h>.
          & = address-of operator: &bank_lock gives the MEMORY ADDRESS of bank_lock.
              The function needs a pointer (address) so it can modify the lock
              object in-place. Without &, we would pass a copy, and the function
              could not update the original.
          BEHAVIOUR:
            If the lock is FREE:  this thread takes ownership and returns immediately.
            If the lock is HELD:  this thread BLOCKS here (waits, doing nothing)
                                  until the holder calls omp_unset_lock.
          Only ONE thread at a time can be past this line and before omp_unset_lock.
          This is the MUTUAL EXCLUSION guarantee. */

    int prev = balance;
    /*  ^ int prev = LOCAL variable on this thread's stack. Private to this call.
          balance   = the GLOBAL shared variable.
          We are SAFE to read balance here because we hold the lock – no other
          thread can be simultaneously modifying balance (they are all blocked
          at omp_set_lock above).
          prev stores the "before" value for the transaction log. */

    balance -= amount;
    /*  ^ -= = subtract-assign: balance = balance - amount.
          amount = the parameter passed in (100 for all threads here).
          SAFE: we hold the lock, so no interleaving with other threads.
          This is the actual withdrawal operation. */

    printf("  [T%d] %d -> %d  (withdrew %d)\n", tid, prev, balance, amount);
    /*  ^ Prints a transaction record:
            [T%d]    – 1st %d replaced by tid (thread ID, e.g., T2).
            %d ->    – 2nd %d replaced by prev (balance before, e.g., 900).
            %d       – 3rd %d replaced by balance (balance after, e.g., 800).
            (withdrew %d) – 4th %d replaced by amount (100).
          \n = newline: move to the next line. */

    omp_unset_lock(&bank_lock);
    /*  ^ omp_unset_lock() = Step 3 of the lock lifecycle: RELEASE the lock.
          & = address-of: pass the address of bank_lock (same as in omp_set_lock).
          Releases ownership: the OpenMP runtime picks one waiting thread
          (if any) and allows it to acquire the lock.
          CRITICAL: ALWAYS release every lock you acquire. If you forget this
          call, all other threads block at omp_set_lock forever → DEADLOCK.
          (The program hangs and must be killed with Ctrl+C.) */
}
/* ^ Closing brace of withdraw(). Function ends; local variables (prev) are destroyed. */


/* ── MAIN FUNCTION ──────────────────────────────────────────────────────── */

int main(void)
/*  ^ int  = return type (exit code returned to the OS).
      main  = program entry point – execution starts here.
      void  = no command-line arguments. */
{
    omp_init_lock(&bank_lock);
    /*  ^ omp_init_lock() = Step 1 of the lock lifecycle: INITIALISE the lock.
          Must be called EXACTLY ONCE before any thread uses the lock.
          Sets the lock to the UNLOCKED (free) state.
          & = address-of: pass bank_lock's memory address to the function.
          Calling omp_set_lock on an uninitialised lock = undefined behaviour
          (crash, wrong result, or silent data corruption – anything can happen). */

    printf("=== Banking System: omp_lock_t ===\n");
    /*  ^ printf() = print formatted text to stdout. Declared in <stdio.h>.
          Literal string between " " is printed as-is. \n = newline. */

    printf("Initial balance: %d\n\n", balance);
    /*  ^ %d = decimal integer format specifier, replaced by 'balance' (1000).
          \n\n = two newlines = one blank line separator. */


    #pragma omp parallel num_threads(4)
    /*  ^ #pragma omp parallel = OpenMP compiler directive: fork 4 threads.
          num_threads(4) = clause: create exactly 4 threads (IDs: 0, 1, 2, 3).
          All 4 threads execute the statement that immediately follows. */

        withdraw(omp_get_thread_num(), 100);
        /*  ^ No braces { } needed when the parallel body is a SINGLE statement.
              Each of the 4 threads calls withdraw() with its own thread ID and
              the withdrawal amount 100.
              omp_get_thread_num() = returns this thread's unique integer ID (0–3).
                  Declared in <omp.h>. Returns 0 for thread 0, 1 for thread 1, etc.
              100 = the amount argument (each customer withdraws $100).
              withdraw() internally acquires the lock → does the work → releases.
              Because of the lock, only one call to withdraw() runs at a time. */

    /* (no braces → the parallel region ends after the single statement above) */

    printf("\nFinal balance: %d\n", balance);
    /*  ^ Printed AFTER all 4 threads have finished (the parallel region is over,
          so we are back to one thread: the main thread).
          \n at the start adds a blank line before this message.
          balance should always be 600 thanks to the lock. */

    omp_destroy_lock(&bank_lock);
    /*  ^ omp_destroy_lock() = Step 4 of the lock lifecycle: DESTROY the lock.
          Frees any operating-system resources (kernel mutex handles, memory)
          held by the lock object.
          & = address-of: pass the address of bank_lock.
          Must be called AFTER all threads are done (outside the parallel region).
          After destroy, the lock MUST NOT be used again without re-initialising.
          Forgetting destroy = resource leak (small but bad practice). */

    return 0;
    /*  ^ Return exit code 0 to the OS = "program finished successfully". */
}

/*
 * LOCK LIFECYCLE SUMMARY (all four steps must happen in order):
 *
 *   1. omp_init_lock(&bank_lock)    – create/initialise (once, before threads)
 *   2. omp_set_lock(&bank_lock)     – acquire/lock   (blocks until free)
 *   3. omp_unset_lock(&bank_lock)   – release/unlock (inside withdraw())
 *   4. omp_destroy_lock(&bank_lock) – cleanup        (once, after threads)
 *
 * COMPARISON: omp_lock_t vs #pragma omp critical
 *   #pragma omp critical – simpler, automatic, but:
 *     • Cannot span function boundaries (lock must be in one block).
 *     • All unnamed critical sections share ONE global lock → potential bottleneck.
 *   omp_lock_t – more explicit, but:
 *     • Can be passed to helper functions (like withdraw() here).
 *     • Multiple independent named locks for fine-grained concurrency control.
 *     • Programmer controls exactly where acquire and release happen.
 */
