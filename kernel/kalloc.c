// Physical memory allocator, for user processes,
// kernel stacks, page-table pages,
// and pipe buffers. Allocates whole 4096-byte pages.

#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "riscv.h"
#include "defs.h"

// 物理页引用计数：按物理页大小映射为数组下标
static int refcnt[PHYSTOP/PGSIZE];

static inline int
pa2idx(uint64 pa)
{
  return pa / PGSIZE;
}

void freerange(void *pa_start, void *pa_end);

extern char end[]; // first address after kernel.
                   // defined by kernel.ld.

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
}

void
freerange(void *pa_start, void *pa_end)
{
  char *p;
  p = (char*)PGROUNDUP((uint64)pa_start);
  for(; p + PGSIZE <= (char*)pa_end; p += PGSIZE)
    kfree(p);
}

// Free the page of physical memory pointed at v.
void
kfree(void *pa)
{
  struct run *r;

  if(((uint64)pa % PGSIZE) != 0 || (char*)pa < end || (uint64)pa >= PHYSTOP)
    panic("kfree");

  acquire(&kmem.lock);

  int idx = pa2idx((uint64)pa);

  // 若 refcnt>0，先做一次减引用
  if(refcnt[idx] > 0)
    refcnt[idx]--;

  // 只有当引用计数为 0 时，才真正回收到空闲链表
  if(refcnt[idx] == 0){
    // Fill with junk to catch dangling refs.
    memset(pa, 1, PGSIZE);

    r = (struct run*)pa;
    r->next = kmem.freelist;
    kmem.freelist = r;
  }

  release(&kmem.lock);
}

// Allocate one 4096-byte page of physical memory.
void *
kalloc(void)
{
  struct run *r;

  acquire(&kmem.lock);
  r = kmem.freelist;
  if(r){
    kmem.freelist = r->next;
    // 新分配页的初始引用计数为 1
    refcnt[pa2idx((uint64)r)] = 1;
  }
  release(&kmem.lock);

  if(r)
    memset((char*)r, 5, PGSIZE); // fill with junk
  return (void*)r;
}

// 在共享（如 COW fork）同一物理页时，增加引用计数
void
kaddref(uint64 pa)
{
  acquire(&kmem.lock);
  int idx = pa2idx(pa);
  if(idx < 0 || pa >= PHYSTOP)
    panic("kaddref");
  if(refcnt[idx] < 0)
    panic("kaddref <0");
  refcnt[idx]++;
  release(&kmem.lock);
}