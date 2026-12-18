/*
=================================================================================
Task 4 - Student Data Management System
Language: C  (as specifically required by the instructor)
=================================================================================

TABLE OF CONTENTS

  SECTION                          LINE RANGE       WHAT IT DOES
  ------------------------------ ---------------  ------------------------------
  1) Libraries (#include)          141-147        printf/scanf, string, bool, exit
  2) Macro (#define MAX_STUDENTS)  154            Max number of students constant
  3) enum Day                      171-180        Days of the week (named constants)
  4) union ContactInfo             205-216        Phone OR section - SAME memory
  5) struct Student                241-255        All fields of one student record
  6) clearInputBuffer()            264-280        Flushes leftover stdin input
  7) dayName()                     292-309        enum Day -> human-readable string
  8) inputStudent()                339-446        Reads keyboard input + validates it
  9) displayStudent()              470-548        Prints the record + memory addresses
 10) showSizeComparison()          564-617        struct vs union size comparison
 11) main()                        630-673        Program entry point

  TERM                ITS MEANING (short)
  -----------------  --------------------------------------------------------
  struct             Groups different types under one name; each member has
                      its OWN separate memory address. Size = members + padding.
  union              All members SHARE the SAME memory address. Size = size of
                      the LARGEST member. Only ONE member is valid at a time.
  enum                Named integer constants (like MONDAY=1). Stored in memory
                      as a plain int (4 bytes); only improves readability.
  bool               true/false type from <stdbool.h> (C99), 1 byte.
  typedef            Gives a type a short/new name (so we write "Day" instead
                      of "enum Day" every time).
  pointer (*)        A variable that holds the memory ADDRESS of another variable.
  & (address-of)     Returns the memory address of a variable.
  -> (arrow operator) Accesses a struct/union member through a pointer.
  . (dot operator)   Accesses a struct/union member directly (not via pointer).
  cast               Explicit type conversion, e.g. (Day)day, (bool)phoneFlag.
  scanf              Reads formatted input from the keyboard; RETURNS the number
                      of items it successfully read (we usually expect 1).
  printf             Prints formatted output to the screen.
  %d %f %lld %s %p %zu  scanf/printf format specifiers (each one is explained
                      again inline, right where it is used below).
  padding             Hidden filler bytes the compiler inserts between members
                      so each member starts at an address matching its own
                      alignment requirement.
  alignment           The rule that a value's start address must be a multiple
                      of its own size (so the CPU can fetch it in one operation).
  offset              How many bytes a member sits after the start of the struct.
  sizeof              A compile-time operator; returns how many bytes a type or
                      variable occupies in memory.
  tagged union        The pattern of pairing a union with a "tag" field that
                      tells you which member is currently valid (here: usesPhone).
  stack               The fast memory region where local variables live. The
                      students[] array lives here; its size must be fixed at
                      compile time.

PURPOSE:
  This program manages a collection of student records and demonstrates three
  fundamental C language features:
    1. enum   - named integer constants for readable code
    2. union  - memory-efficient storage (fields SHARE memory)
    3. struct - grouping related variables into one data type

  All records are stored in an array of structs. For each student, the
  program:
    - Accepts input from the user via the keyboard (with validation)
    - Stores data in memory using the structures defined below
    - Prints all stored data along with MEMORY ADDRESSES
    - Shows the size difference between struct and union

WHAT IS A STRUCT?
  A struct (structure) groups multiple variables of different types under one
  name. Each member gets its OWN memory location. The total size = sum of all
  member sizes + padding bytes added by the compiler so each member sits at
  its required alignment.

  Example:
    struct Point { int x; int y; };
    sizeof(Point) = 8 bytes (4 for x + 4 for y, no padding needed)
    x and y are at DIFFERENT memory addresses.

WHAT IS A UNION?
  A union also groups variables, but ALL members share the SAME memory
  location. The size of a union = size of its LARGEST member. Only ONE member
  can hold a valid value at any given time. Writing to one member corrupts
  the others (they overlap in memory).

  Example:
    union U { int a; double b; };
    sizeof(U) = 8 bytes (size of double, the larger member)
    a and b are at the SAME memory address.

  USE CASE: When a variable can be ONE of several types (like a phone number
  OR a section code, but never both at once), a union saves memory compared
  to having both fields in a struct.

WHAT IS AN ENUM?
  An enum (enumeration) defines a set of named integer constants. Instead of
  writing "if (day == 3)" (unclear), we write "if (day == WEDNESDAY)" (clear).
  Under the hood, MONDAY=1, TUESDAY=2, etc. - they are just integers with
  human-readable names. sizeof(enum) is typically 4 bytes (same as int) on
  most platforms.

MEMORY LAYOUT AND PADDING (Student struct on a 64-bit system):
  The compiler inserts hidden "padding" bytes between members so that each
  member starts at an address that is a multiple of its own size (alignment
  requirement). This allows the CPU to fetch the value in a single memory
  operation instead of two.

  Offset  Member         Size   Notes
  ------  --------       ----   -----
    0     id             4      int, aligned to 4
    4     name[50]       50     char array, no alignment needed
   54     (padding)      2      grade (float, 4 bytes) needs offset 56
   56     grade          4      float, aligned to 4
   60     attendanceDay  4      enum = int, aligned to 4
   64     usesPhone      1      bool (_Bool), aligned to 1
   65     (padding)      7      contact (union) has long long inside ->
                                 needs 8-byte alignment -> next is offset 72
   72     contact        8      union size = largest member (long long, 8 bytes)
  ------
   80     TOTAL          bytes  (sizeof(Student) printed at runtime to confirm)

  KEY INSIGHT: the long long inside ContactInfo forces the union to have
  8-byte alignment. That means usesPhone (bool, 1 byte) at offset 64 needs
  7 padding bytes before the union can start at offset 72. This is why
  sizeof(Student) is larger than the naive sum of member sizes.

HOW TO COMPILE:
  gcc -std=c11 student_management.c -o student_management

HOW TO RUN:
  ./student_management
=================================================================================
*/

