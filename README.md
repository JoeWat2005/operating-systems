# Operating systems and systems programming

Revision notes and example code for a university operating systems module, covering C programming, concurrency, kernel modules and device drivers, scheduling, memory management, synchronisation and file systems.

## Context

Revision material for the Operating Systems and Systems Programming module at the University of Birmingham. The exam cheat sheet in this README is my own summary, written while revising from the module's lectures, problem sheets, past papers and exercises. The folders hold that course material, the exercise briefs and solutions, and the module's example code.

## Topics covered

- Computer architecture and number systems
- C programming: types, pointers, arrays and strings, memory layout, dynamic memory, structs and linked lists, file I/O, the preprocessor, Makefiles and common bugs
- Threads and concurrency: pthreads, race conditions, mutexes, condition variables, read-write locks, deadlock and TCP sockets
- Operating system structure: privilege modes, system calls, interrupts, kernel architectures and virtualisation
- Kernel programming: loadable modules, copying data between kernel and user space, kernel locking and the `/proc` file system
- Device drivers: character devices, `file_operations` and interrupt handling
- Processes: process states, the process control block, `fork`, `exec` and `wait`, inter-process communication and context switches
- CPU scheduling: FCFS, SJF, SRTF, round robin, priority and multiprocessor scheduling
- Memory management: paging, segmentation, virtual memory, page replacement and thrashing
- Synchronisation: critical sections, Peterson's algorithm, semaphores, producer/consumer and readers/writers
- File systems: allocation methods, FAT, journalling, disk access and the Linux VFS
- Features specific to Android

## Tools

- C, built with GCC and Make (the user-space Makefiles compile with `-Wall -Werror`)
- POSIX threads and sockets
- Linux loadable kernel modules, built with the kernel's own build system (kbuild)

## Building and running the examples

The code targets Linux and was written for the Linux virtual machine used on the module. You need GCC and Make, and for the kernel modules, the headers for the running kernel (the Makefiles build against ``/lib/modules/`uname -r`/build``). The repository doesn't record compiler or kernel versions.

User-space examples are built with the Makefile in their folder. For example, the threaded buffer server and its client in `code/`:

```sh
cd code
make
./bufferServer 5000
```

Then, in a second terminal:

```sh
cd code
./client localhost 5000
```

The client asks for a message, sends it and prints the reply. The server stores each message in a shared circular buffer and replies `Entry added`, or `Buffer full`. Sending `R` takes the oldest entry out of the buffer and returns it.

The other user-space Makefiles are in `code/week3_hello_makefile`, `code/week4_sockets/week4_sockets`, `code/week4_server_threaded/week4_server_threaded` and `code/week8_processes/week8_processes`. The single-file examples at the top of `code/` (`week2_*.c`, `week3_*.c` and `week4_*.c`) have no Makefile.

Kernel modules are built with `make` and loaded with `insmod`:

```sh
cd code/modules/modules
make
sudo insmod helloWorld.ko
dmesg | tail
sudo rmmod helloWorld
```

The same build and load steps apply in `code/procFile/procFile`, `code/memory/memory` and `code/week10_deviceDriver/week10_deviceDriver`, whose Makefile also builds the `ioctl` client. `helloWorldPlusSymbol.ko` reads an external symbol, `foo`, that no module in this repository exports.

There are no tests or test scripts.

## Project structure

```text
operating-systems/
├── README.md                   # this overview and the exam cheat sheet
├── CLAUDE.md                   # guidance for an AI coding assistant working in this folder
├── code/                       # the module's example programs
│   ├── Makefile                # builds bufferServer, bufferServerFaulty and client
│   ├── *.c                     # buffer server and client, plus single-file examples from weeks 2 to 4
│   ├── week3_hello_makefile/   # a two-file program built with make
│   ├── week4_sockets/          # simple TCP server and client
│   ├── week4_server_threaded/  # threaded TCP server (an identical copy is in "week4_server_threaded (1)")
│   ├── week8_processes/        # fork, exec, threads and races
│   ├── modules/                # minimal kernel modules
│   ├── procFile/               # kernel module with a /proc file
│   ├── memory/                 # kernel module that passes data to user space
│   └── week10_deviceDriver/    # character device driver and ioctl client
├── assignmentns/               # exercise briefs (PDF) and solutions
├── lectures/                   # lecture slides (PDF)
├── past papers/                # past exam papers, 2022-23 to 2024-25 (PDF)
└── problem sheets/             # practice questions, worked solutions and weekly question sets
```

## Revision notes

The rest of this README is my exam cheat sheet, organised by topic rather than by week. Part 15 lists what each example in `code/` demonstrates.

### 0. Exam Priorities (do these first)

| # | Topic | Marks/yr | Recurring? |
|---|---|---|---|
| 1 | C bug-finding on linked structures (free-after-deref, return of local ptr, missing malloc, NULL check, loop never advances, double free) | 12–20 | **EVERY year** |
| 2 | Mutex placement for "maximise parallelism" (producer/consumer, stack, seat reservation) | 12–18 | **EVERY year** |
| 3 | Scheduling reasoning paragraph for mixed workload (CPU + I/O + interactive) — justify MLFQ or priority+RR over FCFS | 9–12 | **EVERY year** |
| 4 | FIFO / LRU / Optimal page-replacement trace | 10 | 2024 + likely |
| 5 | Context switch definition + steps + why minimise | 4–8 | **EVERY year** |
| 6 | RW lock vs mutex vs spinlock vs semaphore — which when | — | 2023, 2024 |
| 7 | `fork()` doubling (2^n − 1 children), zombies vs orphans | — | Practice + 2024 |
| 8 | Paging maths: offset bits, page-table entries, EMAT with TLB | — | 2024 MCQ |
| 9 | Privileged-instruction list, kernel/user boundary, syscall trap | 4–6 | 2023, 2024, 2025 |
| 10 | VM layered diagram (hardware → host OS → hypervisor → guest OS → apps) | 8 | 2024 |
| 11 | `processRequest`-style API (heap-allocated response, thread-safe, no leaks) | — | Ex1, exam-likely |
| 12 | Kernel `/proc` skeleton + `copy_to/from_user` + kmalloc/kfree | — | Ex2, week10 |
| 13 | Char-device driver `file_operations` (open/read/write/ioctl/release) | — | Week10 |
| 14 | Exclusive-open with `-EAGAIN` / `-EBUSY` | — | Ex2, week10 |
| 15 | Kernel rwsem (`DECLARE_RWSEM`, `down_read`/`down_write`) for protecting a list | — | Ex2 |

---

## Part 1 — Computer Architecture (Week 1)

### von Neumann architecture
Three components on a shared bus:
1. **CPU** (Control Unit + ALU + Registers)
2. **Memory** (stores both instructions and data — "stored-program computer")
3. **I/O interfaces** (to peripheral devices)

Program execution flow for `c = a + b`:
1. CU recognises `read a` → asks I/O interface for input.
2. Data flows from keyboard → I/O → ALU register.
3. CU commands ALU to add.
4. CU copies result from ALU register to memory.

### Inside the CPU
- **ALU** = arithmetic & logic circuits (+, −, ×, ÷, =, <, >, &&, ||).
- **Control Unit** decides order of execution and fetches operands.
- **Registers** = tiny ultra-fast storage next to ALU. Memory access ≈ 100 ns; register access ≈ 0.5 ns (200× faster). Registers avoid repeated memory reads/writes in compound expressions.

### Memory
- Addressable cells, addresses `0 .. N-1`. Each cell holds one byte.
- CPU sends `<address, read/write>` to the **MMU**, which performs the access.
- Programmer perspective: array of bytes; pointers in C are just memory addresses.

### Latency numbers every programmer should know
```
Register / L1 cache         0.5  ns
Main memory               100    ns
Send 2 KB over 1 Gbps   20,000  ns =  20 µs
SSD random read        150,000  ns = 150 µs
Read 1 MB from RAM     250,000  ns = 250 µs
Read 1 MB from SSD   1,000,000  ns =   1 ms
Disk seek           10,000,000  ns =  10 ms
Read 1 MB from HDD  20,000,000  ns =  20 ms
CA→NL→CA roundtrip 150,000,000  ns = 150 ms
```

### Number systems
- **Decimal** base-10; digits 0–9.
- **Binary** base-2; bit = digit; byte = 8 bits. `0b1110 = 8+4+2 = 13`.
- **Hex** base-16; digits 0–9, A–F. Each hex digit = 4 bits / one nibble. `0xA3B = 10·256 + 3·16 + 11 = 2683`.
- Byte `11010100₂` = `0xD4`.

---

## Part 2 — C Programming

### 2.1 Program structure
```c
#include <stdio.h>            // pre-defined library functions

int main(int argc, char **argv) {
    // declarations, statements
    return 0;
}
```
Execution begins at `main`. `argc` includes the program name; `argv[0]` = program name.

### 2.2 Built-in types

| Type | 64-bit size | Range |
|---|---|---|
| `char` | 1 | −128 .. 127 |
| `short` | 2 | −32 768 .. 32 767 |
| `int` | 4 | −2³¹ .. 2³¹−1 |
| `long` | 8 | ±9.2·10¹⁸ |
| `long long` | 8 | ±9.2·10¹⁸ |
| `float` | 4 | 3.4·10±³⁸ |
| `double` | 8 | 1.7·10±³⁰⁸ |
| pointer (any type) | 8 | — |

Use `unsigned` to double the positive range. Fixed-width types in `<stdint.h>`: `uint8_t`, `uint16_t`, `uint32_t`, etc.

Constants:
```c
const float PI = 3.14159265359;
// PI = PI + 1;  ← compile error
```
Stored in read-only segment — modifying causes segfault if forced.

Uninitialised variables hold **garbage**, not zero.

### 2.3 printf / scanf

```c
printf("%d %c %f", n, c, f);
scanf("%d", &n);             // & required — pass address
scanf("%s", buf);            // buf is already an address
```

| Type | format |
|---|---|
| `char` | `%c` |
| `int` | `%d`, unsigned `%u` |
| `long` | `%ld`, unsigned `%lu` |
| `float` | `%f`, `double` `%lf`, `long double` `%Lf` |
| string | `%s` |
| pointer | `%p` |

`%s` in scanf reads until whitespace (`scanf("%s", a)` on input `"Comp Sc"` stores `"Comp"` only).

### 2.4 Control flow

```c
if (...) { } else if (...) { } else { }

switch (expr) {
    case 1: ...; break;
    case 2: ...; break;
    default: ...; break;
}

for (init; cond; update) { ... }
while (cond) { ... }
do { ... } while (cond);

continue;   // skip to next loop iteration
break;      // exit innermost loop / switch
```

### 2.5 Operator precedence (high → low, abridged)
`++ -- () [] . ->` (postfix) → `++ -- + - ! ~ (cast) * & sizeof` (unary, right-assoc) → `* / %` → `+ -` → `<< >>` → `< <= > >=` → `== !=` → `&` → `^` → `|` → `&&` → `||` → `?:` → `= += -= *= /= ...` (right-assoc) → `,`.

`*p = *p + 10` is `(*p) = (*p) + 10` because `*` binds tighter than `+`.

### 2.6 Arrays

```c
int a[4] = {2,5,3,7};                 // length 4, indices 0..3
const int N = 4;  int b[N];           // OK
int n; scanf("%d",&n); int c[n];      // VLA — works since C99 (limited size)
```

Stored **sequentially** in memory; `a[i]` is `*(a+i)`. Compiler does **not** bound-check — out-of-bounds is undefined behaviour (segfault, garbage, or anything else).

