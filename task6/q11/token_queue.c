/*
 * FILE:    token_queue.c
 * TOPIC:   Question 11 – Bank Token Queue System
 * COMPILE (Linux):  gcc -fopenmp -o token_queue token_queue.c
 * COMPILE (macOS):  gcc -Xclang -fopenmp \
 *                       -isystem $(brew --prefix libomp)/include \
 *                       -L$(brew --prefix libomp)/lib -lomp \
 *                       -o token_queue token_queue.c
 *   NOTE: -isystem prevents lint warnings from inside omp.h (Homebrew file).
 *   Every warning you saw came from inside omp.h, not from our code.
 *
 * PURPOSE: Simulate a bank queue where customers take numbered tickets.
 *   8 threads simultaneously request tokens.
 *   The lock guarantees UNIQUE sequential token numbers (1, 2, 3 … 8).
 *   Without the lock: two threads could get the same token number (race condition).
 */

#include <stdio.h>
/*  ^ #include = preprocessor directive: paste the file's contents here.
      stdio.h = "Standard Input/Output" header.
      Provides: printf() – print formatted output to the terminal. */

#include <omp.h>
/*  ^ OpenMP header. Provides:
        omp_lock_t        – lock type
        omp_init_lock()   – initialise the lock (Step 1)
        omp_set_lock()    – acquire the lock (Step 2)
        omp_unset_lock()  – release the lock (Step 3)
        omp_destroy_lock()– clean up the lock (Step 4)
        omp_get_thread_num() – get the calling thread's unique ID */


/* ── GLOBAL SHARED VARIABLES ────────────────────────────────────────────── */

int next_token = 1;
/*  ^ int        = signed 32-bit integer type.
      next_token  = variable name: the next token number to be handed out.
      = 1         = starts at 1 (first customer gets token #1).
      GLOBAL: declared outside all functions → one shared copy in memory,
      visible to all 8 threads.
      Without the lock: two threads could BOTH read next_token == 3, BOTH
      get token #3, BOTH increment to 4. Token #3 is issued TWICE and token #4
      is never issued. The lock prevents this. */

omp_lock_t token_lock;
/*  ^ omp_lock_t  = opaque OpenMP lock type (declared in <omp.h>).
      token_lock   = our name for this lock object.
      GLOBAL: accessible from both get_token() and main().
      Guards the read-and-increment of next_token so it is atomic. */


/* ── GET_TOKEN FUNCTION ──────────────────────────────────────────────────── */

int get_token(void)
/*  ^ int  = return type: this function returns an integer (the token number).
      get_token = our descriptive function name.
      void  = no parameters: caller passes nothing, function uses the globals.
      Called by each thread. Returns a UNIQUE token number thanks to the lock. */
{
    int my_token;
    /*  ^ int      = 32-bit integer.
          my_token  = LOCAL variable on this thread's stack.
                      "my" emphasises it is private to this call.
          No initialiser (=) yet – value is set inside the lock below. */

    omp_set_lock(&token_lock);
    /*  ^ omp_set_lock() = Step 2: ACQUIRE the lock (blocking).
          & = address-of operator: &token_lock gives the memory address of token_lock.
              The function needs a pointer to modify the lock object in-place.
          BEHAVIOUR:
            If lock is FREE  → this thread takes ownership and returns immediately.
            If lock is HELD  → this thread BLOCKS here until the holder releases it.
          Only ONE thread at a time proceeds past this line.
          This serialises the read-and-increment below. */

    my_token = next_token++;
    /*  ^ = (assignment operator): store the result into my_token.
          next_token++ = POST-INCREMENT operator.
              This compound expression does TWO things:
              Step A: Read the CURRENT value of next_token → this becomes
                      the value of the whole expression (stored in my_token).
              Step B: THEN add 1 to next_token.
              So if next_token is currently 5:
                my_token   = 5   (the old value)
                next_token = 6   (incremented for the next caller)
          BECAUSE we hold the lock:
            No other thread can execute this line simultaneously.
            Thread 0 gets 1 and sets next_token=2.
            Thread 3 gets 2 and sets next_token=3. Etc.
            Guaranteed: every token number is unique, no gaps, no duplicates. */

    omp_unset_lock(&token_lock);
    /*  ^ omp_unset_lock() = Step 3: RELEASE the lock.
          & = address-of: pass the address of token_lock.
          Releases ownership: the next waiting thread may now acquire it.
          We release BEFORE returning – we no longer need the lock because
          my_token is a local variable (private stack), safe to use without a lock. */

    return my_token;
    /*  ^ return = exit this function and send the value back to the caller.
          my_token = the token number we captured while holding the lock.
          The caller stores this in its own local variable 'tok'. */
}
/* ^ Closing brace of get_token(). Local variable my_token is destroyed. */


