// Physical memory allocator, for user processes,
// kernel stacks, page-table pages,
// and pipe buffers. Allocates whole 4096-byte pages.

#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "riscv.h"
#include "defs.h"

void freerange(void *pa_start, void *pa_end);

extern char end[]; // first address after kernel.
                   // defined by kernel.ld.

struct run {
  struct run *next;
};

struct {
  struct spinlock lock;
  struct run *freelist;
  struct run *tail;
} kmem;

void
kinit()
{
  initlock(&kmem.lock, "kmem");
  freerange(end, (void*)PHYSTOP);

  // Physical page allocation policy experiment.
  void *a = kalloc();
  void *b = kalloc();
  void *c = kalloc();

  if(!a || !b || !c)
    panic("allocator test");

  printf("=== MEMORY ALLOCATION TEST ===\n");
  printf("Allocated A: %p\n", a);
  printf("Allocated B: %p\n", b);
  printf("Allocated C: %p\n", c);

  kfree(a);
  kfree(b);
  kfree(c);

  printf("Freed pages in order: A, B, C\n");

  void *r1 = kalloc();
  void *r2 = kalloc();
  void *r3 = kalloc();

  printf("Reallocated 1: %p\n", r1);
  printf("Reallocated 2: %p\n", r2);
  printf("Reallocated 3: %p\n", r3);

  if(!r1 || !r2 || !r3)
    panic("allocator test");

  kfree(r1);
  kfree(r2);
  kfree(r3);

  printf("=== END MEMORY TEST ===\n");

}

void
freerange(void *pa_start, void *pa_end)
{
  char *p;
  p = (char*)PGROUNDUP((uint64)pa_start);
  for(; p + PGSIZE <= (char*)pa_end; p += PGSIZE)
    kfree(p);
}

// Free the page of physical memory pointed at by pa,
// which normally should have been returned by a
// call to kalloc().  (The exception is when
// initializing the allocator; see kinit above.)
void
kfree(void *pa)
{
  struct run *r;

  if(((uint64)pa % PGSIZE) != 0 || (char*)pa < end || (uint64)pa >= PHYSTOP)
    panic("kfree");

  // Fill with junk to catch dangling refs.
  memset(pa, 1, PGSIZE);

  r = (struct run*)pa;

  acquire(&kmem.lock);
  // FIFO: append the freed page to the tail.
  r->next = 0;

  if(kmem.tail)
    kmem.tail->next = r;
  else
    kmem.freelist = r;

  kmem.tail = r;
  release(&kmem.lock);
}

// Allocate one 4096-byte page of physical memory.
// Returns a pointer that the kernel can use.
// Returns 0 if the memory cannot be allocated.
void *
kalloc(void)
{
  struct run *r;

  acquire(&kmem.lock);
  r = kmem.freelist;
  if(r){
    kmem.freelist = r->next;

    // The queue is now empty.
    if(kmem.freelist == 0)
      kmem.tail = 0;
  }
  release(&kmem.lock);

  if(r)
    memset((char*)r, 5, PGSIZE); // fill with junk
  return (void*)r;
}
