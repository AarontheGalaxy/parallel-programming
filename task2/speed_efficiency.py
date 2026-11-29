"""
=============================================================
Task 2 - Measuring Processor Speed and Parallel Efficiency
=============================================================

PURPOSE:
  This program demonstrates the performance difference between
  running a heavy computation SEQUENTIALLY (one core, one step
  at a time) versus running it IN PARALLEL (multiple CPU cores
  working simultaneously).

  After measuring both, we calculate two key metrics:
    - Speedup    : how many times faster the parallel version is
    - Efficiency : how well we are using each core (0-100%)

COMPUTATION CHOSEN:
  f(i) = sqrt(i) * sin(i) + cos(i)   for i = 1 to N

  This is a CPU-bound (math-heavy) task, which is the ideal
  candidate for parallelism because there is no I/O waiting,
  no shared state, and the work for each i is independent.

PARALLEL STRATEGY - Why chunk-based approach?
  A naive approach would send N individual values to p.map:
    p.map(compute_single, range(1, N+1))   # BAD
  This causes massive IPC (Inter-Process Communication) overhead:
  each of the N values must be pickled (serialized), sent to a
  worker process, and the result sent back. For N=10,000,000
  this serialization cost dominates and parallel is SLOWER than
  sequential (Speedup < 1).

  The correct approach (following the instructor's hint) is to
  divide the total work into exactly cpu_count large chunks and
  send ONE chunk per worker:
    p.map(compute, [N // cpu_count] * cpu_count)   # GOOD
  Each worker receives a single integer (chunk_size) and runs the
  entire loop INTERNALLY. Only cpu_count messages are exchanged
  instead of N messages, so IPC overhead is near zero.

IMPORTANT - Why multiprocessing and not threading?
  Python's GIL (Global Interpreter Lock) allows only ONE thread
  to execute Python bytecode at a time. So even with 8 threads,
  CPU-bound work runs serially. Multiprocessing bypasses the GIL
  by spawning SEPARATE processes, each with their own memory and
  interpreter, allowing TRUE parallel execution on multiple cores.

HOW TO RUN:
  python3 speed_efficiency.py
=============================================================
"""

import time            # time.time() gives wall-clock time in seconds
import os              # os.cpu_count() returns number of logical CPU cores
import math            # math.sqrt, math.sin, math.cos - hardware math functions
from multiprocessing import Pool  # Pool manages a pool of worker processes


# ---------------------------------------------------------------
# CONSTANT: Total number of iterations to compute across all workers
# ---------------------------------------------------------------
N = 10_000_000   # Python allows underscores in numbers for readability


# ---------------------------------------------------------------
# FUNCTION: compute(chunk_size)
#
# Receives ONE integer: how many iterations THIS worker should run.
# Performs the entire loop INTERNALLY and returns the partial sum.
#
# This is the key design decision from the instructor's hint:
#   The loop lives INSIDE the function, not in the caller.
#   p.map sends only cpu_count integers (one per worker), not N.
#   IPC overhead = sending cpu_count numbers instead of N numbers.
#   For N=10,000,000 and 8 cores: 8 messages instead of 10,000,000.
#
# Why this formula?
#   - sqrt() is a relatively expensive floating-point operation
#   - sin() and cos() involve Taylor series internally (CPU-heavy)
#   - Combining them ensures the work cannot be trivially optimized
#
# This function must be defined at MODULE level (not inside another
# function) so that multiprocessing can "pickle" (serialize) it
# and send it to worker processes.
# ---------------------------------------------------------------
def compute(chunk_size):
    """Run chunk_size iterations of the heavy math loop and return the partial sum."""
    total = 0.0
    for i in range(1, chunk_size + 1):
        total += math.sqrt(i) * math.sin(i) + math.cos(i)
    return total


# ---------------------------------------------------------------
# FUNCTION: run_sequential()
#
# Runs the full computation in a single process on a single core.
# Calls compute(N) directly - the entire N iterations in one call.
# This is the baseline (T_sequential) we compare against.
# ---------------------------------------------------------------
def run_sequential():
    """Run all N iterations sequentially on one core. Returns (elapsed_seconds, result)."""
    start = time.time()   # record start time (wall-clock)
    result = compute(N)    # run all N iterations in one go (no parallelism)
    elapsed = time.time() - start
    return elapsed, result


