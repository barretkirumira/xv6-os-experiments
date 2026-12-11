# Exploring xv6: Operating Systems Experiments

**Course:** CS 4420 - Operating Systems  
**Institution:** Ohio University  
**Semester:** Fall 2026  
**Project:** Extra Credit - Exploring xv6

## Overview

This project explores four operating system concepts by
modifying the xv6 RISC-V teaching operating system and
comparing its original behavior with modified implementations.

Each experiment is maintained on an independent Git branch
to isolate the effects of individual kernel modifications.

## Experiments

| Topic | Original Implementation | Modified Implementation |
|---|---|---|
| CPU Scheduling | Round Robin | Non-preemptive FCFS |
| Physical Memory Management | LIFO free-page allocation | FIFO free-page allocation |
| File Systems | First-fit block allocation | Next-fit block allocation |
| Interprocess Communication | 512-byte pipe buffer | 2048-byte pipe buffer |

## Development Environment

- Windows Subsystem for Linux (WSL)
- Ubuntu 22.04.5 LTS
- QEMU 6.2.0
- RISC-V GCC 11.4.0
- Single-core execution (CPUS=1)
- C programming language

The project uses upstream xv6 commit `74c1eba` for
compatibility with the installed QEMU version.

The latest upstream revision required a newer QEMU version.

## Repository Structure

| Experiment | Baseline Branch | Modified Branch |
|---|---|---|
| CPU Scheduling | `baseline-tested` | `feature/fcfs` |
| Memory Management | `baseline-memory-tested` | `feature/fifo-memory` |
| File Systems | `baseline-fs-tested` | `feature/next-fit-fs` |
| IPC | `baseline-pipe-tested` | `feature/pipe-buffer` |

The main branch serves as the project documentation and
navigation entry point. The kernel modifications are kept
separate rather than merged into a single implementation.

## Building and Running

Install the required dependencies on Ubuntu:

```bash
sudo apt update
sudo apt install build-essential gcc-riscv64-linux-gnu \
    binutils-riscv64-linux-gnu qemu-system-misc \
    gdb-multiarch bc
```

Select the desired experiment branch:

```bash
git switch feature/fcfs
make clean
make qemu CPUS=1
```

Run the corresponding test inside the xv6 shell.

To exit QEMU, press Ctrl+A followed by X.

Exit QEMU before switching branches. Run `make clean`
after switching branches to rebuild the kernel and
filesystem image consistently.

---

## Experiment 1: CPU Scheduling

### Objective

Replace xv6's default preemptive Round Robin scheduling
with non-preemptive First-Come, First-Served (FCFS)
scheduling.

### Implementation

Modified files:

- `kernel/proc.h`
- `kernel/proc.c`
- `kernel/trap.c`

A `ready_seq` field was added to each process to record
its position in the ready queue.

A monotonically increasing sequence counter assigns an
ordering value whenever a process becomes RUNNABLE.

The scheduler scans the process table and selects the
RUNNABLE process with the earliest ready sequence.

Timer-triggered calls to `yield()` were removed from
the user and kernel trap handlers. Timer interrupts
continue to operate, but no longer preempt the running
process.

Processes can still relinquish the CPU through blocking,
exiting, or other scheduling operations.

### Test

```bash
git switch baseline-tested
make clean
make qemu CPUS=1
```

Inside xv6:

```text
schedtest
```

Repeat using:

```bash
git switch feature/fcfs
make clean
make qemu CPUS=1
```

The test creates three CPU-intensive child processes,
each performing three computational phases.

### Results

| Metric | Round Robin | FCFS |
|---|---:|---:|
| Process 1 start tick | 0 | 0 |
| Process 2 start tick | 1 | 3 |
| Process 3 start tick | 2 | 6 |
| Process 1 completion tick | 8 | 3 |
| Process 2 completion tick | 7 | 6 |
| Process 3 completion tick | 9 | 9 |
| Total elapsed ticks | 9 | 9 |

Round Robin interleaved execution among the processes.
FCFS completed the three processes sequentially in
their observed ready-queue order.

### Observations and Limitations

FCFS demonstrated the intended scheduling behavior
but did not reduce total elapsed time in this experiment.

Non-preemptive scheduling can reduce responsiveness
and introduce the convoy effect when long-running
processes delay shorter processes.

The implementation was designed and tested for one CPU.
Multicore scheduling and synchronization were not verified.

### Implementation Commit

`bce290d`

### Video Demonstration

