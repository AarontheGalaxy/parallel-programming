/*
 * FILE:    library.c
 * TOPIC:   Question 9 – Library Book Reservation System
 * COMPILE (Linux):  gcc -fopenmp -o library library.c
 * COMPILE (macOS):  gcc -Xclang -fopenmp \
 *                       -isystem $(brew --prefix libomp)/include \
 *                       -L$(brew --prefix libomp)/lib -lomp \
 *                       -o library library.c
 *   NOTE: -isystem prevents the linter from flagging warnings inside omp.h
 *   (Homebrew's library file). All warnings you saw came from omp.h, not us.
 *
 * PURPOSE: 5 students compete to borrow books from a library that has only 3.
 *          A lock ensures at most 3 students succeed; the other 2 are told
 *          "no books left." Without the lock, more than 3 might borrow the
 *          same last book (TOCTOU race condition).
 */

#include <stdio.h>
/*  ^ #include = preprocessor directive: paste the named file before compilation.
      stdio.h = "Standard Input/Output" header.
      Provides: printf() – print formatted text to the terminal. */

#include <omp.h>
/*  ^ OpenMP header. Provides:
        omp_lock_t        – the lock type
        omp_init_lock()   – Step 1: initialise the lock
        omp_set_lock()    – Step 2: acquire (take) the lock
        omp_unset_lock()  – Step 3: release the lock
        omp_destroy_lock()– Step 4: clean up the lock
        omp_get_thread_num() – get the calling thread's unique integer ID */


/* ── COMPILE-TIME CONSTANTS ─────────────────────────────────────────────── */

#define STUDENTS 5
/*  ^ #define = preprocessor MACRO DEFINITION.
      Syntax: #define NAME replacement_text
      The preprocessor replaces every occurrence of the token STUDENTS
      in the source code with the text 5 before the compiler runs.
      Why use a macro instead of a hardcoded number?
        → Change the scenario (e.g., 10 students) by editing ONE line only.
        → Avoids "magic numbers" scattered through the code.
      By convention: macro names are ALL_CAPS to distinguish from variables. */

#define BOOKS 3
/*  ^ Same mechanism: everywhere BOOKS appears, the preprocessor inserts 3.
      3 = the total number of books available in the library. */


/* ── GLOBAL SHARED VARIABLES ────────────────────────────────────────────── */

int available = BOOKS;
/*  ^ int       = signed 32-bit integer type.
      available  = variable name: how many books are still on the shelf.
      = BOOKS    = initialise to 3 (the preprocessor already replaced BOOKS→3).
      GLOBAL: declared outside all functions → ONE shared copy in memory,
      visible and writable by all 5 student threads.
      Must be protected by lib_lock: concurrent decrements without a lock
      could let 'available' drop to -1 (two threads each read 1, both decrement). */

omp_lock_t lib_lock;
/*  ^ omp_lock_t = opaque OpenMP lock type (declared in <omp.h>).
      lib_lock    = our chosen name for this lock (lib = library).
      GLOBAL: both main() and the parallel block need access.
      Guards the 'available' counter: only the thread holding lib_lock
      may check and change 'available'. */


/* ── MAIN FUNCTION ──────────────────────────────────────────────────────── */

