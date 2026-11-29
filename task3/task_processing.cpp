/*
=============================================================
Task 3 - Multithreaded Task Processing System
=============================================================

PURPOSE:
  This program simulates a real-world "worker pool" pattern where
  multiple worker threads pull tasks from a shared queue and process
  them in parallel. This is the foundation of web servers, game
  engines, database systems, and any software that needs to handle
  many jobs at once.

WHAT IS A THREAD?
  A thread is the smallest unit of execution managed by the operating
  system. Multiple threads live inside the same process, sharing the
  same memory space. The OS rapidly switches between threads (context
  switching), and on multi-core CPUs, multiple threads truly run
  simultaneously on different cores.

  Thread vs Process:
    Process = independent program with its own memory
    Thread  = lightweight execution unit INSIDE a process, sharing memory
    Threads are faster to create/destroy and communicate more easily,
    but they share memory which creates the risk of race conditions.

WHAT IS A RACE CONDITION?
  A race condition occurs when two or more threads access SHARED DATA
  at the same time and at least one of them WRITES to it, without any
  coordination. The final result depends on which thread runs first -
  a "race". This produces unpredictable, hard-to-reproduce bugs.

  Example (unsafe):
    Thread 1 reads counter = 5
    Thread 2 reads counter = 5   <-- reads BEFORE Thread 1 writes back
    Thread 1 writes counter = 6
    Thread 2 writes counter = 6  <-- overwrites Thread 1's update!
    Expected: 7, Got: 6          <-- one increment was LOST

WHY IS SYNCHRONIZATION NEEDED?
  Without synchronization, threads corrupt shared data. We need
  mechanisms that force threads to take turns when accessing shared
  resources, or use operations that are guaranteed to be indivisible
  (atomic) so no partial reads/writes occur.

SYNCHRONIZATION METHODS USED (4 required):
  1. std::mutex          - mutual exclusion lock; only one thread at a time
  2. std::condition_variable - thread sleeps until a condition becomes true
  3. std::atomic<T>      - lock-free, hardware-guaranteed indivisible operations
  4. std::lock_guard     - RAII wrapper that automatically locks/unlocks a mutex

HOW TO COMPILE:
  g++ -std=c++17 -pthread task_processing.cpp -o task_processing

HOW TO RUN:
  ./task_processing
=============================================================
*/

// ---- Standard Library Headers ----
#include <iostream>        // std::cout, std::cerr - for printing to console
#include <vector>          // std::vector - dynamic array for storing threads
#include <queue>           // std::queue  - FIFO data structure for task queue
#include <thread>          // std::thread - the thread class itself
#include <mutex>           // std::mutex, std::lock_guard, std::unique_lock
#include <condition_variable> // std::condition_variable - thread sleep/wake
#include <atomic>          // std::atomic<T> - lock-free atomic operations
#include <chrono>          // std::chrono::milliseconds - time durations
#include <string>          // std::string, std::to_string
#include <sstream>         // std::ostringstream - string building
#include <cmath>           // std::sqrt - math function to simulate CPU work


// =============================================================
// DATA STRUCTURE: Task
//
// Represents one unit of work to be processed by a worker thread.
//   id       - unique identifier, used for logging output
//   workload - how much computation this task requires (1-5 units)
//              a higher workload = more sqrt() iterations = more time
// =============================================================
struct Task {
    int id;        // unique task identifier
    int workload;  // amount of simulated computation (controls loop count)
};


// =============================================================
// GLOBAL SHARED STATE
//
// These variables are shared between the MAIN thread (producer)
// and all WORKER threads (consumers). This is exactly where
// race conditions would occur without proper synchronization.
// =============================================================

// The shared task queue - main thread adds tasks, workers remove them.
// std::queue is FIFO (First In, First Out): first task added = first processed.
std::queue<Task> taskQueue;

// ---- SYNCHRONIZATION METHOD 1: std::mutex ----
// A mutex (Mutual Exclusion) is a lock. Only ONE thread can hold it at a time.
// Any other thread that tries to lock it will BLOCK (wait) until it's released.
// We use this to protect taskQueue from simultaneous access by multiple threads.
std::mutex queueMutex;

// ---- SYNCHRONIZATION METHOD 2: std::condition_variable ----
// A condition variable allows a thread to SLEEP (block) efficiently while
// waiting for a condition to become true, instead of spinning in a loop
// wasting CPU. When the condition is met, another thread "notifies" the
// sleeping thread to wake up and check again.
// Used here: worker threads sleep when the queue is empty and wake up
// when a new task is added or shutdown is requested.
std::condition_variable taskAvailable;

