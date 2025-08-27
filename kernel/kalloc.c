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


// 40000一定足够用了， 因为在memlayout.h有定义
// #define KERNBASE 0x80000000L
// #define PHYSTOP (KERNBASE + 128*1024*1024)
// 128*1024*1024 / 4096 = 32768
// 所以一共32768个PGSIZE
#define PAGENUM 40000
int pageInfoCnt[PAGENUM];

//uint64 DEBUG_PA;

struct run {
  struct run *next;
};

struct {
  struct spinlock lock;
  struct run *freelist;
} kmem;

void
kinit()
{
  initlock(&kmem.lock, "kmem");
  freerange(end, (void*)PHYSTOP);
  #ifdef DEBUG_PA
  DEBUG_PA = KERNBASE + ((PHYSTOP - KERNBASE) / 3 * 1.5);
  DEBUG_PA = PGROUNDDOWN(DEBUG_PA);
  #endif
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
  int idx;  // pa在pageInfoCnt中的下标

  if(((uint64)pa % PGSIZE) != 0 || (char*)pa < end || (uint64)pa >= PHYSTOP)
    panic("kfree");

  idx = (uint64)((uint64)pa - KERNBASE) / PGSIZE;

  acquire(&kmem.lock);

  Assert(pageInfoCnt[idx] >= 0);
  if (pageInfoCnt[idx] > 0){
    release(&kmem.lock);
    return ;
  }

  // Fill with junk to catch dangling refs.
  memset(pa, 1, PGSIZE);

  r = (struct run*)pa;

  r->next = kmem.freelist;
  kmem.freelist = r;
  release(&kmem.lock);
}

// Allocate one 4096-byte page of physical memory.
// Returns a pointer that the kernel can use.
// Returns 0 if the memory cannot be allocated.
void *
kalloc(void)
{
  struct run *r;
  uint64 pa;
  int idx;

  acquire(&kmem.lock);
  r = kmem.freelist;

  if(r) {
    kmem.freelist = r->next;

    // 注意如果r == 0 表示没有空间了
    pa = (uint64)r;
    Assert(pa % PGSIZE == 0);
    Assert(pa >= KERNBASE);
    idx = (pa - KERNBASE) / PGSIZE;
    // 初始化设置成1
    pageInfoCnt[idx] = 1;
  }
    
  release(&kmem.lock);

  if(r)
    memset((char*)r, 5, PGSIZE); // fill with junk
  return (void*)r;
}

void 
kcntAdd(uint64 pa)
{
  if (pa < KERNBASE || pa > PHYSTOP) return;
  Assert(pa % PGSIZE == 0);
  int idx = (pa - KERNBASE) / PGSIZE;
  acquire(&kmem.lock);
  pageInfoCnt[idx]++;
  #ifdef DEBUG_PA
  if (pa == DEBUG_PA) {
    printf("add --> cnt:%d\n", pageInfoCnt[idx]);
  }
  #endif
  release(&kmem.lock);
}

void 
kcntSub(uint64 pa)
{
  if (pa < KERNBASE || pa > PHYSTOP) return;
  Assert(pa % PGSIZE == 0);
  int idx = (pa - KERNBASE) / PGSIZE;
  acquire(&kmem.lock);
  pageInfoCnt[idx]--;
  #ifdef DEBUG_PA
  if (pa == DEBUG_PA) {
    printf("sub --> cnt:%d\n", pageInfoCnt[idx]);
  }
  #endif
  //Assert(pageInfoCnt[idx] >= 0);
  release(&kmem.lock);
}
