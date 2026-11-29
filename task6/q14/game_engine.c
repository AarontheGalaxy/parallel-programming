/*
 * FILE:    game_engine.c
 * TOPIC:   Question 14 – Mini Game Engine Simulation
 * COMPILE (Linux):  gcc -fopenmp -o game_engine game_engine.c
 * COMPILE (macOS):  gcc -Xclang -fopenmp \
 *                       -isystem $(brew --prefix libomp)/include \
 *                       -L$(brew --prefix libomp)/lib -lomp \
 *                       -o game_engine game_engine.c
 *   NOTE: -isystem suppresses lint warnings from inside omp.h (Homebrew).
 *   Our code has zero lint warnings; all previous warnings came from omp.h.
 *
 * PURPOSE: Simulate a game engine running 5 subsystems in parallel for 5 frames.
 *   Thread 0 → Player Movement
 *   Thread 1 → Physics Engine
 *   Thread 2 → AI System
 *   Thread 3 → Networking
 *   Thread 4 → Score Manager
 *
 *   A barrier at the end of each frame ensures ALL subsystems finish
 *   Frame N before ANY subsystem starts Frame N+1. This mirrors how real
 *   game engines (Unity, Unreal, PUBG, Fortnite, GTA) synchronize threads.
 */

#include <stdio.h>
/*  ^ #include = preprocessor directive: paste the file's contents before compiling.
      stdio.h = "Standard Input/Output" – declares printf() for terminal output. */

#include <omp.h>
/*  ^ OpenMP header. Enables all #pragma omp directives and declares
      omp_get_thread_num() used to find out which thread is running. */

#ifdef _WIN32
/*  ^ #ifdef _WIN32 = "if the macro _WIN32 is defined."
      _WIN32 is automatically set by the compiler on Windows (32 or 64-bit).
      Code between #ifdef and #else is compiled ONLY on Windows. */

  #include <windows.h>
  /*  ^ Windows API header: declares Sleep() and the DWORD type.
        DWORD = "Double WORD" = unsigned 32-bit integer (Windows-specific). */

  #define usleep(us) Sleep((DWORD)((us) / 1000))
  /*  ^ #define = preprocessor macro: replace every usleep(us) with Sleep(…).
        Linux/macOS usleep takes MICROSECONDS; Windows Sleep takes MILLISECONDS.
        /1000 converts microseconds → milliseconds.
        (DWORD) = cast the result to Windows unsigned 32-bit integer. */

#else
  #include <unistd.h>
  /*  ^ POSIX header (Linux/macOS): declares usleep(microseconds). */
#endif
/*  ^ #endif = closes the #ifdef _WIN32 conditional block. */


/* ── COMPILE-TIME CONSTANTS ─────────────────────────────────────────────── */

#define THREADS 5
/*  ^ #define = preprocessor macro: replace THREADS with 5 everywhere.
      5 = one thread per game subsystem (Player, Physics, AI, Net, Score).
      Using a macro: if the requirement changes to 6 subsystems, we edit
      one line and all occurrences automatically update. */

#define FRAMES 5
/*  ^ Replace FRAMES with 5 everywhere.
      5 = the number of game frames to simulate.
      A "frame" = one complete update cycle of the game loop
      (typically 16.7 ms for 60 FPS in a real game). */


/* ── GLOBAL READ-ONLY DATA ──────────────────────────────────────────────── */

const char *subsystem[] = {
/*  ^ const = CONSTANT qualifier: the data pointed to by these pointers cannot
              be modified. The strings are read-only (stored in the text segment).
      char  = character type: each element of a C string is a char (1 byte).
      *     = pointer: a char* points to the first character of a string.
      subsystem = our array name.
      []    = array declaration: size is inferred from the number of initialisers.
              We have 5 strings → size 5. Elements are indexed 0..4.
      =     = initialise with the list below.
      {     = start of the initialiser list. */

    "Player Movement",
    /*  ^ subsystem[0] = the string "Player Movement".
          Index 0 → Thread 0 is responsible for Player Movement.
          In PUBG/Fortnite: reads gamepad/keyboard input, updates position
          and velocity of the player character each frame. */

    "Physics Engine ",
    /*  ^ subsystem[1] = Thread 1 → Physics Engine.
          Handles collision detection (are objects touching?), rigid-body
          dynamics (forces, gravity, friction), and vehicle physics. */

    "AI System      ",
    /*  ^ subsystem[2] = Thread 2 → AI System.
          Runs enemy bot pathfinding (A*, NavMesh), behaviour trees
          (patrol/chase/shoot decisions), and perception (line of sight). */

    "Networking     ",
    /*  ^ subsystem[3] = Thread 3 → Networking.
          Sends compressed game-state snapshots to the server, receives
          authoritative world updates, applies client-side prediction. */

    "Score Manager  ",
    /*  ^ subsystem[4] = Thread 4 → Score Manager.
          Checks kill/objective conditions, updates the scoreboard,
          triggers achievement checks, logs telemetry. */
};
/*  ^ } = end of the initialiser list.
      ; = statement terminator: ends the variable declaration. */