// ---- SYNCHRONIZATION METHOD 3: std::atomic<int> ----
// An atomic variable guarantees that read-modify-write operations (like ++)
// are INDIVISIBLE at the hardware level. No mutex needed.
// The CPU uses special atomic instructions on x86 to ensure no other
// core can interfere between the read and the write.
std::atomic<int>  completedCount{0};   // counts how many tasks have been finished
std::atomic<bool> shutdownFlag{false}; // signals workers to exit when all tasks done

// ---- SYNCHRONIZATION METHOD 4: std::lock_guard (used via printMutex) ----
// A separate mutex just for console output. Without this, multiple threads
// printing at the same time would interleave their characters and produce
// garbled output. lock_guard automatically releases the lock when it goes
// out of scope (RAII - Resource Acquisition Is Initialization).
std::mutex printMutex;


// =============================================================
// HELPER FUNCTION: safePrint
//
// Prints a message to the console in a thread-safe way.
// std::lock_guard<std::mutex> is SYNCHRONIZATION METHOD 4.
//
// lock_guard is an RAII wrapper:
//   - Constructor  : locks the mutex
//   - Destructor   : unlocks the mutex (called automatically when leaving scope)
// This guarantees the mutex is always unlocked even if an exception is thrown.
// =============================================================
void safePrint(const std::string& msg)
{
    // lock_guard locks printMutex here and unlocks it when this function returns.
    // Only one thread can be inside this function at a time.
    std::lock_guard<std::mutex> lock(printMutex);  // SYNC METHOD 4: lock_guard
    std::cout << msg << "\n";
}


// =============================================================
// WORKER THREAD FUNCTION: workerThread
//
// Each worker thread runs this function in a loop:
//   1. Lock the queue mutex
//   2. Wait (sleep) until a task is available OR shutdown is requested
//   3. Take the front task from the queue
//   4. Unlock the mutex
//   5. Process the task (outside the lock, so other workers can get tasks)
//   6. Repeat
//
// PARAMETER:
//   workerId - unique number (1, 2, 3, 4) for identification in output
//
// KEY DESIGN DECISION:
//   The mutex is held ONLY while accessing the queue (steps 1-4).
//   The actual task processing (step 5) happens WITHOUT the lock.
//   This allows multiple workers to process different tasks simultaneously.
//   If we held the lock during processing, only one worker would run at
//   a time - defeating the entire purpose of multithreading.
// =============================================================
void workerThread(int workerId)
{
    safePrint("  [Worker " + std::to_string(workerId) + "] started");

    // Each worker loops forever until told to shutdown
    while (true) {
        Task task{};  // local variable to hold the task we pick up

        // ---------------------------------------------------------
        // CRITICAL SECTION: accessing the shared taskQueue
        // We open a scope block {} so the lock is released as soon
        // as we have picked up our task (before we process it).
        // ---------------------------------------------------------
        {
            // unique_lock is like lock_guard but MORE FLEXIBLE.
            // condition_variable.wait() requires unique_lock because it
            // needs to TEMPORARILY RELEASE the lock while sleeping,
            // then re-acquire it when woken up.
            std::unique_lock<std::mutex> lock(queueMutex);  // lock the queue

            // SYNCHRONIZATION METHOD 2: condition_variable.wait()
            // This does three things atomically:
            //   a) Checks the condition: (!queue.empty() || shutdown)
            //   b) If FALSE: releases the lock and puts thread to sleep
            //   c) When notified (notify_one/notify_all): re-acquires lock, checks again
            // This is called "spurious wakeup protection" - the lambda
            // ensures we only proceed when the condition is actually true.
            taskAvailable.wait(lock, [] {
                return !taskQueue.empty() || shutdownFlag.load();
                // "Wake me up when: there is a task in the queue
                //                OR shutdown has been requested"
            });

            // After waking up, check if we should exit:
            // shutdown requested AND no remaining tasks = time to stop
            if (shutdownFlag.load() && taskQueue.empty())
                break;  // exit the while(true) loop -> thread function ends

            // Take the task at the FRONT of the queue (FIFO order)
            task = taskQueue.front();
            taskQueue.pop();  // remove it from the queue
        }
        // lock is automatically released here (unique_lock destructor)
        // ------- CRITICAL SECTION ENDS -------

        // ---------------------------------------------------------
        // TASK PROCESSING (outside the lock)
        // Simulate CPU-intensive work by computing sqrt() in a loop.
        // The number of iterations depends on task.workload (1-5),
        // making some tasks take longer than others.
        // The 'result' variable is LOCAL - no sharing, no race condition.
        // ---------------------------------------------------------
        double result = 0.0;
        for (int i = 0; i < task.workload * 10000; ++i)
            result += std::sqrt(static_cast<double>(i + 1));

        // SYNCHRONIZATION METHOD 3: atomic fetch_add
        // fetch_add(1) is equivalent to completedCount++, but ATOMIC.
        // On x86 hardware this compiles to a single atomic LOCK-prefixed
        // instruction, which cannot be interrupted between read and write.
        completedCount.fetch_add(1);

        safePrint("  [Worker " + std::to_string(workerId) +
                  "] finished Task-" + std::to_string(task.id) +
                  "  (total done: " + std::to_string(completedCount.load()) + ")");
    }

    safePrint("  [Worker " + std::to_string(workerId) + "] shutting down");
}