/* ---- LIBRARIES (#include) ----
   #include: a preprocessor directive; before compilation starts, it copies
   the CONTENTS of the named file directly into this file. */
#include <stdio.h>   /* Standard Input/Output library: printf() (printing) and
                        scanf() (reading from the keyboard) come from here. */
#include <string.h>  /* String (text) handling library: strlen(), strcpy(), etc. */
#include <stdbool.h> /* Introduced in C99: defines the bool, true, false
                        keywords. Without this header, C has no real boolean
                        type; you would use a plain int holding 0/1 instead. */
#include <stdlib.h>  /* exit(): ends the program cleanly when input runs out (EOF). */

/* ---- MACRO DEFINITION (#define) ----
   #define: defines a symbolic constant / macro. Before compiling, the
   compiler replaces every occurrence of "MAX_STUDENTS" in the code with "5".
   Benefit of defining it this way: if the value ever needs to change, it is
   changed in ONE place (here) instead of hunting through the whole file. */
#define MAX_STUDENTS 5 /* Maximum number of students the system can hold */

/* =================================================================================
   ENUM: Day
   =================================================================================
   Represents the day of the week a student attends class. We assign
   explicit values (1-5) so they match natural expectations (Monday = first
   day = 1).

   Without enum we would use raw integers:
     int attendanceDay = 3; // What does 3 mean? Unclear.
   With enum:
     Day attendanceDay = WEDNESDAY; // Immediately readable.

   The compiler stores a Day value as a plain int (4 bytes), but the code is
   much more readable and less error-prone.
   ================================================================================= */
typedef enum /* typedef: gives the enum type defined below the name
                 "Day", so everywhere else we can write just "Day"
                 instead of "enum Day" (see "} Day;" at the end). */
{
   MONDAY = 1,    /* value 1 - first weekday */
   TUESDAY = 2,   /* value 2 */
   WEDNESDAY = 3, /* value 3 */
   THURSDAY = 4,  /* value 4 */
   FRIDAY = 5     /* value 5 - last weekday */
} Day;            /* This gives the enum the name "Day" (thanks to typedef) */

/* =================================================================================
   UNION: ContactInfo
   =================================================================================
   A student has EITHER a phone number OR a section code, but never both at
   the same time. A union is perfect here.

   Memory layout (both members occupy the SAME 8 bytes):
   Address:  [  0  ][  1  ][  2  ][  3  ][  4  ][  5  ][  6  ][  7  ]
             |<---------- phoneNumber (long long, 8 bytes) ----------->|
             |<---------- section[8]  (char array,  8 bytes) --------->|

   If we used a STRUCT instead:
     struct ContactInfo { long long phoneNumber; char section[8]; };
     Total size = 8 + 8 = 16 bytes (each field has its own memory).
   With a UNION:
     Total size = 8 bytes (both fields share the same memory).
   Savings: 8 bytes per student. For millions of records this matters.

   The long long member (8 bytes) is the largest, so it dictates:
     1. The union size  = 8 bytes
     2. The union alignment = 8 bytes (must start at offset % 8 == 0)
   This alignment requirement is what forces extra padding in Student.
   ================================================================================= */