### 2.7 Strings

A string is a `char` array terminated by `'\0'` (NUL):
```
'C' 'o' 'm' 'p' ' ' 'S' 'c' '\0'
 0                              7
```
Length 7, but storage is 8 bytes.

`#include <string.h>`:

| Function | Effect |
|---|---|
| `strlen(s)` | number of chars before `'\0'` |
| `strcpy(dst,src)` | copy src into dst; **dst must have room** |
| `strcat(s1,s2)` | append s2 to s1 |
| `strcmp(s1,s2)` | 0 if equal, otherwise difference of first mismatched chars |
| `strncpy(dst,src,n)` | copy up to n bytes; **does NOT NUL-terminate if src ≥ n** |
| `strncat`, `strncmp` | size-bounded versions |

Use `strncpy`/`strlcpy` to avoid buffer overflow; Java prevents this at compile/runtime, C does not.

### 2.8 Undefined behaviour (UB)
Causes:
- Out-of-bounds array access
- Signed integer overflow
- Divide by zero
- Dereferencing freed/NULL pointer
- Uninitialised variable use

Effect: anything can happen — silent corruption, segfault, security exploit, "format your hard drive". **Why UB is dangerous:** optimiser may delete safety checks; behaviour depends on compiler/run; can be exploited (buffer-overflow → arbitrary code execution).

### 2.9 Pointers

```c
int c = 5;
int *p = &c;     // p holds address of c
int  d = *p;     // d = 5  (dereference)
```
`&` = address-of, `*` = dereference. `*` and `&` bind tighter than arithmetic.

Pointer arithmetic uses **scale factor** = `sizeof(target type)`:
- `int *p; p+1` advances 4 bytes (one int).
- `char *p; p+1` advances 1 byte.
- `void *p` — pointer arithmetic is **illegal in C**; must cast first.

All pointers are 8 bytes on a 64-bit machine, regardless of target type.

Type-punning a pointer changes what `*p` returns:
```c
int i = 0xAABBCCDD;        // little-endian: DD CC BB AA
char    *pc = (char*)&i;   // *pc = 0xDD
int     *pi = &i;          // *pi = 0xAABBCCDD
long long *pl = (long long*)&i;   // reads past i — undefined
```

#### Common pointer pitfalls
- `int *p = 100;` is *not* "set what p points to" — it sets p to address 100 (garbage). Need `int x = 100; int *p = &x;`.
- Pointer assignment is **shallow** — both pointers now alias the same object.
- Returning a pointer to a local variable is a bug: the stack frame is reclaimed.

### 2.10 Arrays ↔ pointers

An array name decays to a pointer to its first element:
```c
int a[10];
int *p = a;       // same as &a[0]
*(p+i) == a[i];
```
For 2D arrays `int a[R][C]`, memory is **row-major** (row 0, then row 1, …). `&a[0][0]` gives a flat `int *`. `int *p = a;` produces a compiler warning ("incompatible pointer type") because `a` decays to `int(*)[C]`.

### 2.11 Memory layout of a C program

```
HIGH ADDRESS
+--------------------+
| command args, env  |
+--------------------+
| Stack  (grows ↓)   |  local vars, function args, return addresses
+--------------------+
|       ↓            |
|                    |
|       ↑            |
+--------------------+
| Heap   (grows ↑)   |  malloc'd memory
+--------------------+
| Data segments      |  globals + static (initialised + uninitialised/BSS)
+--------------------+
| Text               |  the program code (read-only)
+--------------------+
LOW ADDRESS
```

### 2.12 Stack frames during function calls

For `c = foo2(a, b);` calling into `foo2`:
1. Push parameters `a`, `b` onto the stack (copy).
2. Push the **return address** (next instruction in caller).
3. Allocate `foo2`'s local variables (e.g. `d`).
4. `foo2` executes; result `d` is copied back into `c`.
5. Stack frame is released; control returns to address from step 2.

Local variables die when the frame is released → **never return a pointer to a local**.

### 2.13 Scope and lifetime

| Variable | Stored in | Lifetime | Visible to |
|---|---|---|---|
| Local (auto) | Stack | Function call | The function |
| Static local | Data segment | Whole program | The function (value preserved) |
| Global | Data segment | Whole program | All functions |
| Heap (malloc) | Heap | Until `free` | Anyone holding the pointer |
| `const` | Read-only data | Whole program | Per scope |

```c
foo(int b){
    static int a = 0;   // initialised once
    a = a + b;
    return a;           // foo(1); foo(1);  → prints 1, then 2
}
```

### 2.14 Pass-by-value vs pass-by-reference

```c
void swap_v(int x, int y){ int t=x; x=y; y=t; }      // no effect on caller
void swap_r(int *x, int *y){ int t=*x; *x=*y; *y=t; }
```
Call `swap_r(&a, &b);` to actually swap.

Pass-by-reference is also useful to avoid copying large structs:
```c
typedef struct { int l[512]; int r[512]; } audio_t;   // 4 KB
void amp(audio_t *in){ in->l[0] *= 2; }               // 8-byte ptr on stack, not 4 KB
```

### 2.15 Dynamic memory (`<stdlib.h>`)

```c
int *p = (int *)malloc(N * sizeof(int));
if (p == NULL) { fprintf(stderr,"oom"); exit(1); }
// ... use p ...
free(p);
p = NULL;          // optional but defensive
```

Rules:
- `malloc` returns pointer to first byte of an uninitialised block in the **heap**, or NULL on failure.
- `sizeof(int)` gives the size of the element type — always portable.
- `free(p)` returns the block to the heap. **Never** free non-heap memory (a local, a global, or anything not from malloc).
- Every malloc needs a matching free (else **memory leak**).
- Never use a pointer after `free` (**use-after-free**).
- Never free twice (**double free** corrupts heap metadata; crash or security hole).

#### Detecting leaks
```
gcc -g program.c -o program
valgrind --leak-check=full ./program
```
Look for `definitely lost: N bytes`. Output `still reachable` may be benign but `definitely/indirectly lost` is the bug.

### 2.16 Functions