// =============================================================
// DEMO FUNCTION: demonstrateRaceCondition
//
// Shows what happens when two threads increment a shared variable
// WITHOUT any synchronization. The operation "++counter" looks
// like one step but is actually THREE machine instructions:
//   1. LOAD  : read counter from memory into a CPU register
//   2. ADD   : increment the register value by 1
//   3. STORE : write the register value back to memory
//
// If Thread 1 is interrupted between LOAD and STORE, Thread 2
// can read the OLD value. Both then write the same incremented
// value, effectively losing one increment. This is a DATA RACE.
// =============================================================
static int unsafeCounter = 0;  // shared variable with NO protection

void unsafeIncrement(int times)
{
    for (int i = 0; i < times; ++i)
        ++unsafeCounter;  // NOT SAFE: LOAD-ADD-STORE can be interrupted by other thread
}

void demonstrateRaceCondition()
{
    std::cout << "\n--- Race Condition Demo (NO synchronization) ---\n";
    std::cout << "  Two threads each increment a counter " << 10000000 << " times.\n";
    std::cout << "  Expected final value: " << 2 * 10000000 << "\n";

    unsafeCounter = 0;           // reset counter before the test
    const int increments = 10000000;

    // Create two threads that BOTH modify unsafeCounter without coordination
    std::thread t1(unsafeIncrement, increments);
    std::thread t2(unsafeIncrement, increments);

    // join() makes the current thread WAIT until t1 and t2 finish.
    // Without join(), we might print the result before threads are done.
    t1.join();
    t2.join();

    std::cout << "  Expected : " << 2 * increments << "\n";
    std::cout << "  Got      : " << unsafeCounter
              << "  <- may be LESS due to lost updates (race condition)\n";
}


// =============================================================
// DEMO FUNCTION: demonstrateFixedCounter
//
// Same experiment but using std::atomic<int> which guarantees
// that the read-modify-write is indivisible. The CPU's memory
// subsystem ensures no other core can read or write the same
// address between the read and write of the atomic operation.
// =============================================================
void demonstrateFixedCounter()
{
    std::cout << "\n--- Fixed Counter Demo (std::atomic - no race condition) ---\n";
    std::cout << "  Same experiment, but using std::atomic<int>.\n";

    std::atomic<int> safeCounter{0};  // atomic: hardware-guaranteed safe access
    const int increments = 10000000;

    // Lambda captures safeCounter by reference.
    // Even though two threads run simultaneously, each ++ is atomic.
    std::thread t1([&]{ for (int i = 0; i < increments; ++i) safeCounter++; });
    std::thread t2([&]{ for (int i = 0; i < increments; ++i) safeCounter++; });

    t1.join();
    t2.join();

    std::cout << "  Expected : " << 2 * increments << "\n";
    std::cout << "  Got      : " << safeCounter.load()
              << "  <- ALWAYS correct with atomic\n";
}