typedef union
{
   long long phoneNumber; /* 8 bytes: a mobile/landline phone number.
                              long long is used because phone numbers can
                              exceed a plain int's range (~2 billion). */
   char section[8];       /* 8 bytes: section code, e.g. "CS-101A"
                              (7 characters + '\0'). */
                          /* Both members start at the SAME memory address.
                             Writing phoneNumber overwrites section (and vice
                             versa) because they physically overlap in memory
                             - that is exactly what a union does. */
} ContactInfo;

/* =================================================================================
   STRUCT: Student
   =================================================================================
   Groups all information about one student. Each member gets its own
   dedicated, SEPARATE memory region.

   Actual memory layout on a 64-bit system (same as the table in the header
   comment above, summarized here):
     offset  0 : id            (int,    4 bytes)
     offset  4 : name[50]      (char[], 50 bytes)
     offset 54 : [2 padding bytes] (compiler inserts for float alignment)
     offset 56 : grade         (float,  4 bytes)
     offset 60 : attendanceDay (enum,   4 bytes)
     offset 64 : usesPhone     (bool,   1 byte)
     offset 65 : [7 padding bytes] (compiler inserts for long long alignment)
     offset 72 : contact       (union,  8 bytes)
     Total = 80 bytes

   The 'usesPhone' flag tells us which union member is currently valid. This
   is called a "tagged union" pattern in C. Using bool (from <stdbool.h>)
   instead of int is the modern C99+ practice: it expresses true/false
   intent explicitly.
   ================================================================================= */
typedef struct
{
   int id;              /* unique student ID number. Type: int (4 bytes) */
   char name[50];       /* full name; up to 49 characters plus the mandatory
                            null terminator ('\0') = 50 bytes total */
   float grade;         /* GPA or exam score (e.g. 85.5). Type: float
                            (4 bytes), used for decimal numbers */
   Day attendanceDay;   /* which weekday the student attends (uses our enum
                            type defined above) */
   bool usesPhone;      /* TAG: true = phoneNumber is the valid union
                            member, false = section is the valid member.
                            bool comes from <stdbool.h> */
   ContactInfo contact; /* the union: holds phone OR section code, never
                            both - usesPhone tells us which one is valid */
} Student;

/* =================================================================================
   HELPER FUNCTION: clearInputBuffer
   =================================================================================
   Discards all characters remaining in stdin (the keyboard input stream) up
   to and including the next newline character ('\n'). Called after a failed
   scanf so the bad input does not poison subsequent reads.
   ================================================================================= */
static void clearInputBuffer(void)
/* static: makes this function visible ONLY inside this file ("internal
   linkage" - it cannot be called from other .c files).
   void ... (void): takes no parameters, returns no value. */
{
   int c; /* holds the character just read. It is an int, NOT a char,
             because EOF (-1) may not fit safely in a char; also
             getchar() itself returns an int. */
   while ((c = getchar()) != '\n' && c != EOF)
      /* getchar(): reads ONE character from stdin and returns it. It is
         assigned to c; the loop continues as long as that character is
         NEITHER '\n' (newline) NOR EOF (end of input/file), reading and
         discarding characters each time. */
      ; /* empty loop body: all the work already happens in the condition
           above - nothing else needs to be done here. */
   if (c == EOF) { printf("\n  Input ended. Exiting.\n"); exit(0); } /* no more input: stop instead of retrying forever */
}

/* =================================================================================
   FUNCTION: dayName
   =================================================================================
   Converts a Day enum value into a human-readable string. Uses a switch
   statement that maps each enum constant to a string literal. The default
   case handles any unexpected/invalid value.

   Returns const char* because string literals are stored in read-only
   memory - 'const' signals that we will never modify this string.
   ================================================================================= */
