/*
=============================================================
Task 5 - Attendance Tracker + Missing Number Finder
=============================================================

PART A - Attendance Tracker:
  Scenario: A teacher records attendance of 10 STUDENTS over 10 days.
            1 = Present, 0 = Absent

  2D array layout:  attendance[STUDENTS][DAYS]
    Row i = student i's record across all days
    Col j = day j's record across all students

  Tasks:
    1. Store attendance in a 2D array
    2. Count total present and total absent per student
    3. Find the longest continuous streak of absences per student
    4. Print a WARNING if any student is absent 3+ consecutive days

PART B - Missing Number (sub-task):
  An array contains 49 of the 50 integers from 1 to 50.
  Exactly one number is missing. Find it using two algorithms:
    - Method 1: Gauss sum formula  -> missing = n*(n+1)/2 - actual_sum
    - Method 2: XOR trick          -> paired values cancel, missing remains

HOW TO COMPILE:
  g++ -std=c++17 attendance.cpp -o attendance

HOW TO RUN:
  ./attendance
=============================================================
*/

#include <iostream> /* std::cout, std::cin */
#include <vector>   /* std::vector */
#include <numeric>  /* std::accumulate */
#include <string>   /* std::string */

static const int NUM_STUDENTS = 10;
static const int NUM_DAYS = 10;
static const int WARN_STREAK = 3; /* consecutive absences before warning */

/* =============================================================
   PART A: attendancePart()

   DATA MODEL:
     attendance[i][j] = 1 (present) or 0 (absent)
       i = student index (0 .. NUM_STUDENTS-1)
       j = day index     (0 .. NUM_DAYS-1)

   For each student we run a single linear scan (O(days)):
     - Count present / absent
     - Track running streak of consecutive absent days
     - If streak reaches WARN_STREAK: print warning
     - Keep the maximum streak seen
   ============================================================= */
void attendancePart()
{
  /* 2D array: 10 students x 10 days, all initialised to 0 */
  int attendance[NUM_STUDENTS][NUM_DAYS];

  std::cout << "========================================================\n";
  std::cout << "  Part A - Attendance Tracker\n";
  std::cout << "  " << NUM_STUDENTS << " students, " << NUM_DAYS << " days\n";
  std::cout << "  Enter attendance row by row (1=Present, 0=Absent)\n";
  std::cout << "========================================================\n";

  /* INPUT: read each student's attendance row */
  for (int s = 0; s < NUM_STUDENTS; ++s)
  {
    std::cout << "\n  Student " << (s + 1) << " (" << NUM_DAYS << " days): ";
    for (int d = 0; d < NUM_DAYS; ++d)
    {
      std::cin >> attendance[s][d];
    }
  }

  std::cout << "\n  Results per student:\n";
  std::cout << "  " << std::string(60, '-') << "\n";
  std::cout << "  Stu  Present  Absent  Max Streak  Warning\n";
  std::cout << "  " << std::string(60, '-') << "\n";

  /* PROCESS each student independently */
  for (int s = 0; s < NUM_STUDENTS; ++s)
  {

    /* --- Count present / absent ---
       Linear scan: O(NUM_DAYS).
       Each day is either 1 (present) or 0 (absent). */
    int totalPresent = 0;
    int totalAbsent = 0;

    for (int d = 0; d < NUM_DAYS; ++d)
    {
      if (attendance[s][d] == 1)
        ++totalPresent;
      else
        ++totalAbsent;
    }

    /* --- Find longest consecutive absence streak ---
       Algorithm: sliding counter.
         - currentStreak increments on every absent day.
         - currentStreak resets to 0 on every present day.
         - maxStreak tracks the highest currentStreak seen.
         - When currentStreak first hits WARN_STREAK, print a warning.

       Example trace for student with: 1 0 0 0 1 0 1 1 0 0
         Day 1: present  -> streak=0
         Day 2: absent   -> streak=1, max=1
         Day 3: absent   -> streak=2, max=2
         Day 4: absent   -> streak=3, max=3 -> WARNING
         Day 5: present  -> streak=0 (reset)
         Day 6: absent   -> streak=1
         Day 7: present  -> streak=0 (reset)
         Day 8: present  -> streak=0
         Day 9: absent   -> streak=1
         Day 10: absent  -> streak=2
       Result: maxStreak=3, warning on days 2-4. */
    int maxStreak = 0;
    int currentStreak = 0;
    bool warnPrinted = false;
    std::string warnMsg;

    for (int d = 0; d < NUM_DAYS; ++d)
    {
      if (attendance[s][d] == 0)
      {
        ++currentStreak;
        if (currentStreak > maxStreak)
          maxStreak = currentStreak;

        /* Trigger warning exactly once when streak first hits 3 */
        if (currentStreak == WARN_STREAK && !warnPrinted)
        {
          int startDay = d - WARN_STREAK + 2; /* 1-based */
          int endDay = d + 1;                 /* 1-based */
          warnMsg = "ABSENT days " + std::to_string(startDay) + "-" + std::to_string(endDay);
          warnPrinted = true;
        }
      }
      else
      {
        currentStreak = 0; /* present day breaks the streak */
                           /* do NOT reset warnPrinted - one warning per student */
      }
    }

    /* Print summary row for this student */
    std::cout << "  S" << (s + 1)
              << "   " << totalPresent
              << "        " << totalAbsent
              << "       " << maxStreak
              << "           " << (warnPrinted ? ("*** " + warnMsg + " ***") : "-")
              << "\n";
  }

  std::cout << "  " << std::string(60, '-') << "\n";
  std::cout << "\n  Legend: *** = absent " << WARN_STREAK
            << "+ consecutive days (warning)\n";
}