/* ── MAIN FUNCTION ──────────────────────────────────────────────────────── */

int main(void)
/*  ^ int  = return type: main() returns an integer exit code to the OS.
      main  = every C program starts executing here.
      void  = no command-line arguments. */
{
    printf("================================\n");
    printf("  MINI GAME ENGINE SIMULATION  \n");
    printf("  Threads: %d  |  Frames: %d    \n", THREADS, FRAMES);
    /*  ^ printf() = print formatted text to stdout. Declared in <stdio.h>.
          %d = decimal integer format specifier.
          THREADS (5) replaces the first %d; FRAMES (5) replaces the second.
          \n = newline character at the end of each line. */
    printf("================================\n\n");
    /*  ^ \n\n = two newlines = blank line after the header box. */


    #pragma omp parallel num_threads(THREADS)
    /*  ^ #pragma omp parallel = OpenMP compiler directive: fork threads.
          Starts a PARALLEL REGION: all threads execute the { } block concurrently.
          num_threads(THREADS) = clause: create exactly THREADS (5) threads.
          Thread IDs: 0, 1, 2, 3, 4 (one per subsystem). */
    {
        int tid = omp_get_thread_num();
        /*  ^ int = 32-bit integer type.
              tid = our name for "thread id" – the subsystem index.
              omp_get_thread_num() = OpenMP API function (from <omp.h>):
                  returns the unique integer ID of this thread (0..4).
              = (assignment): store the returned value in tid.
              LOCAL variable: each thread has its own private copy on its stack.
              subsystem[tid] uses tid as an index → each thread has its name. */

        for (int frame = 1; frame <= FRAMES; frame++)
        /*  ^ for = counted loop structure:
                for (initialiser ; condition ; update) { body }
              int frame = 1  → create a local integer 'frame', start at 1.
              frame <= FRAMES → loop WHILE frame is ≤ 5 (runs 5 times).
              frame++         → after each iteration, increment frame by 1.
              ++ = post-increment operator: adds 1 to frame.
              Each iteration represents one game frame (update cycle).
              All 5 threads run this loop; the barrier inside keeps them in step. */
        {
            printf("  [Frame %d][T%d %s] running\n",
                   frame, tid, subsystem[tid]);
            /*  ^ Print: frame number, thread ID, subsystem name.
                  [Frame %d] – 1st %d: replaced by 'frame' (1..5).
                  [T%d       – 2nd %d: replaced by 'tid' (0..4).
                  %s]        – %s = string specifier: replaced by subsystem[tid].
                  subsystem[tid] = array element access:
                      [] = subscript/index operator.
                      subsystem[0] = "Player Movement", subsystem[2] = "AI System", etc.
                  running = literal text: this subsystem has started Frame N work. */

            usleep(50000 + tid * 10000);
            /*  ^ usleep() = suspend this thread for a number of MICROSECONDS.
                  (1 second = 1,000,000 microseconds = 1,000 milliseconds)
                  50000 + tid * 10000 = arithmetic expression:
                      * = multiplication (higher precedence than +, evaluated first).
                      + = addition.
                      tid=0 → 50000 + 0*10000 = 50000 µs = 50 ms  (Player Movement)
                      tid=1 → 50000 + 1*10000 = 60000 µs = 60 ms  (Physics Engine)
                      tid=2 → 50000 + 2*10000 = 70000 µs = 70 ms  (AI System)
                      tid=3 → 50000 + 3*10000 = 80000 µs = 80 ms  (Networking)
                      tid=4 → 50000 + 4*10000 = 90000 µs = 90 ms  (Score Manager)
                  PURPOSE: simulate different computational costs per subsystem.
                  Makes the barrier effect clearly visible (fast threads wait
                  for the slowest one before Frame N+1 starts). */

            printf("  [Frame %d][T%d %s] done\n",
                   frame, tid, subsystem[tid]);
            /*  ^ Same format as "running" above but says "done".
                  Signals that this subsystem has completed its Frame N work. */


            #pragma omp barrier
            /*  ^ #pragma omp barrier = FRAME BOUNDARY SYNCHRONISATION.
                  This is the most important line in this program.
                  WHAT IT DOES:
                    All 5 threads stop at this line and wait.
                    When the LAST (slowest) thread arrives here, the barrier
                    RELEASES all 5 threads to continue together.
                  WHY IT IS NECESSARY:
                    Without barrier: Thread 0 (50 ms/frame) would start Frame 2
                    while Thread 4 (90 ms/frame) is still on Frame 1.
                    Physics of Frame 2 would run before AI bots of Frame 1 finished
                    → wrong game state → visual glitches, incorrect scores, crashes.
                  REAL GAME ENGINE ANALOGY:
                    Unity uses a job scheduler with dependencies.
                    Unreal Engine uses a TaskGraph where tasks declare their
                    dependencies explicitly (same principle, more sophisticated tool).
                  NOTE ON CORRECT USAGE:
                    ALL 5 threads must reach this barrier on every iteration.
                    If any thread were to skip this line (e.g., early break),
                    the other 4 would wait forever → DEADLOCK. */


            #pragma omp single
            /*  ^ #pragma omp single = exactly ONE thread executes the next statement.
                  Whichever of the 5 threads arrives at this directive first
                  executes the printf below. The other 4 threads SKIP it.
                  Why: print "Frame N complete" exactly once, not 5 times.
                  IMPLICIT BARRIER at the end of single:
                    The 4 threads that skipped wait here until the 1 thread
                    that ran the printf finishes. Then ALL 5 advance together
                    to the next loop iteration (frame + 1).
                  This implicit barrier ensures threads don't start frame+1
                  before the banner has been printed. */
            printf("\n  >>> Frame %d complete <<<\n\n", frame);
            /*  ^ Print the "frame complete" banner after ALL subsystems finish.
                  \n at start = blank line before the banner.
                  \n\n at end = blank line after the banner.
                  frame = the loop counter (1..5); %d replaces it. */

        }
        /* ^ Closing brace of the for loop.
             frame++ executes, condition checked, next iteration begins (or loop ends). */

    }
    /* ^ Closing brace of the parallel region.
         OpenMP runtime:
           1. Waits for all 5 threads to complete all 5 frames (implicit barrier).
           2. Joins (merges) all threads back into the single main thread.
         Execution continues below on the main thread only. */

    printf("================================\n");
    printf("  Frames rendered: %d            \n", FRAMES);
    /*  ^ Print the final summary. %d replaced by FRAMES (5). */
    printf("================================\n");

    return 0;
    /*  ^ Return 0 to the OS = program finished successfully. */
}

/*
 * THREAD ARCHITECTURE DIAGRAM:
 *
 *   main thread
 *       │
 *       ├──── Thread 0: Player Movement ──[work]──[barrier]──[work]──[barrier]──...
 *       ├──── Thread 1: Physics Engine  ──[work]──[barrier]──[work]──[barrier]──...
 *       ├──── Thread 2: AI System       ──[work]──[barrier]──[work]──[barrier]──...
 *       ├──── Thread 3: Networking      ──[work]──[barrier]──[work]──[barrier]──...
 *       └──── Thread 4: Score Manager   ──[work]──[barrier]──[work]──[barrier]──...
 *                                                     │
 *                                            ALL meet here between frames
 *                                            (slower threads cause faster ones to wait)
 *       │
 *   main thread resumes (after all 5 frames complete)
 *
 * WHY REAL GAMES USE THIS PATTERN:
 *   PUBG, Fortnite, GTA, CoD all have similar multi-threaded game loops.
 *   Physics, AI, and networking run on separate threads or thread pools.
 *   A frame fence (equivalent to our barrier) ensures CPU subsystems are
 *   all done before the GPU begins rendering the next frame.
 */