const char *dayName(Day d) /* takes a Day enum value as its parameter */
{
   switch (d) /* switch: branches to a different case depending on 'd' */
   {
   case MONDAY: /* if d == MONDAY (i.e. 1): */
      return "Monday";
   case TUESDAY: /* if d == TUESDAY (i.e. 2): */
      return "Tuesday";
   case WEDNESDAY: /* if d == WEDNESDAY (i.e. 3): */
      return "Wednesday";
   case THURSDAY: /* if d == THURSDAY (i.e. 4): */
      return "Thursday";
   case FRIDAY: /* if d == FRIDAY (i.e. 5): */
      return "Friday";
   default: /* none of the cases above matched (safety net) */
      return "Unknown";
   }
}

/* =================================================================================
   FUNCTION: inputStudent
   =================================================================================
   Reads one student's data from the keyboard (stdin) and stores it into the
   Student struct pointed to by 's'.

   Why do we pass a POINTER (Student* s) instead of a copy?
   - We want to MODIFY the original struct sitting inside the array.
   - Passing a copy would mean changes stay in the local copy and are
     thrown away the moment the function returns.
   - Pointers also avoid copying the entire struct (80 bytes) - only an
     8-byte address is copied, saving both time and memory.

   INPUT VALIDATION:
   - scanf returns the number of items it successfully read.
   - If that value is != 1, the input was INVALID (e.g. the user typed
     "abc" instead of a number). We clear the buffer and ask again.
   - The Day enum value is also range-checked (must be 1-5) BEFORE being
     cast, so the struct never ends up holding an illegal Day value.

   scanf format specifiers used here:
     %d          : read one integer (int)
     %f          : read one decimal number (float)
     %lld        : read one long long integer (for the phone number)
     " %49[^\n]" : read up to 49 characters, stopping at newline (includes
                   spaces). The leading space skips any leftover '\n' left
                   behind by the previous scanf ("skip whitespace" first).
   ================================================================================= */
void inputStudent(Student *s, int index)
/* s     : address of the Student struct to fill in (pointer)
   index : only used to print "Student 1", "Student 2", etc. (0-based) */
{
   printf("\n--- Enter details for Student %d ---\n", index + 1);
   /* index + 1: the array is 0-based (indices 0,1,2...) but humans count
      from 1, so we display index+1 on screen. */

   /* --- Read ID (with validation) ---
      scanf returns 1 on success. If the user types something non-numeric,
      it returns 0 and leaves the BAD data sitting in the buffer. We loop
      until a valid integer is entered. */
   printf("  ID     : ");
   while (scanf("%d", &s->id) != 1)
   /* &s->id  : the memory ADDRESS of the id field (so scanf can write there).
      s->id   : "the id field of the struct that s points to" (s->id is
                shorthand for (*s).id - the arrow operator dereferences
                the pointer and accesses the member in one step).
      != 1    : if scanf did NOT return 1, the read failed. */
   {
      printf("  Invalid input. Please enter an integer ID: ");
      clearInputBuffer(); /* flush the bad input (e.g. "abc") from the buffer */
   }

   /* --- Read Name ---
      " %49[^\n]": read up to 49 characters, stopping at a newline ('\n').
      The leading space skips the leftover '\n' from the previous scanf.
      The 49 limit exists because name[50] must reserve its 50th byte for
      the null terminator '\0' (this prevents a buffer overflow). */
   printf("  Name   : ");
   clearInputBuffer(); /* flush the leftover '\n' before reading a string */
   if (scanf("%49[^\n]", s->name) != 1)
   /* s->name: an array name already IS its own address, so no '&' is
      needed here (name[50] is equivalent to &name[0]). */
   {
      s->name[0] = '\0'; /* if the read failed: fall back to an empty string */
   }

   /* --- Read Grade (with validation) ---
      %f: format specifier for a decimal number (float). */
   printf("  Grade  : ");
   while (scanf("%f", &s->grade) != 1)
   {
      printf("  Invalid input. Please enter a numeric grade: ");
      clearInputBuffer();
   }

   /* --- Read Attendance Day (with RANGE validation) ---
      The raw integer is checked to be in [1,5] BEFORE it is cast to Day.
      This prevents an illegal enum value from ever being stored in the
      struct (e.g. if the user types "9", it is rejected). */
   int day = 0; /* temporary variable: first read as a plain int */
   printf("  Attendance Day (1=Mon, 2=Tue, 3=Wed, 4=Thu, 5=Fri): ");
   while (scanf("%d", &day) != 1 || day < 1 || day > 5)
   /* || (logical OR): the loop keeps going (input is still invalid) if
      ANY of these three conditions is true:
        1) scanf failed (something other than a number was typed)
        2) day is less than 1
        3) day is greater than 5 */
   {
      printf("  Invalid. Enter a number between 1 and 5: ");
      clearInputBuffer();
   }
   s->attendanceDay = (Day)day;
   /* (Day)day : a SAFE CAST (type conversion). Because day is guaranteed
      to be in the range 1-5 by the check above, converting int -> Day
      here is safe. */

   /* --- Read contact type (using bool) ---
      bool (from <stdbool.h>) is the correct C99 type for true/false flags.
      scanf cannot read directly into a bool's address (%d expects an int
      address), so we read into an int first, then assign it to the bool. */
   int phoneFlag = 0;
   printf("  Contact type (1=Phone number, 0=Section code): ");
   while (scanf("%d", &phoneFlag) != 1 || (phoneFlag != 0 && phoneFlag != 1))
   /* Only 0 or 1 is accepted; anything else (e.g. 5, -1) is rejected. */
   {
      printf("  Invalid. Enter 1 for phone or 0 for section: ");
      clearInputBuffer();
   }
   s->usesPhone = (bool)phoneFlag; /* int -> bool CAST: 1 becomes true, 0 becomes false */

   if (s->usesPhone) /* if the tag is true -> write to the union's phoneNumber member */
   {
      /* Writing to the phoneNumber member of the union. This OVERWRITES
         whatever was previously in the section[] array, because both
         members share the same memory (that is what a union does). */
      printf("  Phone number: ");
      while (scanf("%lld", &s->contact.phoneNumber) != 1)
      /* %lld: format specifier for long long (needed for large phone numbers).
         s->contact.phoneNumber: the address of the "phoneNumber" field
         inside the "contact" union member of the struct that s points to. */
      {
         printf("  Invalid. Enter a numeric phone number: ");
         clearInputBuffer();
      }
   }
   else /* if the tag is false -> write to the union's section member */
   {
      /* Writing to the union's section[] member. This OVERWRITES the
         phoneNumber bytes (same memory address). */
      printf("  Section code: ");
      clearInputBuffer(); /* flush the leftover '\n' before reading a string */
      scanf("%7s", s->contact.section);
      /* %7s: read at most 7 characters (the 8th byte is reserved for '\0').
         This limit prevents a buffer overflow into section[8]. */
   }
}

