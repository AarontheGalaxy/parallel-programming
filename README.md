# Parallel Programming

Coursework from my Parallel Programming class (2nd semester, BSc Software Engineering). The repo covers multithreading in C, C++ and Python, from basic thread creation up to synchronization, deadlocks and a small game engine simulation.

## Contents

| Folder | Topic | Language |
|---|---|---|
| `task2` | Measuring processor speed and parallel efficiency with a process pool | Python |
| `task3` | Multithreaded task processing system with a shared task queue (`std::thread`, `std::mutex`, `std::condition_variable`, `std::atomic`) | C++17 |
| `task4` | Student data management system showing `struct`, `union` and `enum` with real memory layout | C |
| `task5` | Attendance tracker with absence streak detection, plus a missing number finder (Gauss sum and XOR) | C++17 |
| `task6/q06` | Banking system race condition | C, OpenMP |
| `task6/q07` | Fixing the race with `#pragma omp critical` | C, OpenMP |
| `task6/q08` | Fixing the race with `omp_lock_t` | C, OpenMP |
| `task6/q09` | Library book reservation system | C, OpenMP |
| `task6/q10` | Three phase pipeline synchronized with barriers | C, OpenMP |
| `task6/q11` | Bank token queue system | C, OpenMP |
| `task6/q12` | Deadlock demonstration | C, OpenMP |
| `task6/q13` | Deadlock prevention with lock ordering | C, OpenMP |
| `task6/q14` | Mini game engine: five subsystems running in parallel, frame by frame | C, OpenMP |

## Building

C with OpenMP (Linux, GCC):

```bash
gcc -fopenmp -o bank_critical task6/q07/bank_critical.c
./bank_critical
```

On macOS install `libomp` with Homebrew first:

```bash
brew install libomp
clang -Xpreprocessor -fopenmp -isystem $(brew --prefix libomp)/include -L$(brew --prefix libomp)/lib -lomp -o bank_critical task6/q07/bank_critical.c
```

C++:

```bash
g++ -std=c++17 -pthread -o task_processing task3/task_processing.cpp
```

C (task4):

```bash
gcc -o student_management task4/student_management.c
```

Python:

```bash
python3 task2/speed_efficiency.py
```