[Watch demonstration: FCFS CPU Scheduling](https://youtu.be/Nd3LIeD6uCw)

---

## Experiment 2: Physical Memory Management

### Objective

Replace xv6's LIFO physical free-page allocator with
a FIFO free-page allocator.

### Implementation

Modified file:

- `kernel/kalloc.c`

The original allocator inserts freed pages at the head
of a singly linked free list.

The modified implementation introduces a tail pointer.
Freed pages are appended to the tail, while allocations
continue to remove pages from the head.

Both allocation and deallocation remain O(1).

The existing spinlock protects the free-list operations.
Page validation and memory initialization are preserved.

### Test

```bash
git switch baseline-memory-tested
make clean
make qemu CPUS=1
```

Repeat using:

```bash
git switch feature/fifo-memory
make clean
make qemu CPUS=1
```

A kernel initialization test automatically allocates
three physical pages, frees them in order A, B, C,
and then allocates three additional pages.

### Results

| Operation | LIFO | FIFO |
|---|---|---|
| Allocate A | 0x87fff000 | 0x80022000 |
| Allocate B | 0x87ffe000 | 0x80023000 |
| Allocate C | 0x87ffd000 | 0x80024000 |
| Reallocate 1 | 0x87ffd000 | 0x80025000 |
| Reallocate 2 | 0x87ffe000 | 0x80026000 |
| Reallocate 3 | 0x87fff000 | 0x80027000 |

The original allocator immediately reused the recently
freed pages in reverse order: C, B, A.

The FIFO allocator continued allocating older free
pages rather than immediately reusing A, B, or C.

### Observations and Limitations

The experiment demonstrates a change in physical
page allocation order, not page replacement or eviction.

The FIFO kernel successfully booted and ran basic
commands and scheduling tests.

The fork test eventually passed, although earlier
execution attempts produced unexplained errors.

No comprehensive regression suite or performance
benchmark was conducted.

### Implementation Commit

`11d27f8`

### Video Demonstration

[Watch demonstration: FIFO Physical Memory Allocation](https://youtu.be/2BynZYiQy3M)

---

## Experiment 3: File Systems

### Objective

Replace first-fit disk block allocation with
next-fit allocation.

### Implementation

Modified file:

- `kernel/fs.c`

The original `balloc()` function begins searching
the disk allocation bitmap from block zero.

The modified allocator introduces a persistent
in-memory search cursor named `next_block`.

Each successful allocation advances the cursor
to the following disk block.

The search wraps around at the end of the filesystem
and examines at most the total number of disk blocks.

Existing bitmap updates, transaction logging,
buffer locking, and block initialization are preserved.

### Test

```bash
git switch baseline-fs-tested
make clean
make qemu CPUS=1
```

Inside xv6:

```text
fstest
```

Repeat using:

```bash
git switch feature/next-fit-fs
make clean
make qemu CPUS=1
```

The test creates files A and B, deletes A,
and creates file C.

Kernel diagnostic messages reveal the allocated
and freed disk block numbers.

### Results

| Operation | First-fit | Next-fit |
|---|---:|---:|
| Create file A | 814 | 814 |
| Create file B | 815 | 815 |
| Delete file A | Free 814 | Free 814 |
| Create file C | 814 | 816 |

First-fit immediately reused the freed block.

Next-fit continued searching after its previous
allocation and selected block 816.

### Observations and Limitations

The modified allocator demonstrated the intended
next-fit behavior.

The search cursor resets when the kernel reboots.

The implementation acquires and releases the bitmap
buffer for each candidate block, which may introduce
additional overhead compared with the original scan.

Concurrent cursor access and wraparound behavior
were not experimentally verified.

No filesystem performance improvement is claimed.

### Implementation Commit

`5ac15d7`

### Video Demonstration

[Watch demonstration: Next-Fit Disk Block Allocation](https://youtu.be/wCXPc_V5bZc)

---

## Experiment 4: Interprocess Communication

### Objective

Investigate how increasing pipe buffer capacity
affects writer blocking behavior.

### Implementation

Modified file:

- `kernel/pipe.c`

The pipe buffer capacity was increased from
512 bytes to 2048 bytes.

The existing circular buffer indexing and full-buffer
condition automatically use the updated capacity.

The original sleep, wakeup, and spinlock mechanisms
remain unchanged.

A compile-time assertion ensures that the pipe
structure fits within the single physical page
allocated by `pipealloc()`.

### Test

```bash
git switch baseline-pipe-tested
make clean
make qemu CPUS=1
```

Inside xv6:

```text
pipetest
```

Repeat using:

```bash
git switch feature/pipe-buffer
make clean
make qemu CPUS=1
```

The test creates a writer and reader connected
through a pipe.

The writer attempts to send 1024 bytes while the
reader deliberately sleeps for 20 clock ticks.

The test measures write duration and verifies
the integrity of the received data.

### Results

| Metric | Original | Modified |
|---|---:|---:|
| Buffer capacity | 512 bytes | 2048 bytes |
| Payload | 1024 bytes | 1024 bytes |
| Writer start tick | 0 | 0 |
| Reader start tick | 20 | 20 |
| Writer completion tick | 20 | 0 |
| Write duration | 20 ticks | 0 ticks |
| Bytes received | 1024 | 1024 |
| Data integrity | PASS | PASS |

### Observations and Limitations

The original writer could not complete until the
reader consumed data and released buffer space.

The modified writer completed before the reader
began reading because the entire payload fit
within the expanded buffer.

The capacity increased by a factor of four without
requiring an additional physical page per pipe.

A measured duration of zero ticks indicates completion
within the clock's measurement resolution, rather
than instantaneous execution.

The experiment used one payload size and one
writer-reader pair. General throughput improvements
and concurrent writer behavior were not established.

### Implementation Commit

`8420c3e`

### Video Demonstration

[Watch demonstration: Pipe Buffer Capacity and Blocking](https://youtu.be/jmdL5xTOfxQ)

---

## Conclusion

All four modified kernels compiled and booted
successfully and demonstrated their intended
behavioral changes.

The experiments illustrate how changes to operating
system policies and resource capacities affect
process execution, physical memory allocation,
disk block allocation, and interprocess communication.

The results are controlled demonstrations rather
than comprehensive production performance benchmarks.

## AI Assistance

AI assistance was used during implementation,
test design, debugging, and documentation.

The experiments were compiled and executed locally
using QEMU, and the reported results were obtained
from the observed test output.

## Acknowledgments

This project is based on the MIT xv6 RISC-V
teaching operating system.

Original repository:
https://github.com/mit-pdos/xv6-riscv

The original xv6 README and licensing information
are retained in this repository.