/* =================================================================================
   FUNCTION: displayStudent
   =================================================================================
   Prints all fields of a student record to the console, including the
   MEMORY ADDRESS of each field.

   The 'const Student* s' parameter:
   - Pointer : avoids copying the struct (saves time/memory)
   - const   : guarantees this function will NOT modify the data
               (it is read-only / display-only)

   Memory address printing logic:
   - '&s->field' gives the address of that field in memory
   - '%p'        is printf's format specifier for a POINTER (address)
   - (void*) cast: '%p' formally expects a void*, so every address is cast
   - Addresses are printed in hexadecimal (e.g. 0x7ffd2a3b1c40)

   By observing the printed offsets you can VERIFY:
   - The 2-byte padding gap between name and grade
   - The 7-byte padding gap between usesPhone and contact
   - That phoneNumber and section sit at the SAME address (proof of union)
   ================================================================================= */
void displayStudent(const Student *s)
{
   const char *base = (const char *)s;
   /* base: the struct's starting address, cast to char*. Why char*?
      Pointer arithmetic on char* works in units of BYTES; subtracting
      two addresses then gives the OFFSET directly IN BYTES. If we
      subtracted using int* or Student*, the result would be in "number
      of elements", not bytes. */

   printf("\n  ---- Student Record ----\n");
   printf("  ID            : %d\n", s->id);      /* %d: format specifier for int */
   printf("  Name          : %s\n", s->name);    /* %s: format specifier for a string (char array) */
   printf("  Grade         : %.2f\n", s->grade); /* %.2f: float, 2 digits after the decimal point */
   printf("  Attendance Day: %s\n", dayName(s->attendanceDay));
   /* dayName(...) first converts the enum value into a string, then %s prints it. */

   /* --- Read the CORRECT union member based on the tag ---
      Reading the WRONG member would give GARBAGE, because the bytes were
      written under a different interpretation. The usesPhone tag tells us
      which interpretation is correct. */
   if (s->usesPhone)
      printf("  Phone Number  : %lld\n", s->contact.phoneNumber); /* %lld: long long format */
   else
      printf("  Section Code  : %s\n", s->contact.section); /* %s: string format */

   /* --- Print memory addresses and byte offsets ---
      The offset column proves EXACTLY where padding was inserted.
      Expected on 64-bit: id=0, name=4, grade=56, attendanceDay=60,
      usesPhone=64, contact=72 (with 2 and 7 padding bytes in between). */
   printf("\n  --- Memory Addresses & Offsets ---\n");

   printf("  %-24s %p  (offset %2zu)\n", "&student (base)",
          (void *)s, (size_t)0);
   /* %-24s : left-aligns the label text into a 24-character field (for table alignment)
      %p    : the struct's own (base) address, in hex
      %2zu  : the offset value (size_t is the correct type for sizeof/pointer differences) */

   printf("  %-24s %p  (offset %2zu)\n", "&id",
          (void *)&s->id, (size_t)((const char *)&s->id - base));
   /* (const char*)&s->id - base : address of id minus base address = the
      OFFSET of id (in BYTES). Expected value: 0. */

   printf("  %-24s %p  (offset %2zu)\n", "&name",
          (void *)&s->name, (size_t)((const char *)&s->name - base));
   /* Expected offset: 4 (right after the 4-byte id field) */

   printf("  %-24s %p  (offset %2zu)  [2 padding bytes before grade]\n",
          "&grade",
          (void *)&s->grade, (size_t)((const char *)&s->grade - base));
   /* Expected offset: 56. name ends at 4+50=54; float requires 4-byte
      alignment, so the compiler inserts 2 padding bytes (54 -> 56). */

   printf("  %-24s %p  (offset %2zu)\n", "&attendanceDay",
          (void *)&s->attendanceDay,
          (size_t)((const char *)&s->attendanceDay - base));
   /* Expected offset: 60 (grade ends at 56+4=60; the enum is 4-byte
      aligned already, so no padding is needed here) */

   printf("  %-24s %p  (offset %2zu)  [7 padding bytes before contact]\n",
          "&usesPhone",
          (void *)&s->usesPhone,
          (size_t)((const char *)&s->usesPhone - base));
   /* Expected offset: 64. usesPhone is 1 byte and ends at offset 65; but
      the long long inside the union requires 8-byte alignment, so the
      compiler inserts 7 padding bytes (65 -> 72). */

   printf("  %-24s %p  (offset %2zu)\n", "&contact (union)",
          (void *)&s->contact,
          (size_t)((const char *)&s->contact - base));
   /* Expected offset: 72 */

   printf("  %-24s %p  <- same as contact (union shares memory)\n",
          "&contact.phoneNumber", (void *)&s->contact.phoneNumber);
   printf("  %-24s %p  <- same as contact (union shares memory)\n",
          "&contact.section", (void *)&s->contact.section);
   /* THESE TWO LINES ARE THE PROOF OF THE UNION: &contact.phoneNumber and
      &contact.section print the SAME address on screen - because in a
      union, all members share exactly the same memory location. */
}