/* ── MAIN FUNCTION ──────────────────────────────────────────────────────── */

int main(void)
/*  ^ int  = return type (exit code integer).
      main  = program entry point.
      void  = no arguments. */
{
    omp_init_lock(&token_lock);
    /*  ^ omp_init_lock() = Step 1: INITIALISE the lock.
          Sets token_lock to the unlocked (free) state.
          & = address-of: pass the lock's memory address.
          Must be called once before any thread uses the lock. */

    printf("=== Bank Token Queue ===\n\n");
    /*  ^ printf() = print to stdout. Declared in <stdio.h>.
          \n\n = two newlines = blank line. */


    #pragma omp parallel num_threads(8)
    /*  ^ #pragma omp parallel = OpenMP directive: fork 8 threads.
          num_threads(8) = clause: create exactly 8 threads (IDs 0..7).
          All 8 threads execute the block { } below concurrently.
          All 8 call get_token() simultaneously; the lock inside serialises them. */
    {
        int tok = get_token();
        /*  ^ int tok = LOCAL variable on this thread's stack.
                tok     = our chosen name for the token number received.
              get_token() = call the function defined above.
                Each thread calls this. The lock inside get_token() ensures
                only one thread at a time performs the read-and-increment.
              = (assignment): store the returned unique token number in 'tok'. */

        printf("  [Thread %d] received token #%02d\n",
               omp_get_thread_num(), tok);
        /*  ^ printf() = print to the terminal.
              [Thread %d] – %d replaced by omp_get_thread_num() (0..7).
              omp_get_thread_num() = OpenMP function, returns this thread's ID.
              token #%02d – %02d = decimal integer, minimum width 2, zero-padded:
                  tok=1  prints "01", tok=8 prints "08", tok=10 prints "10".
                  The 0 prefix and width-2 keep the output aligned.
              tok = the unique token number this thread received. */
    }
    /* ^ End of parallel region. OpenMP waits for all 8 threads (implicit barrier),
         then merges them back into the main thread. */

    printf("\nTotal tokens issued: %d\n", next_token - 1);
    /*  ^ next_token - 1 = arithmetic subtraction.
          After 8 calls to get_token(), next_token == 9 (ready for the 9th customer).
          So next_token - 1 = 8 = the total number of tokens actually issued.
          - = subtraction operator. 1 = integer literal.
          Should always print "Total tokens issued: 8". */

    omp_destroy_lock(&token_lock);
    /*  ^ omp_destroy_lock() = Step 4: DESTROY the lock.
          Frees OS-level resources held by token_lock.
          Called after the parallel region (all threads done, lock no longer needed).
          & = address-of: pass the lock's memory address. */

    return 0;
    /*  ^ Return 0 to the OS = success. */
}

/*
 * SYNCHRONIZATION STRATEGY EXPLANATION (as required by the question):
 *
 * Pattern: "Fetch-and-Increment under a lock"
 *   The operation  my_token = next_token++  appears to be one step in C
 *   but compiles to THREE CPU instructions: LOAD, ADD, STORE.
 *   If two threads interleave these instructions (race condition):
 *     Thread A: LOAD next_token (gets 5)
 *     Thread B: LOAD next_token (gets 5)  ← same value!
 *     Thread A: ADD → 6, STORE 6
 *     Thread B: ADD → 6, STORE 6
 *   Both threads got token 5. Token 6 is issued twice. Token 7 never issued.
 *
 *   WITH the lock, only ONE thread at a time executes LOAD→ADD→STORE.
 *   Result: every token number from 1 to 8 is issued exactly once.
 *
 * WHY omp_lock_t RATHER THAN #pragma omp critical:
 *   Either would work. omp_lock_t is chosen here because:
 *   (a) the operation is in a separate function – critical section cannot span
 *       function call boundaries; omp_lock_t can be a global.
 *   (b) it demonstrates the full four-step lock lifecycle for the exam.
 */