// =============================================================
// MAIN FUNCTION
//
// Orchestrates the entire program:
//   1. Shows race condition and fix
//   2. Creates worker threads (consumers)
//   3. Produces tasks into the shared queue (producer)
//   4. Signals shutdown and waits for all threads to finish
//
// This pattern is called the "Producer-Consumer" model:
//   Producer  = main thread (creates tasks and puts them in queue)
//   Consumer  = worker threads (take tasks from queue and process them)
//   Buffer    = the shared task queue (bounded or unbounded)
// =============================================================
int main()
{
    std::cout << "========================================================\n";
    std::cout << "  Multithreaded Task Processing System\n";
    std::cout << "  Demonstrates: threads, race conditions, 4 sync methods\n";
    std::cout << "========================================================\n";

    // ---- Part 1: Show the problem (race condition) and its fix ----
    demonstrateRaceCondition();
    demonstrateFixedCounter();

    // ---- Part 2: Full task processing system ----
    const int NUM_WORKERS = 4;   // number of parallel worker threads
    const int NUM_TASKS   = 16;  // total tasks to process

    std::cout << "\n--- Starting Task Processing System ---\n";
    std::cout << "  Workers : " << NUM_WORKERS << " threads running in parallel\n";
    std::cout << "  Tasks   : " << NUM_TASKS   << " tasks to distribute\n\n";

    // ---------------------------------------------------------
    // STEP 1: Spawn worker threads
    // Each worker thread starts running workerThread() immediately.
    // They all begin waiting on the condition_variable because
    // the queue is still empty at this point.
    // emplace_back constructs the thread directly in the vector,
    // more efficient than push_back with a temporary.
    // ---------------------------------------------------------
    std::vector<std::thread> workers;
    workers.reserve(NUM_WORKERS);  // pre-allocate vector space
    for (int i = 0; i < NUM_WORKERS; ++i)
        workers.emplace_back(workerThread, i + 1);  // pass workerId (1-indexed)

    // ---------------------------------------------------------
    // STEP 2: Produce tasks (main thread acts as producer)
    // For each task:
    //   a) Lock the mutex to safely add to the shared queue
    //   b) Unlock the mutex (lock_guard goes out of scope)
    //   c) Notify ONE sleeping worker that a task is available
    //
    // We add a small delay (30ms) between tasks to simulate
    // a real scenario where work arrives over time.
    // ---------------------------------------------------------
    for (int i = 1; i <= NUM_TASKS; ++i) {
        {
            // lock_guard locks queueMutex; unlocks at end of this block
            std::lock_guard<std::mutex> lock(queueMutex);

            // workload = (i % 5) + 1 gives values 1,2,3,4,5,1,2,3,4,5,...
            // so tasks have varying workloads, making timing more realistic
            taskQueue.push({ i, (i % 5) + 1 });
        }
        // notify_one() wakes up EXACTLY ONE thread that is waiting on
        // taskAvailable. It is more efficient than notify_all() when
        // there is only one task - no need to wake everyone.
        taskAvailable.notify_one();

        // Simulate tasks arriving over time (not all at once)
        std::this_thread::sleep_for(std::chrono::milliseconds(30));
    }

    // ---------------------------------------------------------
    // STEP 3: Signal shutdown
    // We set shutdownFlag = true and call notify_all() to wake
    // ALL workers. Each worker will then check the condition,
    // see the queue is empty AND shutdown is true, and exit.
    //
    // We lock the mutex before setting the flag to ensure
    // workers see the updated flag AFTER waking up (memory visibility).
    // ---------------------------------------------------------
    {
        std::lock_guard<std::mutex> lock(queueMutex);
        shutdownFlag.store(true);  // atomic write - all threads will see this
    }
    taskAvailable.notify_all();  // wake ALL workers so they can check and exit

    // ---------------------------------------------------------
    // STEP 4: Wait for all workers to finish
    // join() blocks until the thread's function returns.
    // We must join every thread before main() exits.
    // If we don't join, the program exits while threads are still
    // running, causing undefined behavior (crash or data corruption).
    // ---------------------------------------------------------
    for (auto& w : workers)
        w.join();  // wait for this worker to finish before moving on

    // ---- Final summary ----
    std::cout << "\n========================================================\n";
    std::cout << "  All tasks completed.\n";
    std::cout << "  Total tasks processed: " << completedCount.load() << "\n";
    std::cout << "\nSynchronization methods used in this program:\n";
    std::cout << "  1. std::mutex              - guards shared taskQueue from data races\n";
    std::cout << "  2. std::condition_variable - workers sleep when queue is empty,\n";
    std::cout << "                               wake when notified (no CPU spinning)\n";
    std::cout << "  3. std::atomic<int/bool>   - lock-free counter and shutdown flag,\n";
    std::cout << "                               hardware-guaranteed indivisible ops\n";
    std::cout << "  4. std::lock_guard         - RAII mutex wrapper, auto-unlocks\n";
    std::cout << "                               on scope exit (exception safe)\n";
    std::cout << "========================================================\n";

    return 0;  // OS reclaims all resources; all threads already joined
}