```c
return_type name(arg_type1 arg1, ...) {
    /* locals + statements */
    return value;
}
```
- Function pointers (typedef'd for sanity):
```c
typedef void (*cb_t)(int);
void use(cb_t f) { f(50); }
void cb(int x) { printf("%d\n", x); }
use(cb);
```
- Used for callbacks (e.g. `qsort` comparison), event handlers, library APIs.

### 2.17 Structs

```c
typedef struct {
    int x, y;
} Point;

Point p1;
p1.x = 2; p1.y = 3;

Point *pp = &p1;
pp->x = 4;        // shortcut for (*pp).x
```
Layout is contiguous (with possible padding for alignment). C has no methods, no constructors — initialisation is manual or via designated initialiser `(Point){.x=2,.y=3}`.

### 2.18 Linked lists (the bug-magnet from past papers)

```c
typedef struct node {
    int data;
    struct node *next;
} Node;

Node *head = malloc(sizeof(Node));
head->data = 4;
head->next = NULL;

Node *tmp = malloc(sizeof(Node));
tmp->data = 5;
tmp->next = NULL;
head->next = tmp;
```
Memory picture:
```
head ──► [4 | ●]──► [5 | NULL]
```

### 2.19 File I/O (`<stdio.h>`)

```c
FILE *fp = fopen("a.txt", "r");
if (!fp) { perror("fopen"); exit(1); }
int c;  while ((c = getc(fp)) != EOF) putc(c, stdout);
fclose(fp);
```

| Mode | Meaning |
|---|---|
| `"r"` | read existing only |
| `"w"` | write (TRUNCATE/create) |
| `"a"` | append (create) |
| `"r+"` | read+write, no truncate |
| `"w+"` | read+write, truncate |
| `"a+"` | read+append |

Random access:
```c
fseek(fp, off, whence);   // whence: 0=SEEK_SET, 1=SEEK_CUR, 2=SEEK_END
long pos = ftell(fp);
rewind(fp);               // = fseek(fp,0,SEEK_SET)
feof(fp); ferror(fp);
```

`getline`:
```c
char *line = NULL; size_t n = 0;
ssize_t r = getline(&line, &n, stdin);   // allocates! must free(line)
```

`EOF` is `int`, not `char` — store `getc` result in an `int`.

### 2.20 Preprocessor

```c
#include <stdio.h>          // angle = system
#include "myheader.h"       // quotes = local

#define PI 3.14159
#define SQR(x) ((x) * (x))  // always parenthesise!

#ifndef MYHEADER_H          // include guard
#define MYHEADER_H
/* declarations */
#endif

#ifdef DEBUG
  #define DBG(s) printf("%s\n", s)
#else
  #define DBG(s)
#endif
```

### 2.21 Makefile

```makefile
target: dep1 dep2 dep3
<TAB>command
```
- Rule fires if target missing or **any dep newer**.
- Indentation must be a TAB.
- Variables: `CC = gcc`, `CFLAGS = -Wall -g`, then use `$(CC) $(CFLAGS) ...`.

Example:
```makefile
prog: main.o util.o
	gcc -o prog main.o util.o

main.o: main.c util.h
	gcc -c main.c

clean:
	rm -f *.o prog
```

### 2.22 The C bug-finding catalogue (memorise — appears every year)

1. **Returning a pointer to a local** — stack-frame dies on return.
2. **Use-after-free** — `free(p); … *p; …` is UB.
3. **Free-of-non-pointer** — e.g. `free(node->value)` where `value` is `int`.
4. **Missing NULL check before deref** — e.g. recursing into a child without `if (node)`.
5. **`strcpy` into a non-allocated buffer** — need `malloc(strlen(src)+1)` first.
6. **Missing malloc for a node** — `struct Node n;` instead of `Node *n = malloc(...)`.
7. **Loop never advances** — `prev = cur; /* missing cur = cur->next; */`.
8. **Out-of-bounds array access** — undefined.
9. **Integer overflow** — `short s = 32768;` wraps to −32768.
10. **Double free** — same `p` freed twice corrupts heap.
11. **Memory leak** — malloc with no matching free, especially in loops.
12. **Reading uninitialised memory** — garbage value used in computation.

---

## Part 3 — Threading & Concurrency (Weeks 4–5)

### 3.1 Multicore architecture

CPU clock plateaued ~2003 at ~4 GHz → industry switched to multi-core. Each core has private L1 (often private L2); L3 + DRAM shared. **Cache coherence**: when the same variable is cached in multiple cores' caches, hardware (MESI etc.) keeps copies in sync — but performance suffers if writes ping-pong between cores ("false sharing").

### 3.2 Process vs thread

A **process** has: text, data, heap, stack, open files, PID, register state.
**Threads** within a process share text/data/heap/files but **each has its own stack & registers**.

Concurrency vs parallelism:
- **Concurrent** = interleaved/overlapping (even on a single core).
- **Parallel** = literally simultaneous (multiple cores).
- Parallel ⊂ Concurrent.

### 3.3 pthreads API (`#include <pthread.h>`, link `-lpthread`)

```c
int pthread_create(pthread_t *tid, const pthread_attr_t *attr,
                   void *(*fn)(void *), void *arg);
int pthread_join(pthread_t tid, void **retval);
void pthread_exit(void *retval);
```
- Thread function signature: `void *fn(void *)`. To pass multiple args, pack them in a struct.
- `main` returning kills *all* threads → always join (don't use `sleep` as a fake barrier).

Static mutex init:
```c
pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_lock(&m);
/* critical section */
pthread_mutex_unlock(&m);
```
Other API:
- `pthread_mutex_trylock` — returns nonzero (busy) instead of blocking.
- `pthread_mutex_destroy` for dynamically initialised mutexes.

### 3.4 Race condition (canonical example)

```c
volatile int g = 0;
void *inc(void*){ for(int i=0;i<100000;i++) g++; return NULL; }
```
Two threads run `inc` concurrently. `g++` decomposes into `LOAD/INC/STORE` → interleavings lose updates → final `g` < 200000. Fix: protect with mutex (see `code/week4_mutex.c`).

**Classic bug**: a pthread loop passes `&i` (the loop variable) to every thread. All threads share the same `i` → race. Fix: malloc a fresh int per thread or cast `(void*)(intptr_t)i`.

### 3.5 Condition variables

A condition variable lets a thread sleep on a condition while atomically releasing a mutex:
```c
pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t  c = PTHREAD_COND_INITIALIZER;

// waiter
pthread_mutex_lock(&m);
while (!condition)            // ALWAYS while, not if
    pthread_cond_wait(&c, &m);  // releases m + sleeps, re-acquires on wake
/* condition now true */
pthread_mutex_unlock(&m);

// signaller
pthread_mutex_lock(&m);
condition = true;
pthread_cond_signal(&c);      // wake one waiter
// pthread_cond_broadcast(&c); // wake all
pthread_mutex_unlock(&m);
```
**Why `while` not `if`**: spurious wake-ups occur; another thread may have changed state.
**Why hold the mutex**: avoids the **missing-wakeup problem** (signal lost between condition check and sleep).

### 3.6 Read-write locks

Multiple readers may hold concurrently, but writers are exclusive:
```c
pthread_rwlock_t l = PTHREAD_RWLOCK_INITIALIZER;
pthread_rwlock_rdlock(&l); /* read */ pthread_rwlock_unlock(&l);
pthread_rwlock_wrlock(&l); /* write*/ pthread_rwlock_unlock(&l);
```
Use when reads ≫ writes. Naive implementations can **starve writers**.

### 3.7 Concurrent linked list — three strategies

| Strategy | Parallelism | Code complexity |
|---|---|---|
| One mutex for whole list | None (serialised) | Trivial |
| One mutex per node (hand-over-hand: lock next before unlocking current) | High | Very complex, error-prone |
| Read-write lock for whole list | Many readers OR one writer | Simple |

### 3.8 Deadlock (4 necessary conditions)

1. **Mutual exclusion** — resources held exclusively.
2. **Hold and wait** — thread holds one resource and waits for another.
3. **No preemption** — resources released only voluntarily.
4. **Circular wait** — cycle of threads each waiting on the next's resource.

Classic two-mutex deadlock:
```c
T1: lock(A); lock(B);   T2: lock(B); lock(A);
```
Fixes: consistent lock order (always A before B); `trylock` with backoff; **lock hierarchy**.

### 3.9 Sockets (TCP)

Server (`socket → bind → listen → accept` loop):
```c
int s = socket(AF_INET6, SOCK_STREAM, 0);
bind(s, (struct sockaddr*)&srv, sizeof srv);
listen(s, BACKLOG);
for (;;) {
    int c = accept(s, &cli, &len);
    /* read/write c */
    close(c);
}
```
Client (`socket → connect`):
```c
int s = socket(AF_INET6, SOCK_STREAM, 0);
connect(s, (struct sockaddr*)&addr, sizeof addr);
write(s, buf, n); read(s, buf, n);
close(s);
```
`SOCK_STREAM` = TCP; `SOCK_DGRAM` = UDP.

**Concurrent server pattern** (from `code/bufferServer.c`):
```c
while (1) {
    int *new = malloc(sizeof(int));
    *new = accept(s, ...);
    pthread_attr_t a; pthread_attr_init(&a);
    pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED);
    pthread_create(&tid, &a, process_request, new);
}
```
Detached threads auto-clean (no join needed). Each request gets its own thread → one slow client cannot block others.

### 3.10 The mutex template for "maximise parallelism"

From past-paper solutions:
1. **Identify the critical section** = smallest block that touches shared state and breaks invariants if interleaved.
2. **Use ONE mutex** if all paths touch the same state. Separate mutexes per function do *not* prevent the race.
3. **Unlock on every return path** — common bug: `return count == 0; pthread_mutex_unlock(...);` — the unlock is dead code.
4. **Use RWLock** when one path reads and another writes (readers ≫ writers).
5. **Do as little as possible inside the lock**: pre-allocate buffers *before* the lock; copy data out; unlock; then do slow work (user I/O, syscalls).

Template (producer/consumer):
```c
pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;

void producer(int v) {
    pthread_mutex_lock(&m);
    if (count < N) requests[count++] = v;
    pthread_mutex_unlock(&m);
}

void consumer(void) {
    int v, have = 0;
    pthread_mutex_lock(&m);
    if (count > 0) { v = requests[--count]; have = 1; }
    pthread_mutex_unlock(&m);
    if (have) handle(v);            // ← slow work outside lock
}
```

---

## Part 4 — Operating Systems Core

### 4.1 OS structure & boot

- An OS is a **resource allocator** + **control program**.
- Boot: firmware/BIOS → loads kernel from disk → kernel initialises devices and starts `init` (PID 1) → user space.
- Computer organisation: CPU + device controllers on a shared bus; controllers have local buffers; **interrupts** signal completion.
- **Storage hierarchy** (fast/small/expensive → slow/big/cheap): registers → cache → main memory (volatile) → disk (non-volatile).

### 4.2 Privilege modes

- CPU **mode bit**: 0 = kernel (privileged), 1 = user (restricted).
- User mode cannot directly execute privileged instructions (disable interrupts, set timer, access I/O ports, modify page tables, etc.).
- Transition user → kernel only via **trap** (a special CPU instruction). Kernel uses an index table to dispatch to the requested service.
- Why not direct function calls? Without traps, user code could jump to any kernel address → catastrophic security/stability.

**Privileged or not?** (canonical exam list):

| Instruction | Privileged? |
|---|---|
| Set timer | YES |
| Read clock | NO |
| Clear memory | YES |
| Issue trap | NO (this is how you enter kernel) |
| Turn off interrupts | YES |
| Modify device-status table | YES |
| Switch user→kernel mode | YES (only via trap) |
| Access I/O device | YES |

### 4.3 System calls

- A **library call** is a normal user-space function (e.g. `strlen`).
- A **system call** crosses into the kernel (e.g. `read`, `write`, `fork`).
- C library wraps each syscall; e.g. `printf` ultimately calls `write` → trap → kernel.
- Are `printf`/`scanf` free of syscalls? **No** — both end up issuing `write`/`read` syscalls; the console is a kernel-owned resource.

Examples (POSIX): `open`, `read`, `write`, `close`, `fork`, `exec`, `wait`, `exit`, `pipe`, `mmap`, `chmod`, `ioctl`, `getpid`.
Windows equivalents (Win32): `CreateProcess`, `ReadFile`, `WriteFile`, `CloseHandle`, `WaitForSingleObject`.

### 4.4 Interrupts & traps

- **Interrupt**: hardware-generated; vectors to an ISR via the interrupt vector table.
- **Trap / exception**: software-generated (syscall, divide-by-zero, page fault, segfault).
- During an ISR, interrupts of equal or lower priority are usually disabled.
- ISRs must be **short**; they can preempt process-context code and cannot sleep.

### 4.5 OS architectures

- **Monolithic** (traditional UNIX): all OS services in one privileged address space.
- **Modular** (Linux today): monolithic kernel + loadable modules. Modules still run privileged — a buggy module = kernel panic.
- **Microkernel** (MINIX, L3/L4): only minimal services in kernel; drivers/file systems run as user-space servers communicating via message passing. Smaller TCB, fault isolation, easier porting; cost = IPC overhead.

### 4.6 Virtualisation

- **Full virtualisation** (VMware): unmodified guest OS; hypervisor rewrites privileged instructions in the guest at runtime to trap safely.
- **Para-virtualisation** (Xen): guest kernel is modified to call into the hypervisor explicitly → less overhead.
- **Emulation** (QEMU, Bochs): simulates CPU instructions in software → cross-architecture, very slow.
- **OVF** = Open Virtualisation Format (portable VM image).

VM layered diagram:
```
+----------------------------------------------------+
| Guest apps  ┃ Host apps                            |
+-------------+--------------------------------------+
| Guest OS    ┃                                      |
+-------------+                                      |
| Hypervisor / VMM                                   |
+----------------------------------------------------+
| Host OS                                            |
+----------------------------------------------------+
| Hardware                                           |
+----------------------------------------------------+
```

---

## Part 5 — Kernel Programming (os_03)

### 5.1 Simplified kernel loop
```
boot init;
while (true) {
    while (timer not gone off) {
        assign CPU to suitable process;
        execute process;
    }
    select next suitable process;
}
```

### 5.2 Two kernel execution contexts

- **Process context**: kernel running on behalf of a syscall. Can sleep. Can access user data (via `copy_to_user` / `copy_from_user`).
- **Interrupt context**: kernel running an ISR. **Cannot sleep**. Cannot access user data. Current process is whatever was running when the IRQ fired — unrelated.

Golden rule: code reachable from an ISR must not sleep → no mutexes/semaphores in ISRs, only spinlocks.

### 5.3 Kernel ↔ user data transfer

```c
unsigned long copy_to_user  (void __user *to, const void *from, unsigned long n);
unsigned long copy_from_user(void *to, const void __user *from, unsigned long n);
```
Both return number of bytes that could NOT be copied (0 on success). **Never** just deref a user pointer in kernel code.

### 5.4 Modules

| Command | Purpose |
|---|---|
| `modprobe foo` | insert module (resolves deps) |
| `insmod foo.ko` | low-level insert |
| `rmmod foo` | remove (only if refcount = 0) |
| `lsmod` | list loaded modules |

Why modules? Add code to a running kernel without rebooting; load drivers only when hardware present (saves memory).

### 5.5 Locking inside the kernel

| Primitive | Sleeps? | Use in IRQ? | API |
|---|---|---|---|
| Mutex / semaphore | YES | NO | `mutex_lock` / `mutex_unlock`, `DEFINE_MUTEX` |
| Spinlock | NO (busy-wait) | YES | `spin_lock` / `spin_unlock`, `spin_lock_init` |
| RW semaphore | YES | NO | `down_read`, `down_write`, `up_read`, `up_write` |

Even data shared **only** between two process-context kernel threads still needs locks on SMP — they can truly run in parallel on different CPUs.

### 5.6 `/proc` filesystem

Virtual directory; files have no on-disk existence. Read/write on a `/proc` file calls a kernel callback. Standard mechanism for kernel↔user information (debug, config, statistics).

### 5.7 Kernel source tree

| Dir | Contents |
|---|---|
| `drivers/` | device drivers, by category |
| `fs/` | file systems |
| `kernel/` | scheduling, process mgmt |
| `mm/` | memory management |
| `net/` | networking |
| `arch/` | arch-specific (asm) |
| `include/` | headers |

---

## Part 6 — Device Drivers (os_04)

### 6.1 User view

A device appears as a file in `/dev`. Manipulated through five syscalls:
- `open` — make available
- `read` — pull data
- `write` — push data
- `ioctl` — device-specific control (optional)
- `close` — make unavailable

### 6.2 Kernel view: `struct file_operations`

```c
#include <linux/fs.h>

static int     my_open  (struct inode *, struct file *);
static int     my_release(struct inode *, struct file *);   /* called on close */
static ssize_t my_read  (struct file *, char __user *, size_t, loff_t *);
static ssize_t my_write (struct file *, const char __user *, size_t, loff_t *);
static long    my_ioctl (struct file *, unsigned int cmd, unsigned long arg);

static const struct file_operations my_fops = {
    .owner          = THIS_MODULE,
    .open           = my_open,
    .release        = my_release,
    .read           = my_read,
    .write          = my_write,
    .unlocked_ioctl = my_ioctl,
};
```

Syscall ↔ field:

| Syscall | field |
|---|---|
| `open()` | `.open` |
| `read()` | `.read` |
| `write()` | `.write` |
| `ioctl()` | `.unlocked_ioctl` |
| `close()` | `.release`  ← **trap: not `.close`** |

Minimum mandatory operations: open, read, write, release. `ioctl` is optional.

### 6.3 Interrupt cycle for a device

1. Device raises IRQ.
2. CPU dispatches to vector → handler.
3. Handler:
   - Transfers data device↔kernel buffer.
   - Wakes processes blocked waiting for the transfer.
4. Handler **clears the device's interrupt bit** (mandatory; otherwise no further interrupts).

### 6.4 Top/bottom half split

- **Top half**: in the IRQ handler. Only does the urgent: copy data device↔kernel buffer; schedule a software interrupt to run the bottom half; clear the IRQ bit.
- **Bottom half**: scheduled later; still in interrupt context per these slides → still cannot sleep. Does the slow protocol/post-processing work and wakes waiting processes.

Why split? Interrupts must be short. Slow follow-up work moved out of the ISR keeps the system responsive.

---

## Part 7 — Processes (os_07)

### 7.1 Process states

```
new ──admit──► ready ──dispatch──► running ──exit──► terminated
                ▲                     │
                │                  pre-empt
                └───── wakeup ─────────┘ └── I/O wait ──► waiting
                                                          │
                                                       I/O done
```
Only one process per CPU is in `running` at any time.

### 7.2 Process Control Block (PCB)

Per-process kernel struct holding:
- Process state, PID
- Program counter, CPU registers
- Scheduling info (priority, queue pointers)
- Memory mgmt info (page tables, base/limit)
- Accounting (CPU used, time limits)
- I/O status (open files, devices)

Linux: `struct task_struct`. Windows: `EPROCESS` (kernel) + `PEB` (user), per-thread `TEB`.

Inspect a Linux process: `/proc/<pid>/`.

### 7.3 fork / exec / wait / exit

```c
#include <unistd.h>
pid_t fork(void);                      // returns 2× : 0 in child, child-pid in parent, -1 on error
int   execv(const char *path, char *const argv[]);    // replaces image; never returns on success
int   execve(const char *, char *const[], char *const[]);
pid_t wait(int *status);               // waits for ANY child
pid_t waitpid(pid_t pid, int *status, int opts);
void  _exit(int status);
void  exit(int status);                // libc — flushes stdio, runs atexit
```

Status macros: `WIFEXITED(s)`, `WEXITSTATUS(s)`, `WIFSIGNALED(s)`, `WTERMSIG(s)`.

Classic pattern:
```c
pid_t pid = fork();
if (pid == 0)       { execv("/bin/ls", argv); _exit(1); }   // child
else if (pid > 0)   { int s; wait(&s); }                    // parent
else                { perror("fork"); }
```

**fork doubles**: a loop `for (i=0;i<n;i++) fork();` produces **2ⁿ−1** child processes (total processes including parent = 2ⁿ).

### 7.4 Copy-on-write (COW)

After `fork`, parent and child share physical pages **read-only**. On first write either side gets a private copy of that page. Avoids copying the whole address space — especially when `exec` follows quickly.

### 7.5 Zombie, orphan, daemon

- **Zombie**: child has exited; parent hasn't `wait`ed yet. Entry remains in process table holding exit status. Leaks PID slot. Fix: `wait`/`waitpid`, or `signal(SIGCHLD, SIG_IGN)` so kernel auto-reaps.
- **Orphan**: parent died before child. Reparented to `init` (PID 1) which reaps it.
- **Daemon**: long-running background process detached from terminal. Created by double `fork` + `setsid`.

### 7.6 IPC

| Mechanism | Notes |
|---|---|
| **Pipes** | `pipe(int fd[2])`; one-way; FIFOs (named pipes) survive across unrelated processes |
| **Signals** | `kill`, `signal`, `sigaction`; e.g. `SIGINT`, `SIGCHLD`, `SIGTERM`, `SIGKILL` (uncatchable), `SIGSEGV` |
| **Shared memory** | `shmget/shmat`; fastest; needs explicit synchronisation |
| **Message queues** | `msgget/msgsnd/msgrcv` |
| **Sockets** | bidirectional; UNIX-domain or network |

### 7.7 Context switch

1. Trap to kernel (timer interrupt or syscall).
2. Save current process state into its PCB (registers, PC, stack pointer).
3. Update scheduler queues.
4. Pick next process.
5. Restore its PCB.
6. Return to user mode.

**Pure overhead** — no useful work. Cache + TLB get invalidated. **Why minimise**: 4–8 marks every year.

---

## Part 8 — Scheduling (os_08)

### 8.1 Criteria

| Metric | Definition | Optimise |
|---|---|---|
| CPU utilisation | fraction CPU busy | max |
| Throughput | jobs completed per time unit | max |
| Turnaround time | completion − arrival | min |
| Waiting time | turnaround − burst (= time in ready queue) | min |
| Response time | first-run − arrival | min |

Formulae:
```
Turnaround_i = Completion_i − Arrival_i
Waiting_i    = Turnaround_i − Burst_i
Response_i   = FirstRun_i − Arrival_i
Avg X        = (Σ X_i) / n
Throughput   = n / (maxCompletion − minArrival)
```

### 8.2 Algorithms

| Algorithm | Preempt? | Pick | Strength | Weakness |
|---|---|---|---|---|
| **FCFS** | No | Arrival order | Trivial, fair | **Convoy effect** |
| **SJF (non-preempt)** | No | Shortest next burst | Provably min average waiting | Burst unknown; long-job starvation |
| **SRTF (preempt SJF)** | Yes | Shortest remaining | Better avg wait | Same drawbacks + overhead |
| **Round Robin** | Yes (timer) | FIFO + quantum `q` | Good response time, fair | Quantum tuning |
| **Priority** | Either | Highest priority | Important first | Starvation → use **aging** |
| **Multilevel Queue** | Per queue | Inter-queue priority | Fits mixed workload | Rigid; no movement |
| **Multilevel Feedback Queue (MLFQ)** | Yes | Promote/demote by behaviour | Adapts to I/O vs CPU-bound | Tuning complex |

Burst-time prediction (SJF): `τ_{n+1} = α·t_n + (1−α)·τ_n`. α=1 → only last burst; α=0 → never adapt.

### 8.3 Worked example — FCFS

| Process | Burst | (all arrive 0) |
|---|---|---|
| P1 | 24 | |
| P2 | 3 | |
| P3 | 3 | |

Order P1, P2, P3:
```
|  P1            | P2 | P3 |
0               24   27   30
```
Waiting: P1=0, P2=24, P3=27 → **avg = 17**.

Order P2, P3, P1:
```
| P2 | P3 |  P1            |
0    3    6              30
```
Waiting: 0+3+6 → **avg = 3** → demonstrates convoy effect.

### 8.4 Worked example — SJF (non-preemptive)

| P | Arrival | Burst |
|---|---|---|
| P1 | 0 | 7 |
| P2 | 2 | 4 |
| P3 | 4 | 1 |
| P4 | 5 | 4 |

`t=0`: only P1 ready → run P1 to 7 (non-preempt).
`t=7`: ready = {P2(4), P3(1), P4(4)} → pick P3.
`t=8`: {P2(4), P4(4)} tie → FCFS picks P2.
`t=12`: P4.

```
|  P1           | P3 |  P2  |  P4  |
0               7    8     12     16
```
Waiting: P1=0, P2=8−2=6, P3=7−4=3, P4=12−5=7 → **avg = 4**.

### 8.5 Worked example — SRTF (preemptive SJF), same table

- t=0: P1 (rem 7).
- t=2: P2 arrives (4) < P1 rem (5) → switch.
- t=4: P3 arrives (1) < P2 rem (2) → switch.
- t=5: P3 done; P4 arrives. Remaining: P2=2, P4=4, P1=5 → P2.
- t=7: P2 done. P4=4, P1=5 → P4.
- t=11: P4 done → P1 (5 left).
- t=16: done.

```
| P1 | P2 | P3 | P2 |  P4  |  P1  |
0    2    4    5    7     11     16
```
Completion: P1=16, P2=7, P3=5, P4=11. Turnaround: 16, 5, 1, 6. Waiting (= turnaround − burst): 9, 1, 0, 2 → **avg = 3**.

### 8.6 Worked example — Round Robin, quantum q=4

Table from §8.3:
```
| P1 | P2 | P3 | P1 | P1 | P1 | P1 | P1 |
0    4    7   10   14   18   22   26   30
```
Waiting: P1=10−4=6 (paused 7..10), P2=4, P3=7 → **avg ≈ 5.67**.

RR favours response time, not waiting time.

### 8.7 Worked example — non-preemptive priority (lower number = higher)

| P | Burst | Prio |
|---|---|---|
| P1 | 10 | 3 |
| P2 | 1 | 1 |
| P3 | 2 | 4 |
| P4 | 1 | 5 |
| P5 | 5 | 2 |

Order: P2, P5, P1, P3, P4.
```
| P2 | P5    |  P1            | P3 | P4 |
0    1       6                16   18   19
```
Waiting: 0, 1, 6, 16, 18 → **avg = 8.2**.

### 8.8 Worked example — FCFS with blocking

P1: CPU 4, BLOCK 6, CPU 6. P2: CPU 2, BLOCK 12, CPU 3. P3: CPU 10. All arrive t=0, FCFS.

| t | 0–4 | 4–6 | 6–16 | 16–22 | 22–25 |
|---|---|---|---|---|---|
| Running | P1 | P2 | P3 | P1 | P2 |
| P1 | Run | Blocked | Blocked→Ready @ 10 | Run | Done |
| P2 | Ready | Run | Blocked→Ready @ 18 | Ready | Run |
| P3 | Ready | Ready | Run, Done @ 16 | — | — |

### 8.9 Multiprocessor

- **SMP** = all CPUs equal & self-scheduling.
- **Affinity**: soft (prefer current CPU) vs hard (`sched_setaffinity`). Keeps caches warm.
- **Load balancing**: push (kernel migrates from busy to idle) vs pull (idle CPU pulls work).

Linux: per-CPU ready queue + CFS (Completely Fair Scheduler) — tree of processes ordered by virtual runtime allocated so far; pick the leftmost (least runtime). Priorities = different rates of accumulating virtual runtime.

### 8.10 Common pitfalls

- Waiting time excludes I/O time — only ready-queue time.
- For preemptive algorithms recompute decisions on every arrival and completion.
- Tie-breaking: convention is FCFS.
- Priority convention: **lower number = higher priority** (Silberschatz). Check the question carefully.
- Starvation: SJF, priority. Cure: **aging**.

---

## Part 9 — Memory Management (os_05)

### 9.1 Address binding

| When | Means |
|---|---|
| Compile time | Absolute (MS-DOS `.com`) |
| Load time | Relocatable; loader patches addresses |
| Execution time | Needs MMU; enables swapping/paging |

Logical (program) vs physical (hardware) addresses; MMU translates at run time.

### 9.2 Fragmentation

- **External**: holes between allocations; collectively enough free space but no contiguous chunk.
- **Internal**: allocated block slightly larger than needed; unused tail wasted.
- Paging **eliminates external** but introduces internal (last-page slack).

Allocation strategies for variable-size holes:
- **First-fit** — scan from start, take first hole that fits.
- **Next-fit** — start where the last allocation ended.
- **Best-fit** — smallest hole that fits.
- **Buddy system** — only powers of 2; split and recombine.

### 9.3 Paging

- Logical addr = `<page number p, offset d>`; physical = `<frame f, offset d>`.
- Page table at index `p` gives frame `f` + control/protection bits.
- Page tables themselves live in memory → naive access doubles memory traffic. Cache MRU entries in the **TLB** (associative cache).
- **EMAT (Effective Memory Access Time)**:
  - Without TLB: `2T` (one table lookup + one data fetch).
  - With TLB hit-ratio h, lookup `t`: `EMAT = h(t+T) + (1−h)(t+2T) = t + (2−h)·T`.

Example: T=200 ns, t=2 ns, h=0.75 → `EMAT = 2 + 1.25·200 = 252 ns`.

### 9.4 Segmentation

- Logical addr = `<segment s, offset d>`.
- Segment table holds `<Control, Base, Limit>`.
- Check `d < Limit` → else **addressing error trap**.
- Physical = `Base + d`.
- Segments map to program structure: code (shareable, RO), data (per-instance), stack, symbol table.

### 9.5 Combined paging + segmentation

Logical = `<s, p, d>`. Segment table → base of page table; page-table lookup → frame; final addr = `<f, d>`. Used by Intel 80386 and later.

### 9.6 Virtual memory & demand paging

- Each PTE has **valid/invalid** bit. Access to invalid page → **page fault** → kernel's pager loads it from disk.
- **Page-fault rate** `p` required for ≤10% slowdown:
  - HDD (6 ms ≈ 100,000× RAM): `p < 10⁻⁶`
  - SSD (60 µs ≈ 1,000× RAM): `p < 10⁻⁴`
- `EAT = (1−p)·t_mem + p·t_pagefault`.

### 9.7 Page replacement

#### FIFO
Replace the page resident the longest. **Belady's anomaly**: more frames can produce **more** faults.

#### OPT (optimal)
Replace the page whose next reference is furthest in the future. **Not implementable**; lower bound only.

#### LRU
Replace the page unused for the longest time. Expensive to implement exactly (HW counter or stack).

#### Second-chance (Clock)
- HW sets a reference bit on each access.
- Walk FIFO order. If victim's ref-bit = 1: clear it and give second chance. If = 0: evict.

#### Worked FIFO trace (4 frames)

Reference: `7,1,0,3,0,2,6,4,5,3,6,2,4,2,6,1,7,0,1`. Initial four already filled `[7,1,0,3]`. Continue:

| Ref | Action | Frames |
|---|---|---|
| 0 | hit | [7,1,0,3] |
| 2 | miss, evict 7 | [2,1,0,3] |
| 6 | miss, evict 1 | [2,6,0,3] |
| 4 | miss, evict 0 | [2,6,4,3] |
| 5 | miss, evict 3 | [2,6,4,5] |
| 3 | miss, evict 2 | [3,6,4,5] |
| 6 | hit | [3,6,4,5] |
| 2 | miss, evict 6 | [3,2,4,5] |
| 4 | hit | [3,2,4,5] |
| 2 | hit | [3,2,4,5] |
| 6 | miss, evict 4 | [3,2,6,5] |
| 1 | miss, evict 5 | [3,2,6,1] |
| 7 | miss, evict 3 | [7,2,6,1] |
| 0 | miss, evict 2 | [7,0,6,1] |
| 1 | hit | [7,0,6,1] |

Total = **14 page faults** (including the 4 cold misses).

#### Stack algorithms
LRU and OPT do **not** suffer Belady's anomaly. FIFO does. Exam favourite.

### 9.8 Thrashing

CPU spends more time paging than executing. Detect: high disk I/O + low CPU.

| Symptom | Diagnosis |
|---|---|
| High disk + low CPU | **Thrashing** — reduce degree of multiprogramming |
| High CPU + low disk | Compute-bound load (fine) |
| Low CPU + low disk | Degree of multiprogramming too low — load more processes |

Countermeasures:
- **Working-set model** (Denning): WS(Δ) = pages touched in the last Δ references. Keep only WS in memory.
- **Page-Fault Frequency (PFF)**: if a process's fault rate > upper bound → give it more frames; < lower bound → take frames away.

### 9.9 Linux memory specifics

- Only 4 segments: kernel code, kernel data, user code, user data.
- 32-bit split: kernel ≥ `0xC0000000` (top 1 GB), user `0..0xBFFFFFFF` (3 GB).
- 64-bit: kernel ≥ `0x8000_0000_0000_0000`, user below.
- Kernel always mapped but protected (not unmapped) — so syscalls don't need to swap page tables.
- **Slab cache**: pool of pre-allocated pages reused for frequently allocated objects (inodes, dentries); `kmalloc` uses slab caches per size class.

---

## Part 10 — Synchronisation (os_06)

### 10.1 Critical-section problem

Solution criteria (must memorise):
1. **Mutual exclusion** — at most one in CS.
2. **Progress** — if none in CS, choice cannot be postponed forever; only candidates participate.
3. **Bounded waiting** — bound on number of others entering before a waiter is granted.

Assumptions: each process runs at non-zero speed; no assumption about relative speeds.

### 10.2 Race example (slide 6, count=5)

```
P: r1 = count       (r1=5)
P: r1 = r1 + 1      (r1=6)
C: r2 = count       (r2=5)
C: r2 = r2 - 1      (r2=4)
P: count = r1       (count=6)
C: count = r2       (count=4)   ← lost update
```

### 10.3 Naive 2-process attempt (broken)

```c
is_in[i] = FALSE;
do {
  while (is_in[j]);   // wait
  is_in[i] = TRUE;    // GAP — both can pass first while
  /* CS */
  is_in[i] = FALSE;
} while (1);
```
Fails mutual exclusion.

### 10.4 Peterson's algorithm (2 processes, software-only)

```c
do {
  wants_in[i] = TRUE;
  turn = j;
  while (wants_in[j] && turn == j);
  /* CS */
  wants_in[i] = FALSE;
} while (1);
```
Satisfies all three criteria *if* loads/stores are atomic. Modern CPUs reorder → memory barriers needed in practice.

### 10.5 Hardware support

```c
boolean TestAndSet(boolean *t) {     // atomic
    boolean old = *t; *t = TRUE; return old;
}
void Swap(boolean *a, boolean *b);   // atomic
```

Simple spinlock:
```c
do { while (TestAndSet(&lock)); /* CS */ lock = FALSE; } while (1);
```
Mutual exclusion: yes. **Bounded waiting: no** (starvation possible). On uniprocessor, *disabling interrupts* also works — but unacceptable on SMP (latency to coordinate cores, kills responsiveness).

### 10.6 Semaphores

```c
typedef struct { int count; Queue list; } Semaphore;

void wait(Semaphore *S) {
    S->count--;
    if (S->count < 0) { add caller to S->list; sleep(); }
}
void signal(Semaphore *S) {
    S->count++;
    if (S->count <= 0) { wakeup(remove from S->list); }
}
```
- `wait`/`signal` must themselves be atomic (short spinlock or disabled IRQs).
- After this implementation, `S->count` can be **negative**; its magnitude = number of blocked processes.
- **Counting semaphore**: count ≥ 0 unrestricted.
- **Binary semaphore (mutex)**: count ∈ {0,1}; equivalent to counting initialised to 1.

Linux kernel mapping: `mutex_lock` = `wait`; `mutex_unlock` = `signal`. `down_read`/`down_write` = RW semaphore.

### 10.7 Bounded buffer (producer/consumer)

```c
sem_t mutex = 1, empty = N, full = 0;

// Producer
wait(empty); wait(mutex);
buf[in] = item; in = (in+1) % N;
signal(mutex); signal(full);

// Consumer
wait(full); wait(mutex);
item = buf[out]; out = (out+1) % N;
signal(mutex); signal(empty);
```
Always acquire the resource-counting semaphore (`empty`/`full`) **before** `mutex`, else deadlock.

### 10.8 Readers / Writers (readers-preference)

```c
sem_t mutex = 1, wrt = 1; int read_count = 0;

// Writer
wait(wrt); /* write */ signal(wrt);

// Reader
wait(mutex);
read_count++;
if (read_count == 1) wait(wrt);   // first reader blocks writers
signal(mutex);
/* read */
wait(mutex);
read_count--;
if (read_count == 0) signal(wrt); // last reader unblocks writers
signal(mutex);
```
Multiple readers concurrently. Writers exclusive. **Starves writers** under continuous reads.

### 10.9 Deadlock with semaphores

```c
S = Q = 1;
P1: wait(S); wait(Q); ...; signal(Q); signal(S);
P2: wait(Q); wait(S); ...; signal(S); signal(Q);
```
Interleave so each takes one → both block. Cure: consistent ordering.

### 10.10 Priority inversion

Low-priority task holds a lock the high-priority task needs; a medium-priority task preempts the low holder → high waits indefinitely. Famous case: Mars Pathfinder. Standard cure: **priority inheritance** (lock's holder temporarily inherits the highest waiter's priority).

### 10.11 Missing-wakeup problem

If a thread checks "should I sleep?" then is preempted before actually sleeping, a `wakeup` can be lost. Cure: kernel releases the lock *inside* `sleep()` after committing to sleep — atomic sleep-and-release. (This is what `pthread_cond_wait` does.)

---

## Part 11 — File Systems (os_09)

### 11.1 Logical vs physical view

- Logical (programmer): tree of files + read/write/mkdir.
- Physical: sequence of blocks on a device.
- OS bridges them.

Speed (not capacity) is the bottleneck.

### 11.2 File allocation methods

- **Contiguous**: file occupies consecutive blocks. Fast random access; external fragmentation; bad for growing files.
- **Linked**: each block holds pointer to next. No fragmentation; random access is O(n).
- **Indexed**: one **index block** per file holds all data-block pointers (like a page table). For large files, indirect index blocks point to more index blocks. In **Unix**, the index block is the **inode**.

Disk units: **sector** ≈ 512 B (= "block"); **cluster** = multiple sectors (factor of 1, 2, 4, …, 128).

### 11.3 FAT (Microsoft, exam-favourite case study)

- A single **File Allocation Table** stores a linked list of cluster indices per file. Each entry contains the index of the next cluster (or `FFFF` for end-of-chain).
- FAT16 disk layout:
  ```
  0           : Boot sector
  ...         : Other reserved
  FAT_begin   : FAT
  root_begin  : Root directory (64 × 32-byte entries = 2048 B = 4 sectors)
  data_begin  : Data
  ```
- Each root directory entry = 32 bytes (filename 8 + ext 3 + start cluster + length).
- **FAT16 limits**: max volume 2 GB, max file 2 GB, max files 65,460, filename 8+3.
- FAT32/exFAT raise the limits. NTFS / ext4 use B-trees for directories and bitmaps for free space.

Worked cluster-chain example:
```
Idx: 2    3    4    5    6    7    8    9    A    B    C    D    E    F   10
Val: 0003 0004 0006 0000 FFFF 0008 0009 FFFF 0000 0000 000F 0010 0000 000D FFFF
```
File A: 2→3→4→6. File B: 7→8→9. File C: C→F→D→10.

### 11.4 Caching, transactions, journalling

- Directory + recently-used blocks cached in RAM; periodically flushed.
- Crash before flush → inconsistency (why "shutdown properly" exists).
- **Journalling FS**: defines transaction points; log every write op; after crash replay log up to last transaction.

### 11.5 Disk access

`Disk access time = seek + latency + transfer`.
- **Seek**: head moves to correct track.
- **Latency**: rotational wait until block under head.
- **Transfer**: read/write data.

Sched algorithms (assume requests for cylinders X1, X2, …):

| Algorithm | Pick | Notes |
|---|---|---|
| **FCFS** | Order of arrival | Lots of movement |
| **SSTF** | Shortest seek next | Greedy; can starve edge tracks; **not** globally optimal |
| **SCAN** | Sweep to one edge then reverse | "Elevator" |
| **LOOK** | Like SCAN but reverse at last *request*, not edge | More efficient |

### 11.6 Swap space

- On a separate partition, *not* in a normal filesystem.
- No inodes/FAT — uses speed-optimised block algorithms; accepts space inefficiency.

### 11.7 Linux VFS

- Common interface for ext, vfat, NTFS, …
- Maintains inodes, dentry cache, superblocks (one per mount).
- All syscalls go through VFS, which dispatches to the underlying FS driver.

### 11.8 Linux disk scheduler

- **CFQ** (Completely Fair Queuing): per-process queue, served round-robin (SCAN inside each).
- **No-op**: FIFO; suitable for SSDs (uniform access — no benefit from reordering).

---

## Part 12 — Android specifics (os_10)

| Topic | Detail |
|---|---|
| APK format | Bytecode (DEX, run on Dalvik / ART). Native NDK code allowed but optional. |
| Compilation | Dalvik = JIT at app start. ART = AOT at install time. |
| Per-app UID | Each app = distinct Linux user — sandbox via standard Unix file permissions. |
| **Binder** | Kernel IPC driver. Single-copy *user-space to user-space*. Adds capability mechanism on top of RPC. Separate thread pool per system service. |
| **SELinux** | Adds mandatory access control on top of UIDs; protects root system services. |
| **Wakelocks** | Kernel aggressively suspends; drivers must explicitly prevent suspend to stay running. Per-resource (CPU, screen, keyboard). |
| **Alarm timers** | Wake a specific process out of suspend; it then grabs a wakelock to stay awake. |
| Lifecycle | OS may kill any app on memory pressure → app must persist/restore state. Started by user OR by message. |
| Network permission | Gated by group ID. Required for IP, BT, raw sockets. |

Android stack (canonical layering):
```
+----------------------------------------+
| Applications                           |
+----------------------------------------+
| Application Framework                  |
+----------------------------------------+
| Native libraries     | Android Runtime |
| (SurfaceFlinger,     | (ART / Dalvik)  |
|  OpenGL, SQLite, …)  |                 |
+----------------------------------------+
| Hardware Abstraction Layer             |
+----------------------------------------+
| Linux kernel (+ Binder, wakelocks,     |
| low-memory killer, alarm timer, ashmem)|
+----------------------------------------+
```

---

## Part 13 — Definitions you must have ready (4–6 mark questions)

| Term | One-liner |
|---|---|
| **Context switch** | Save current process state into PCB, load next process state from its PCB. |
| **Steps in a context switch** | Trap to kernel → save registers/PC/state to PCB → update queues → pick next → restore its PCB → return to user mode. |
| **Why minimise context switches** | Pure overhead; no work done; cache/TLB invalidated. |
| **Critical section** | Code that accesses shared state and must not be interleaved. |
| **Why sync errors are hard** | Non-deterministic; can't be reliably reproduced; testing only shows presence not absence; depends on scheduling/timing. |
| **Pointer in C** | Variable holding a memory address. Used for returning multiple values, pass-by-reference, dynamic data structures. |
| **Undefined behaviour** | Optimiser may delete checks; behaviour differs across compiler/run; exploitable (buffer overflow → arbitrary code execution). |
| **Paging vs segmentation** | Paging = fixed-size pages, hidden, internal fragmentation. Segmentation = variable-size logical units, visible to programmer, external fragmentation. |
| **Two swap-out criteria** | (1) LRU process; (2) lowest priority / longest blocked; alt: largest memory footprint. |
| **Thrashing diagnosis** | High disk + low CPU. Cure: lower degree of multiprogramming or grow working set. |
| **Effect of bypassing the OS for hardware access** | Stability (one buggy program crashes machine); security (any process can read/clobber others; no isolation). |
| **Why short kernel critical sections** | Kernel CSs often hold spinlocks with IRQs disabled — long sections hurt latency for all processes and can lose interrupts. |
| **Memory leak in kernel** | Kernel cannot restart → leaks accumulate over uptime → RAM exhaustion → panic. |
| **Why ISRs must be short** | Interrupts often disabled during ISR → other I/O blocked → latency-sensitive devices may lose data. |
| **Privileged instructions** | Those affecting other processes or hardware: set timer, clear memory, disable interrupts, modify device-status table, access I/O device. |
| **Is `printf` syscall-free?** | No — eventually issues `write` syscall; console is kernel-owned. |
| **Does every program have ≥1 thread?** | Yes — `main` itself runs as a thread (the main thread). |
| **Zombie** | Terminated child not yet `wait`ed. |
| **Orphan** | Child whose parent died — reparented to `init`. |
| **fork() shared state** | COW address space copy; open file descriptors duplicated; shared memory segments stay shared. |
| **Starvation-prone scheduling** | SJF, priority (without aging). FCFS, RR don't starve. |
| **Race condition with one process?** | Yes — multiple threads or signal interrupting RMW. |
| **Can a C compiler find races?** | No — depends on runtime interleaving. |
| **Testing prove absence of races?** | No (Dijkstra). |
| **Program vs process** | Program = passive code on disk; process = active executing instance with PCB and address space. |
| **Does `exec()` create a new process?** | No — replaces the address space of the calling process. |
| **Function pointer** | Pointer to executable code; passed as argument (callback, `qsort` comparator). |
| **`void *`** | Type-erased pointer for generic containers; must cast before deref / arithmetic. |
| **Pass-by-value vs reference** | Value = copy; reference (via pointer) = original. Only the latter sees modifications. |

---

## Part 14 — High-yield exam tricks

- **fork() count**: `for (i=0;i<n;i++) fork();` ⇒ **2ⁿ−1** *child* processes (total = 2ⁿ).
- **Page replacement traces**: tabulate; mark hit/miss; track victim; remember FIFO can have anomalies.
- **Privilege check**: set timer YES, read clock NO, clear memory YES, issue trap NO (the way IN), disable IRQs YES, modify dev table YES, switch mode YES (only via trap), access I/O YES.
- **VM swap-time arithmetic**: 200 KB @ 2 MB/s = 100 ms transfer + 15 ms latency = ~115 ms/direction.
- **TLB EMAT**: `EMAT = t + (2 − h)·T` for hit-ratio h and TLB lookup t.
- **fork race trace**: don't forget that *both* parent and child continue from the line after fork; output ordering is non-deterministic.

---

## Part 15 — Code examples in `code/`

| File | Demonstrates |
|---|---|
| `week2_dynamic_array.c` | VLA (`char array[size]` with runtime size); printing past last element |
| `week2_string_pitfalls.c` | `strncpy` with wrong length; off-by-one in NUL termination |
| `week3_recap_prev_weeks.c` | `int*`, `int[]`/`int*` decay, `char*`, `malloc`/`free` |
| `week3_function_pointer_example.c` | typedef'd callback `cb_t`; passing function as arg |
| `week3_list_and_string_example.c` | Building a 2-node linked list; `strcpy`+`strcat` into malloc'd buf |
| `week4_thread_join.c` | Two pthreads racing on stdout; effect of *omitting* `pthread_join` |
| `week4_race_condition.c` | Unprotected `g++` from two threads → final < 200000 |
| `week4_mutex.c` | Same code but wrapped in `pthread_mutex_lock`/`unlock` → correct result |
| `client.c` | TCP client: `getaddrinfo` loop, write length + data |
| `bufferServer.c` | TCP server, **one detached thread per connection**, bounded circular buffer protected by mutex |
| `bufferServerFaulty.c` | Same with deliberate bug to find |
| `week4_sockets/server.c` | Simple non-threaded TCP echo server: socket→bind→listen→accept loop |
| `week4_server_threaded/serverThreaded.c` | Threaded version with one detached pthread per connection; mutex protecting `isExecuted`; **demonstrates pitfall of sleeping in a critical section** (`scanf` while holding lock) |
| `week8_processes/fork.c` | Canonical `fork()` example with `wait`/`WEXITSTATUS` |
| `week8_processes/exec.c` | `vfork() + execv()` pair (child → exec; parent waits to die first) |
| `week8_processes/threadtest.c` | Pass a `char*` to a thread; safe because string literals live forever |
| `week8_processes/threadtestInt.c` | Pass an `int*` — only safe because main `join`s; warning about argument lifetime |
| `week8_processes/race.c` | 6 threads multiplying a shared `product`; `#define DO_LOCK` toggles correctness |
| `modules/helloWorld.c` | Minimal kernel module: `init_module` + `cleanup_module` + `printk` |
| `modules/helloWorldPlusSymbol.c` | Same, but uses `extern int foo;` symbol from another module |
| `procFile/kernelWrite.c` | `/proc` file accepting commands; `DECLARE_RWSEM` protects two counters |
| `memory/kernelRead.c` + `readData.c` | Kernel writes structs via `copy_to_user`; user-space reads them |
| `week10_deviceDriver/charDeviceDriver.c` | Full char-device driver: `register_chrdev`, `class_create`, `device_create`, `unlocked_ioctl`, `put_user`, exclusive-open via `Device_Open` counter and `DEFINE_MUTEX` |
| `week10_deviceDriver/ioctl.c` | User-space client that opens the device and issues `ioctl(fd, RESET_COUNTER, 0)` |
| `assignmentns/ex1.pdf` + `server.c` | **Coursework 1**: thread-safe firewall server with `processRequest`, nested `pthread_rwlock_t` per rule, valgrind-clean |
| `assignmentns/ex2 (1).pdf` + `ex2Solutions/firewallExtension.c` + `firewallSetup.c` | **Coursework 2**: kernel module + user-space tool; netfilter `NF_INET_LOCAL_OUT` hook, `/proc/firewallExtension`, `DECLARE_RWSEM`, `DEFINE_SEMAPHORE`, single-open semantics with `-EAGAIN` |

---

## Part 16 — Common code patterns to memorise

#### Read a file char by char
```c
FILE *fp = fopen("in.txt", "r");
if (!fp) { perror("fopen"); exit(1); }
int c; while ((c = getc(fp)) != EOF) putc(c, stdout);
fclose(fp);
```

#### Allocate, populate, free
```c
int n = N;
int *p = malloc(n * sizeof *p);
if (!p) { perror("malloc"); exit(1); }
for (int i = 0; i < n; i++) p[i] = i;
/* use */
free(p);
```

#### Singly-linked list traverse + free
```c
Node *cur = head;
while (cur) {
    Node *next = cur->next;
    free(cur->name);
    free(cur);
    cur = next;
}
```

#### Priority enqueue
```c
int enqueue(NODE **queue, NODE *p) {
    while (*queue && (*queue)->priority >= p->priority)
        queue = &(*queue)->next;    // walk past higher/equal
    p->next = *queue;
    *queue = p;
    return 0;
}
```

#### Producer/consumer with one mutex
```c
pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
int requests[N], count = 0;

void *producer(void *_) {
    for (;;) {
        int v = get_input();              // outside lock
        pthread_mutex_lock(&m);
        if (count < N) requests[count++] = v;
        pthread_mutex_unlock(&m);
    }
}
void *consumer(void *_) {
    for (;;) {
        int v, have = 0;
        pthread_mutex_lock(&m);
        if (count > 0) { v = requests[--count]; have = 1; }
        pthread_mutex_unlock(&m);
        if (have) handle(v);              // outside lock
    }
}
```

#### Read-write lock list (max parallelism)
```c
pthread_rwlock_t lock = PTHREAD_RWLOCK_INITIALIZER;

int contains(int v) {
    pthread_rwlock_rdlock(&lock);
    int r = list_search(v);
    pthread_rwlock_unlock(&lock);
    return r;
}
void insert(int v) {
    pthread_rwlock_wrlock(&lock);
    list_insert(v);
    pthread_rwlock_unlock(&lock);
}
```

#### Kernel driver skeleton
```c
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/uaccess.h>

static ssize_t my_read(struct file *f, char __user *buf, size_t n, loff_t *off){
    char k[64] = "hello\n";
    size_t len = strlen(k);
    if (*off >= len) return 0;
    if (n > len - *off) n = len - *off;
    if (copy_to_user(buf, k + *off, n)) return -EFAULT;
    *off += n;
    return n;
}
static const struct file_operations fops = {
    .owner = THIS_MODULE,
    .read  = my_read,
};
static int __init my_init(void){ /* register */ return 0; }
static void __exit my_exit(void){ /* unregister */ }
module_init(my_init); module_exit(my_exit);
MODULE_LICENSE("GPL");
```

#### fork-exec-wait
```c
pid_t pid = fork();
if (pid < 0)        { perror("fork"); exit(1); }
else if (pid == 0)  { execl("/bin/ls", "ls", "-l", (char*)NULL); _exit(127); }
else                { int s; waitpid(pid, &s, 0);
                      if (WIFEXITED(s)) printf("exit %d\n", WEXITSTATUS(s)); }
```

---

## Part 17 — Coursework patterns (high-value, examined in practice)

These are the patterns from the two assignments. The exam draws on them directly — same APIs, same locking, same memory rules.

### 17.1 The `processRequest` pattern (Ex1 firewall server)

```c
char *processRequest(char *request);
```
- `request` is owned by caller. Don't modify it; if you need a copy, `strdup`.
- **Return value MUST be heap-allocated** (use `strdup` for constants).
- Caller is responsible for `free`ing the return value.
- Must be **thread-safe** AND **maximise parallelism**.
- Must have **no memory leaks** under valgrind except the response.

Single dispatch:
```c
switch (request[0]) {
case 'A': return addRule(skipSpace(request));
case 'C': return checkConnection(skipSpace(request));
case 'D': return deleteRule(skipSpace(request));
case 'L': return listRules();      // read-only → rdlock
case 'R': return listRequests();   // read-only → rdlock
case 'F': deleteAllLists(); return strdup("All rules deleted");
default:  return strdup("Illegal request");
}
```

### 17.2 Nested rwlock for max parallelism (Ex1)

The firewall server uses a **two-level lock** structure:
- A global `pthread_rwlock_t mut` over the rule list.
- Each rule has **its own** `pthread_rwlock_t connectionLock` over its list of matched connections.

So when listing one rule's connections, only that rule's writers are blocked — other rules remain readable in parallel.

```c
struct firewallRule_t {
    int ipaddr1[4], ipaddr2[4], port1, port2;
    pthread_rwlock_t connectionLock;   // ← per-rule lock
    struct connection_t *connections;
};

// Inside L (list):
pthread_rwlock_rdlock(&mut);
for (each rule) {
    pthread_rwlock_rdlock(&rule->connectionLock);
    /* read this rule's connections */
    pthread_rwlock_unlock(&rule->connectionLock);
}
pthread_rwlock_unlock(&mut);
```

Lock conventions:
- **A** (add rule): `wrlock(&mut)`, push at head, unlock.
- **C** (check): `rdlock(&mut)`, search; on match `wrlock(&rule->connectionLock)`, add connection, unlock both.
- **D** (delete): `wrlock(&mut)`, unlink rule from list, **unlock first** (lock granularity!), then free contents.
- **L**, **R**: rdlock the appropriate list.
- **F** (free all): only called when no other requests in flight (per spec) → no locking needed.

### 17.3 Memory rules from the assignment

No leaks are allowed apart from each `processRequest` response. Leak tests delete all rules, free every response and expect valgrind to report *All heap blocks were freed -- no leaks are possible*.

Take-home: every `malloc`/`strdup`/`realloc` in your code must be matched by a `free` somewhere, with the sole exception of the `processRequest` return value (caller's job).

### 17.4 Kernel module skeleton (Ex2 + week10 driver)

```c
#include <linux/module.h>
#include <linux/kernel.h>

MODULE_AUTHOR("Your Name");
MODULE_DESCRIPTION("What it does");
MODULE_LICENSE("GPL");

int init_module(void) {
    printk(KERN_INFO "module loaded\n");
    return 0;          // ≠ 0 means load failure
}

void cleanup_module(void) {
    printk(KERN_INFO "module unloaded\n");
}
```

Build with `make` against the kernel headers (Makefile uses `obj-m += foo.o`).
Load: `sudo insmod foo.ko`. Unload: `sudo rmmod foo`. Inspect: `lsmod`, `dmesg | tail`.

`printk` levels: `KERN_INFO`, `KERN_ALERT`, `KERN_WARNING`, `KERN_ERR`. Output goes to `/var/log/kern.log` and is visible via `dmesg`.

### 17.5 `/proc` file skeleton (from procFile/kernelWrite.c + ex2)

```c
#include <linux/proc_fs.h>
#define PROC_ENTRY_FILENAME "myfile"

static struct proc_dir_entry *Our_Proc_File;

static ssize_t kernelWrite(struct file *f, const char __user *buf,
                           size_t count, loff_t *off) {
    char *kbuf = kmalloc(count, GFP_KERNEL);
    if (!kbuf) return -ENOMEM;
    if (copy_from_user(kbuf, buf, count)) { kfree(kbuf); return -EFAULT; }
    /* process kbuf */
    kfree(kbuf);
    return count;            // success returns bytes consumed
}

static int procfs_open(struct inode *i, struct file *f) {
    try_module_get(THIS_MODULE);
    return 0;
}
static int procfs_close(struct inode *i, struct file *f) {
    module_put(THIS_MODULE);
    return 0;
}

const struct proc_ops fops = {
    .proc_write   = kernelWrite,
    .proc_read    = NULL,           // can also implement read
    .proc_open    = procfs_open,
    .proc_release = procfs_close,
};

int init_module(void) {
    Our_Proc_File = proc_create_data(PROC_ENTRY_FILENAME, 0644,
                                     NULL, &fops, NULL);
    if (!Our_Proc_File) return -ENOMEM;
    return 0;
}
void cleanup_module(void) {
    remove_proc_entry(PROC_ENTRY_FILENAME, NULL);
}
```

Single-byte input shortcut (no malloc needed):
```c
char cmd;
if (get_user(cmd, buf)) return -EFAULT;     // get_user / put_user for 1-8 bytes
```

### 17.6 Kernel-side data transfer

| Function | Direction | When |
|---|---|---|
| `copy_to_user(dst_u, src_k, n)` | kernel → user | bulk transfer to user buffer |
| `copy_from_user(dst_k, src_u, n)` | user → kernel | bulk read from user buffer |
| `put_user(val, ptr_u)` | kernel → user | single scalar (`u8`/`u16`/`u32`/`u64`) |
| `get_user(val, ptr_u)` | user → kernel | single scalar |

All return **0 on success**, non-zero (= bytes not copied) on fault. On fault: `return -EFAULT;` after cleanup.

### 17.7 Kernel memory allocation

| Function | Use |
|---|---|
| `kmalloc(size, GFP_KERNEL)` | normal allocation; may sleep |
| `kmalloc(size, GFP_ATOMIC)` | allocation from interrupt context; will not sleep |
| `kzalloc(...)` | zero-initialised |
| `kfree(ptr)` | release |

Use `GFP_KERNEL` for process-context kernel code; `GFP_ATOMIC` for IRQ/spinlock-held code.

### 17.8 Kernel locking quick reference

```c
/* Read-write semaphore (sleeping) */
DECLARE_RWSEM(mylock);
down_read(&mylock);  /* readers */          up_read(&mylock);
down_write(&mylock); /* exclusive writer */  up_write(&mylock);

/* Counting semaphore */
DEFINE_SEMAPHORE(devLock, 1);   // counting sem, initial count = 1
down(&devLock);                 // wait
up(&devLock);                   // signal

/* Mutex (sleeping) */
DEFINE_MUTEX(devLock);
mutex_lock(&devLock);
mutex_unlock(&devLock);

/* Spinlock (busy-wait, safe in IRQ) */
spinlock_t lock;
spin_lock_init(&lock);
spin_lock(&lock); /* ... */ spin_unlock(&lock);
```

**Use a spinlock if** the critical section is reachable from an IRQ handler or you hold it while interrupts are disabled. Otherwise use a mutex or rwsem.

### 17.9 Exclusive-open pattern (ex2 + week10 char device)

Only one process may hold the device/file open at a time:
```c
DEFINE_SEMAPHORE(devLock, 1);
static int counter = 0;

static int procfs_open(struct inode *i, struct file *f) {
    int res = 0;
    down(&devLock);
    if (counter)  res = -EAGAIN;   // already open
    else          counter++;
    up(&devLock);
    return res;
}
static int procfs_close(struct inode *i, struct file *f) {
    down(&devLock); counter--; up(&devLock);
    return 0;
}
```
- Return `-EAGAIN` if busy (or `-EBUSY` — character driver in week10 uses `-EBUSY`).

### 17.10 Character device driver skeleton (week10)

```c
#include <linux/cdev.h>
#include <asm/uaccess.h>

#define DEVICE_NAME "chardev"

int        majorNum;
dev_t      devNo;
struct class *pClass;

static int     device_open  (struct inode *, struct file *);
static int     device_release(struct inode *, struct file *);
static ssize_t device_read  (struct file *, char *, size_t, loff_t *);
static ssize_t device_write (struct file *, const char *, size_t, loff_t *);
static long    device_ioctl (struct file *, unsigned int, unsigned long);

static struct file_operations fops = {
    .read           = device_read,
    .write          = device_write,
    .open           = device_open,
    .release        = device_release,
    .unlocked_ioctl = device_ioctl,
};

int init_module(void) {
    majorNum = register_chrdev(0, DEVICE_NAME, &fops);   // 0 → auto-assign
    if (majorNum < 0) return majorNum;

    devNo = MKDEV(majorNum, 0);                          // combine major+minor

    pClass = class_create(DEVICE_NAME);                  // /sys/class/chardev/
    if (IS_ERR(pClass)) { unregister_chrdev_region(devNo, 1); return -1; }

    if (IS_ERR(device_create(pClass, NULL, devNo, NULL, DEVICE_NAME))) {
        class_destroy(pClass);
        unregister_chrdev_region(devNo, 1);
        return -1;
    }
    return 0;
}

void cleanup_module(void) {
    device_destroy(pClass, devNo);
    class_destroy(pClass);
    unregister_chrdev(majorNum, DEVICE_NAME);
}
```

`ioctl` handler:
```c
static long device_ioctl(struct file *f, unsigned int num, unsigned long arg) {
    switch (num) {
    case RESET_COUNTER: counter = 0; return 0;
    default:            return -EINVAL;
    }
}
```
User-space calls `ioctl(fd, RESET_COUNTER, 0);` — see `code/week10_deviceDriver/ioctl.c`.

`device_read` using `put_user`:
```c
while (length && *msg_Ptr) {
    if (put_user(*msg_Ptr++, buffer++)) return -EFAULT;
    length--; bytes_read++;
}
return bytes_read;
```

### 17.11 Netfilter hook (ex2 firewall extension)

```c
#include <linux/netfilter.h>
#include <linux/netfilter_ipv4.h>
#include <net/tcp.h>

static unsigned int FirewallHook(void *priv, struct sk_buff *skb,
                                 const struct nf_hook_state *state) {
    struct sock *sk = skb->sk;
    if (!sk) return NF_ACCEPT;
    if (sk->sk_family != AF_INET && sk->sk_family != AF_INET6) return NF_ACCEPT;

    struct tcphdr *tcp = tcp_hdr(skb);
    if (!tcp) return NF_ACCEPT;
    if (tcp->syn) {                              // new connection starting
        int port = htons(tcp->dest);
        if (in_irq() || in_softirq() || !get_task_mm(current))
            return NF_ACCEPT;                    // can't inspect user context now
        if (!allowConnection(port)) {
            tcp_done(sk);                        // terminate immediately
            return NF_DROP;
        }
    }
    return NF_ACCEPT;
}

static struct nf_hook_ops hook = {
    .hook     = FirewallHook,
    .pf       = NFPROTO_INET,
    .priority = NF_IP_PRI_FIRST,
    .hooknum  = NF_INET_LOCAL_OUT,               // outgoing packets
};

int init_module(void) {
    return nf_register_net_hook(&init_net, &hook);
}
void cleanup_module(void) {
    nf_unregister_net_hook(&init_net, &hook);
}
```

Verdicts: `NF_ACCEPT`, `NF_DROP`, `NF_STOLEN`, `NF_QUEUE`, `NF_REPEAT`.
Hook points: `NF_INET_LOCAL_IN`, `NF_INET_LOCAL_OUT`, `NF_INET_FORWARD`, `NF_INET_PRE_ROUTING`, `NF_INET_POST_ROUTING`.

### 17.12 Finding the executable that owns a packet (ex2 hint)

Inside the netfilter hook, `current` points to the process struct of the task that generated the packet (only valid in process context):
```c
pid_t pid = current->pid;
snprintf(path, FILESIZE, "/proc/%d/exe", pid);
kern_path(path, LOOKUP_FOLLOW, &p);     // follow the symlink
/* walk p.dentry up to root, collecting names */
path_put(&p);
```

### 17.13 Kernel error codes (return as negative ints)

| Code | Meaning | Typical use |
|---|---|---|
| `-EPERM` | Operation not permitted | permission denied |
| `-ENOENT` | No such file/entry | missing resource |
| `-EAGAIN` | Try again | resource temporarily unavailable |
| `-ENOMEM` | Out of memory | kmalloc failed |
| `-EFAULT` | Bad address | copy_to/from_user failed |
| `-EBUSY` | Device busy | exclusive-open denied |
| `-EINVAL` | Invalid argument | unknown ioctl, bad input |
| `-ENOSYS` | Not implemented | placeholder |

User space sees positive values in `errno` after these are returned. `perror`/`strerror` to display.

### 17.14 vfork (alternative to fork)

```c
pid_t pid = vfork();      // like fork(), but parent BLOCKS until child execs or exits
```
- Child shares parent's address space (not COW).
- Child must call `_exit` or `exec*` — must not return from the calling function or modify variables.
- Cheaper than `fork` historically, but COW has made `fork` cheap enough that `vfork` is mostly obsolete.

### 17.15 Threads + arg lifetime gotcha (`threadtest.c` vs `threadtestInt.c`)

Passing a `char*` works easily because the C string literal lives forever:
```c
pthread_create(&t, NULL, fn, *(argv+1));   // argv strings live for program duration
```
Passing an int by address is fragile:
```c
int val = atoi(argv[1]);
pthread_create(&t, NULL, fn, (void *)&val); // OK only because main waits via join
```
If `main` had returned before the thread read `*val`, the stack frame would be gone. **Rule**: for thread args, either pass a malloc'd struct or rely on the caller staying alive (only safe when followed by `pthread_join`).

### 17.16 Makefile patterns (from week3_hello_makefile)

```makefile
CFLAGS = -Wall -Werror -g -fdiagnostics-color=always
TARGETS = helloWorld

all: helloWorld

# explicit rule
helloWorld: helloWorld.o functionFile.o
	$(CC) $(CFLAGS) -o $@ $^

# pattern rule — every .o is built from its .c
%.o: %.c
	$(CC) -c $(CFLAGS) $<

clean:
	rm -f $(TARGETS) *.o *.i
```

Automatic variables:
- `$@` — the target
- `$^` — all prerequisites
- `$<` — the **first** prerequisite (used in pattern rules where there's typically one)
- `$?` — prerequisites newer than the target

Recursive vs simple assignment:
- `=` is **lazy** (evaluated on use, may recurse)
- `:=` is **immediate** (evaluated at parse time)

### 17.17 `getline` pattern for reading lines (firewallSetup)

```c
FILE *fp = fopen(name, "r");
size_t len = 0;
char *line = NULL;
while (getline(&line, &len, fp) != -1) {
    /* process line — \n still attached if present */
}
free(line);   // getline malloc's the buffer
fclose(fp);
```
- `getline` reallocates `line` as needed. You must `free(line)` at the end.
- Returns `-1` on EOF or error.

### 17.18 `stat` for checking file properties (firewallSetup)

```c
#include <sys/stat.h>
struct stat sb;
if (stat(filename, &sb) == -1) { /* not found */ }
if (sb.st_mode & S_IXUSR) { /* executable by owner */ }
// S_IXGRP, S_IXOTH for group/other
// S_IRUSR/S_IWUSR for read/write
```

---

## Part 18 — Things commonly seen but easy to forget

### 18.1 `register_chrdev` major numbers

- `register_chrdev(0, name, &fops)` returns the *auto-assigned* major number (positive) or a negative errno.
- `register_chrdev(N, name, &fops)` registers explicitly under major N.
- `unregister_chrdev(major, name)` pairs with it.

### 18.2 `MKDEV` and dev_t

- `dev_t` is a 32-bit type holding both major (top 12 bits) and minor (bottom 20 bits) numbers.
- `MKDEV(major, minor)` builds a `dev_t`.
- `MAJOR(dev)` and `MINOR(dev)` extract.

### 18.3 The class_create / device_create pair

Modern Linux uses sysfs to expose devices to userspace:
```
class_create("chardev")  →  /sys/class/chardev/
device_create(class, parent, devNo, drvdata, "chardev")
                          →  /sys/class/chardev/chardev/   AND  /dev/chardev (via udev)
```
Always pair create with destroy in cleanup_module, in reverse order.

### 18.4 `try_module_get` / `module_put`

Bumps and decrements the module reference count. If the count is non-zero, `rmmod` refuses to unload. Use in `open`/`release` to prevent rmmod while file descriptors are still in use.

### 18.5 Threaded server pattern with detached threads

Detached threads auto-free their resources — no `pthread_join` needed:
```c
pthread_attr_t a;
pthread_attr_init(&a);
pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED);
pthread_create(&tid, &a, handler, arg);
```
- Always free `arg` inside the thread (the caller hands ownership over).
- Always `close(fd)` inside the thread before exiting (else fd leak).

---

### Cross-cutting cheat-sheet (one-liners)

| Concept | Key Fact |
|---|---|
| Function pointer | `ret (*name)(arg_types);` |
| `void*` rule | Cast before deref or arithmetic |
| 2D array layout | Row-major; `&a[0][0]` is `int*`, `a` decays to `int(*)[COL]` |
| `pthread_create` signature | `(pthread_t*, attr, void*(*)(void*), void*)` |
| `pthread_join` purpose | Block until thread finishes; reap |
| Race fix | Mutex around critical section |
| 4 deadlock conditions | Mutual exclusion, hold-and-wait, no preemption, circular wait |
| Cond var pairing | Always with a mutex; wait in `while` loop |
| `pthread_cond_wait` | Atomically releases mutex + sleeps; reacquires on wake |
| Socket server order | socket → bind → listen → accept |
| Socket client order | socket → connect → read/write → close |
| File mode `"w"` | Truncates! |
| `fseek` whence | 0=start, 1=current, 2=end |
| `argv[0]` | Program name |
| Makefile rule | `target: deps` then `<TAB>command` |
| Include guard | `#ifndef X / #define X / … / #endif` |
| Microkernel example | MINIX, L4 |
| VMware | Full virtualisation; user-mode process on host |
| Xen | Paravirtualisation; guest kernel modified |
| Belady's anomaly | FIFO only — LRU and OPT are stack algorithms |
| EMAT (TLB) | `t + (2 − h)·T` |
| Page-fault tolerance | HDD: p < 10⁻⁶; SSD: p < 10⁻⁴ |
| Negative semaphore count | Magnitude = number of waiters |
| fork in loop | 2ⁿ − 1 children, 2ⁿ total |
| Driver "close" callback | `.release`, not `.close` |
| Clear interrupt bit | Mandatory at end of ISR |
| Linux scheduler | CFS — tree by virtual runtime; priorities weight rate |
| Convoy effect | FCFS with one long job blocking short ones |
| Aging | Promote a process's priority based on waiting time |
| SJF optimal | For *average waiting time* only |
| Disk access | seek + latency + transfer |
| inode | Unix index block holding data-block pointers |
| FAT | Microsoft alternative — linked list via a central table |
| Binder | Android kernel IPC: single-copy user↔user + capabilities |
| Wakelock | Prevents Android kernel from suspending |
| Per-app UID | Android sandbox via standard Linux file perms |
| `processRequest` rule | Return value malloc'd; caller frees; everything else freed by callee |
| Per-resource rwlock | List rwlock + per-element rwlock = max parallelism |
| Kernel rwsem | `DECLARE_RWSEM(x); down_read(&x); up_read(&x); down_write(&x); up_write(&x);` |
| Kernel counting sem | `DEFINE_SEMAPHORE(x, n); down(&x); up(&x);` |
| `/proc` ops struct | `struct proc_ops { .proc_read, .proc_write, .proc_open, .proc_release }` |
| `proc_create_data` | Create `/proc/name`; pair with `remove_proc_entry` in cleanup |
| Kernel single-byte I/O | `get_user(c, ptr)` / `put_user(c, ptr)` (no malloc needed) |
| Kernel bulk I/O | `copy_from_user`, `copy_to_user` — return 0 on success |
| Kernel alloc | `kmalloc(n, GFP_KERNEL)` (may sleep) / `GFP_ATOMIC` (IRQ); `kfree` |
| Exclusive open | `down(&devLock); if(counter) res=-EAGAIN; else counter++; up(&devLock);` |
| Major number | `register_chrdev(0, name, &fops)` returns major; `MKDEV(major, minor)` → `dev_t` |
| Netfilter hook | `nf_register_net_hook(&init_net, &ops)`; verdicts `NF_ACCEPT` / `NF_DROP` |
| Makefile auto-vars | `$@` target, `$^` all deps, `$<` first dep |
| `getline` rule | Reallocates buffer; must `free(line)` at end |
| `printk` log | `/var/log/kern.log`; view with `dmesg` |
| `module_get/put` | Reference count; prevents `rmmod` while in use |
| Module commands | `modprobe`/`insmod`/`rmmod`/`lsmod` |
| `vfork` vs `fork` | vfork blocks parent until child execs/exits; child shares parent address space |