int main(void)
/*  ^ int  = return type: main returns an exit code integer to the OS.
      main  = special function name: program execution begins here.
      void  = no parameters (no command-line arguments used). */
{
    omp_init_lock(&lib_lock);
    /*  ^ omp_init_lock() = STEP 1: Initialise the lock.
          Sets lib_lock to the UNLOCKED (free) state.
          & = address-of operator: gives the memory address of lib_lock.
              The function modifies the lock in-place through this pointer.
          Must be called ONCE before any thread uses the lock.
          Undefined behaviour if you call omp_set_lock before omp_init_lock. */

    printf("=== Library Reservation System ===\n");
    /*  ^ printf() = print formatted text to stdout. Declared in <stdio.h>.
          Prints the heading for this simulation's output. \n = newline. */

    printf("Books: %d  |  Students: %d\n\n", BOOKS, STUDENTS);
    /*  ^ %d  = decimal integer format specifier.
          BOOKS (3) replaces the first %d; STUDENTS (5) replaces the second.
          \n\n = two newlines = one blank line after the heading. */


    int borrowed = 0;
    /*  ^ int      = 32-bit integer.
          borrowed  = our name: counts how many students successfully borrowed.
          = 0       = initialised to zero (no borrows yet).
          LOCAL to main() but used with the reduction clause below, which
          creates private copies in each thread and sums them at the end. */

    int failed = 0;
    /*  ^ int    = 32-bit integer.
          failed  = counts how many students failed to borrow (no books left).
          = 0     = starts at zero. */


    #pragma omp parallel num_threads(STUDENTS) reduction(+:borrowed,failed)
    /*  ^ #pragma omp parallel = OpenMP directive: fork a team of threads.
          num_threads(STUDENTS) = clause: create exactly STUDENTS (5) threads.
              Each thread represents one student trying to borrow a book.
          reduction(+:borrowed,failed) = REDUCTION CLAUSE – very important:
              +         = the combining operation is addition.
              borrowed  = the variable to reduce.
              failed    = another variable to reduce.
              WHAT IT DOES:
                Step 1: OpenMP creates a PRIVATE copy of 'borrowed' and 'failed'
                        for each thread, initialised to 0.
                Step 2: Each thread updates only its own PRIVATE copy
                        (e.g., thread 2's private borrowed++ doesn't touch
                         thread 0's private borrowed).
                Step 3: When the parallel region ends, OpenMP SUMS all private
                        copies and adds the total to the original shared variable.
              WHY: Without reduction, multiple threads doing borrowed++ would
                   itself be a race condition (read-modify-write on shared int).
                   The reduction clause eliminates that race automatically. */
    {
        int sid = omp_get_thread_num() + 1;
        /*  ^ int sid = LOCAL variable: this thread's student ID (1-based).
                omp_get_thread_num() = returns the thread's 0-based ID (0..4).
                Declared in <omp.h>.
                + 1 = we add 1 to get IDs 1..5 instead of 0..4.
                      "Student 1" feels more natural than "Student 0" in output.
                = (assignment): store the result in sid. */

        omp_set_lock(&lib_lock);
        /*  ^ omp_set_lock() = STEP 2: Acquire the lock.
              If the lock is FREE  → this thread takes it and continues.
              If the lock is HELD  → this thread BLOCKS (waits here, doing nothing)
                                    until the holder calls omp_unset_lock.
              &lib_lock = address of lib_lock (pointer required by the API).
              WHY WE LOCK HERE: the next two lines together form a
              CHECK-THEN-ACT sequence:
                  check:  if (available > 0)
                  act:    available--
              If we did not lock, two threads could BOTH pass the check
              (both see available == 1), BOTH decrement, and available would
              drop to -1 → impossible phantom book lent out (TOCTOU race). */

        if (available > 0)
        /*  ^ if = conditional statement: execute the next block only when true.
              available > 0  = condition: is there at least one book left?
              >  = greater-than comparison operator.
              0  = the integer zero.
              Returns 1 (true) if available is 1, 2, or 3.
              Returns 0 (false) if available is 0.
              SAFE to check here because we hold lib_lock: no other thread
              can change 'available' between this check and the decrement below. */
        {
            available--;
            /*  ^ -- = post-decrement operator: subtract 1 from available.
                  available-- is equivalent to  available = available - 1.
                  Removes one book from the shelf (this student is borrowing it).
                  SAFE: we hold the lock, so this decrement is atomic from
                  every other thread's perspective. */

            printf("  [Student %d] BORROWED  -- books remaining: %d\n",
                   sid, available);
            /*  ^ Print a success message showing which student borrowed
                  and how many books are left after this borrow.
                  [Student %d] – replaced by 'sid' (student ID, e.g., 3).
                  books remaining: %d – replaced by 'available' (e.g., 2). */

            borrowed++;
            /*  ^ ++ = post-increment: add 1 to this thread's PRIVATE copy of 'borrowed'.
                  (Remember: reduction clause gave each thread its own private copy.)
                  This counts one successful borrow for this thread. */
        }
        else
        /*  ^ else = the alternative branch: runs when  if (available > 0)  was FALSE.
              Meaning: available == 0, no books left. */
        {
            printf("  [Student %d] FAILED    -- no books left\n", sid);
            /*  ^ Print a failure message showing which student was turned away. */

            failed++;
            /*  ^ Add 1 to this thread's PRIVATE copy of 'failed'.
                  Counts one failed attempt for this thread. */
        }

        omp_unset_lock(&lib_lock);
        /*  ^ omp_unset_lock() = STEP 3: Release the lock.
              &lib_lock = address of lib_lock (pointer required by the API).
              Releases ownership: another waiting thread may now acquire it.
              CRITICAL: ALWAYS call omp_unset_lock after omp_set_lock.
              Even the FAILED student must release the lock (it still held it
              during the else block). Forgetting to release → DEADLOCK:
              all remaining threads wait forever → program never finishes. */

    }
    /* ^ End of parallel region. The OpenMP runtime:
         1. Waits for ALL 5 threads to finish (implicit barrier).
         2. Sums up all private copies of 'borrowed' and 'failed' (reduction).
         3. Merges all threads back into the main thread.
         After this brace, only the main thread runs. */


    printf("\n--- Summary ---\n");
    /*  ^ \n = blank line before the summary. Literal "--- Summary ---". */

    printf("Borrowed : %d\n", borrowed);
    /*  ^ borrowed now contains the fully reduced total (sum of all threads' private copies).
          Expected: 3 (only 3 books were available). */

    printf("Failed   : %d\n", failed);
    /*  ^ failed = STUDENTS - borrowed = 5 - 3 = 2. */

    printf("Remaining: %d\n", available);
    /*  ^ available = global variable, should be 0 after 3 successful borrows. */

    omp_destroy_lock(&lib_lock);
    /*  ^ omp_destroy_lock() = STEP 4: Destroy / clean up the lock.
          Frees OS-level resources (memory, kernel handles) allocated for lib_lock.
          Must be called AFTER all threads are done (we are outside the parallel
          region, so all threads have finished and released the lock).
          After destroy: lib_lock must not be used again without re-initialising. */

    return 0;
    /*  ^ Return 0 to the OS = success. */
}

/*
 * TOCTOU RACE (what this lock prevents):
 *   TOCTOU = "Time-Of-Check Time-Of-Use"
 *   Without the lock, thread A and thread B could both see available == 1,
 *   both pass the if-check, both decrement, leaving available = -1.
 *   The lock makes CHECK + ACT one indivisible (atomic) operation.
 */