/* =================================================================================
   FUNCTION: showSizeComparison
   =================================================================================
   Demonstrates the core difference between struct and union:
   - struct: total size = sum of all member sizes + padding
   - union:  total size = size of the LARGEST member ONLY

   We define a comparison struct (WithBoth) that contains the SAME two
   fields as the ContactInfo union. The size difference shows EXACTLY how
   much memory the union saves.

   sizeof(): a compile-time operator; returns the number of bytes a TYPE or
   VARIABLE occupies in memory.
   ================================================================================= */
void showSizeComparison(void)
{
   /* A struct holding BOTH phoneNumber and section (defined here purely
      for COMPARISON against the union) */
   struct WithBoth
   {
      long long phoneNumber; /* 8 bytes */
      char section[8];       /* 8 bytes */
   };
   /* Total: 16 bytes (each field gets its own separate memory, since this
      is a struct, not a union) */

   printf("\n========================================================\n");
   printf("  Struct vs Union - Memory Size Comparison\n");
   printf("========================================================\n\n");

   printf("  ContactInfo UNION (phoneNumber OR section):\n");
   printf("    sizeof(ContactInfo)            = %zu bytes\n", sizeof(ContactInfo));
   /* %zu: format specifier for size_t - the correct type returned by sizeof.
      Expected: 8 bytes (the size of the largest member, long long) */
   printf("    Both members occupy the SAME %zu bytes.\n\n", sizeof(ContactInfo));

   printf("  Equivalent STRUCT (phoneNumber AND section):\n");
   printf("    sizeof(struct WithBoth)        = %zu bytes\n", sizeof(struct WithBoth));
   /* Expected: 16 bytes (8 + 8, each field has its own memory) */
   printf("    Each member occupies its OWN memory.\n\n");

   printf("  Memory saved by using union     = %zu bytes per student\n\n",
          sizeof(struct WithBoth) - sizeof(ContactInfo));
   /* 16 - 8 = 8 bytes saved, per student record */

   printf("  Full Student struct size        = %zu bytes\n", sizeof(Student));
   /* Expected: 80 bytes (confirms the memory layout table above) */
   printf("  Day enum size                   = %zu bytes\n", sizeof(Day));
   /* Expected: 4 bytes (an enum is stored like an int) */
   printf("  bool size                       = %zu byte\n", sizeof(bool));
   /* Expected: 1 byte */
   printf("  (enum stored as int = %zu bytes, bool = 1 byte)\n\n", sizeof(int));

   printf("  PADDING EXPLANATION:\n");
   printf("  name[50] ends at offset 54. float grade needs 4-byte\n");
   printf("  alignment so 2 padding bytes are inserted -> grade at 56.\n");
   printf("  bool usesPhone (1 byte) ends at offset 65. ContactInfo\n");
   printf("  contains a long long (8-byte alignment required) so 7\n");
   printf("  padding bytes are inserted -> contact starts at offset 72.\n");
   printf("  Total: 72 + 8 = 80 bytes (confirmed by sizeof above).\n\n");

   printf("  KEY DIFFERENCE SUMMARY:\n");
   printf("  Struct: all members exist simultaneously in separate locations.\n");
   printf("  Union:  only ONE member is valid at a time; all share one location.\n");
   printf("  Enum:   named constants that make integer values human-readable.\n");
   printf("  Bool:   <stdbool.h> type for true/false; replaces int 0/1 flags.\n");
   printf("========================================================\n");
}