/* =============================================================
   PART B: missingNumberPart()

   SCENARIO: Array has 49 elements from 1..50; one is missing.

   METHOD 1 - Gauss Sum Formula:
     Expected sum = n*(n+1)/2 = 50*51/2 = 1275
     Actual sum   = sum of all elements in the array
     Missing      = expected_sum - actual_sum

     Why it works: the missing number is the only one not added
     to the actual sum, so the difference equals it exactly.

   METHOD 2 - XOR Trick:
     XOR properties: a^a=0 and a^0=a, commutative & associative.
     XOR all numbers 1..50: call this X
     XOR all array elements: call this Y
     X ^ Y = missing number

     Why it works: every number present in both X and Y cancels
     to 0. The missing number exists only in X, so it survives.
   ============================================================= */
void missingNumberPart()
{
  std::cout << "\n========================================================\n";
  std::cout << "  Part B - Find the Missing Number (1..50)\n";
  std::cout << "  Array has 49 elements; one number from 1-50 is missing\n";
  std::cout << "========================================================\n";

  /* 49 elements: 48 is intentionally absent */
  std::vector<int> arr = {
      1, 2, 3, 4, 5, 6, 7, 8, 9, 10,
      11, 12, 13, 14, 15, 16, 17, 18, 19, 20,
      21, 22, 23, 24, 25, 26, 27, 28, 29, 30,
      31, 32, 33, 34, 35, 36, 37, 38, 39, 40,
      41, 42, 43, 44, 45, 46, 47, 49, 50 /* 48 missing */
  };

  std::cout << "\n  Array size: " << arr.size() << " (should be 49)\n";

  /* --- Method 1: Gauss sum formula --- */
  int expectedSum = 50 * 51 / 2;
  int actualSum = std::accumulate(arr.begin(), arr.end(), 0);
  int missingSum = expectedSum - actualSum;

  std::cout << "\n  Method 1 - Gauss Sum Formula:\n";
  std::cout << "    Expected sum of 1..50  = " << expectedSum << "\n";
  std::cout << "    Actual sum of array    = " << actualSum << "\n";
  std::cout << "    Missing = " << expectedSum << " - " << actualSum
            << " = " << missingSum << "\n";

  /* --- Method 2: XOR trick --- */
  int xorResult = 0;
  for (int i = 1; i <= 50; ++i)
    xorResult ^= i; /* XOR 1..50 */
  for (int v : arr)
    xorResult ^= v; /* cancel present numbers */

  std::cout << "\n  Method 2 - XOR Trick:\n";
  std::cout << "    XOR all 1..50, then XOR all array elements.\n";
  std::cout << "    Every present number appears twice -> cancels to 0.\n";
  std::cout << "    Only the missing number remains.\n";
  std::cout << "    Missing = " << xorResult << "\n";

  /* --- Verify both agree --- */
  std::cout << "\n  Both methods agree: "
            << (missingSum == xorResult ? "YES" : "NO") << "\n";
  std::cout << "  Missing number is: " << missingSum << "\n";

  std::cout << "\n  Algorithm comparison:\n";
  std::cout << "    Sum formula: O(n) time, O(1) space, simple\n";
  std::cout << "    XOR trick  : O(n) time, O(1) space, no overflow risk\n";
  std::cout << "========================================================\n";
}

int main()
{
  attendancePart();
  missingNumberPart();
  return 0;
}