# ---------------------------------------------------------------
# FUNCTION: run_parallel(num_workers)
#
# Divides N into num_workers equal chunks and sends one chunk to
# each worker process. Each worker runs compute(chunk_size) on its
# own CPU core simultaneously.
#
# Following the instructor's hint:
#   chunk_size = N // num_workers
#   chunks     = [chunk_size] * num_workers
#   p.map(compute, chunks)
#
# p.map(func, iterable):
#   - Sends chunks[0] to worker 0, chunks[1] to worker 1, etc.
#   - All workers run simultaneously on different cores
#   - Waits for ALL workers to finish, then returns list of results
#   - Results are in the same order as the input list
#
# 'with Pool(...) as p:' ensures processes are cleaned up even
# if an error occurs (context manager = automatic try/finally).
#
# PARAMETER:
#   num_workers - how many CPU cores (processes) to use
# ---------------------------------------------------------------
def run_parallel(n_workers):
    """Divide work into n_workers chunks and process them in parallel."""
    chunk_size = N // n_workers          # how many iterations each worker gets
    chunks = [chunk_size] * n_workers  # list: one chunk_size per worker

    # The last worker should absorb any remainder from integer division
    # e.g. N=10_000_000, workers=3: chunks=[3_333_333, 3_333_333, 3_333_334]
    remainder = N - chunk_size * n_workers
    if remainder > 0:
        # give leftover iterations to last worker
        chunks[-1] += remainder

    start = time.time()
    with Pool(n_workers) as p:
        # p.map sends chunks[i] to worker i - only n_workers messages total
        # Each worker independently loops through its chunk_size iterations
        results = p.map(compute, chunks)
    elapsed = time.time() - start

    # combine partial sums into final result
    return elapsed, sum(results)


# ---------------------------------------------------------------
# MAIN ENTRY POINT
#
# The 'if __name__ == "__main__":' guard is REQUIRED for
# multiprocessing on Windows and macOS. Without it, each worker
# process would try to re-run the entire script and spawn more
# workers infinitely (a "fork bomb"). This guard ensures only
# the original (main) process runs the setup code below.
# ---------------------------------------------------------------
if __name__ == "__main__":

    # Detect how many logical CPU cores this machine has.
    # Logical cores = physical cores * threads per core (Hyper-Threading).
    # This is the maximum number of truly parallel processes we can run.
    cpu_count = os.cpu_count()

    print("=" * 60)
    print("  Processor Speed & Efficiency Measurement")
    print(f"  Computation: f(i) = sqrt(i)*sin(i)+cos(i)  for i=1..{N:,}")
    print(f"  Logical CPU cores available: {cpu_count}")
    print("  Parallel strategy: chunk-based (instructor hint)")
    print("=" * 60)

    # ----------------------------------------------------------
    # STEP 1: Run computation SEQUENTIALLY and record time
    # This gives us the baseline T_sequential
    # ----------------------------------------------------------
    print("\n[Step 1] Running SEQUENTIAL computation...")
    seq_time, seq_result = run_sequential()
    print(f"  Time   : {seq_time:.3f} seconds")
    print(f"  Result : {seq_result:.4f}")

    # ----------------------------------------------------------
    # STEP 2 & 3: Run IN PARALLEL with varying worker counts
    # and compare each against the sequential baseline
    # ----------------------------------------------------------
    print("\n[Step 2 & 3] Running PARALLEL computations and comparing...\n")
    print("  Workers    Time (s)       Speedup        Efficiency")
    print("  " + "-" * 52)

    for num_workers in [1, 2, 4, cpu_count]:
        if num_workers is None or num_workers < 1:
            continue

        par_time, _ = run_parallel(num_workers)

        # --------------------------------------------------
        # STEP 4: Calculate Speedup and Efficiency
        #
        # Speedup (S):
        #   S = T_sequential / T_parallel
        #   Ideal: S = num_workers (perfect linear scaling)
        #   Real:  S < num_workers due to process creation cost,
        #          OS scheduling, and the parallel speedup law
        #          (serial fraction of the program caps max speedup)
        #
        # Efficiency (E):
        #   E = (Speedup / num_workers) * 100%
        #   Ideal: E = 100% (every core fully utilized)
        #   Real:  E < 100% because of overhead
        # --------------------------------------------------
        speedup = seq_time / par_time
        efficiency = (speedup / num_workers) * 100

        print(
            f"  {num_workers:<10} {par_time:<14.3f} {speedup:<14.2f} {efficiency:.1f}%")

    print("\n[Summary] Formulas used:")
    print("  Speedup    = T_sequential / T_parallel")
    print("               -> how many times faster the parallel run is")
    print("  Efficiency = (Speedup / NumWorkers) * 100")
    print("               -> percentage of ideal speedup actually achieved")
    print("  Parallel speedup law: max speedup is limited by the serial fraction")
    print("               -> if 10% of code is serial, max speedup = 10x regardless of cores")