/* =================================================================================
   MAIN FUNCTION
   =================================================================================
   Entry point of the program - this is where execution starts when the
   operating system runs the program. Manages the array of Student structs
   and calls the input/display/comparison functions in order.

   The 'students[MAX_STUDENTS]' array is allocated on the STACK (local
   memory). Stack allocation is FAST but its size must be known at COMPILE
   TIME. For a runtime-variable size we would need malloc() (heap) instead.
   ================================================================================= */
int main(void) /* int main(void): where the program begins; takes no
                  parameters, returns an int (exit code) to the OS. */
{
   Student students[MAX_STUDENTS];
   /* students[5]: 5 Student structs laid out back-to-back on the STACK.
      Total space = 5 x sizeof(Student) = 5 x 80 = 400 bytes. */
   int count = 0; /* the ACTUAL number of students the user will enter (1-5) */

   printf("========================================================\n");
   printf("  Student Data Management System\n");
   printf("========================================================\n");

   /* --- Read the number of students, with validation --- */
   printf("\nHow many students to enter? (1 - %d): ", MAX_STUDENTS);
   while (scanf("%d", &count) != 1 || count < 1 || count > MAX_STUDENTS)
   /* If any of the three conditions is true (read failed OR count<1 OR
      count>MAX_STUDENTS), the input is still invalid and the loop repeats. */
   {
      printf("  Invalid. Enter a number between 1 and %d: ", MAX_STUDENTS);
      clearInputBuffer();
   }

   /* --- Loop to collect input for each student --- */
   for (int i = 0; i < count; i++)
      /* for loop: i starts at 0, continues while i < count, i increments
         by 1 after each iteration (i++). */
      inputStudent(&students[i], i);
   /* &students[i]: the ADDRESS of the i-th array element (passed as a
      pointer so the function fills in the ORIGINAL data, not a copy). */

   printf("\n========================================================\n");
   printf("  Stored Student Records (with memory addresses)\n");
   printf("========================================================\n");

   /* --- Display every record, along with its memory addresses --- */
   for (int i = 0; i < count; i++)
      displayStudent(&students[i]);

   showSizeComparison(); /* show the struct vs union size comparison */

   return 0;
   /* return 0: returning 0 from main tells the operating system "the
      program finished successfully, no errors" (Unix/Linux/macOS convention). */
}
