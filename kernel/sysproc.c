#include "types.h"
#include "riscv.h"
#include "param.h"
#include "defs.h"
#include "date.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"

uint64
sys_exit(void)
{
  int n;
  if(argint(0, &n) < 0)
    return -1;
  exit(n);
  return 0;  // not reached
}

uint64
sys_getpid(void)
{
  return myproc()->pid;
}

uint64
sys_fork(void)
{
  return fork();
}

uint64
sys_wait(void)
{
  uint64 p;
  if(argaddr(0, &p) < 0)
    return -1;
  return wait(p);
}

uint64
sys_sbrk(void)
{
  int addr;
  int n;

  if(argint(0, &n) < 0)
    return -1;
  
  addr = myproc()->sz;
  if(growproc(n) < 0)
    return -1;
  return addr;
}

uint64
sys_sleep(void)
{
  int n;
  uint ticks0;

  if(argint(0, &n) < 0)
    return -1;
  acquire(&tickslock);
  ticks0 = ticks;
  while(ticks - ticks0 < n){
    if(myproc()->killed){
      release(&tickslock);
      return -1;
    }
    sleep(&ticks, &tickslock);
  }
  release(&tickslock);
  return 0;
}

uint64
sys_kill(void)
{
  int pid;

  if(argint(0, &pid) < 0)
    return -1;
  return kill(pid);
}

// return how many clock tick interrupts have occurred
// since start.
uint64
sys_uptime(void)
{
  uint xticks;

  acquire(&tickslock);
  xticks = ticks;
  release(&tickslock);
  return xticks;
}

#ifdef LAB_PGTBL
// pgaccess(start_va, len, user_mask_ptr)
// 将从 start_va 开始的 len 个页的访问位收集到位图并复制到用户缓冲区。
// 返回 0 表示成功。
uint64
sys_pgaccess(void)
{
  uint64 start;   // 起始用户虚拟地址
  int len;        // 页数
  uint64 uaddr;   // 用户态结果缓冲区地址
  struct proc *p = myproc();

  if(argaddr(0, &start) < 0 || argint(1, &len) < 0 || argaddr(2, &uaddr) < 0)
    return -1;

  if(len < 0)
    return -1;
  if(len > 64)    // 简单上限，满足测试需要
    len = 64;

  uint64 mask = 0;
  for(int i = 0; i < len; i++){
    uint64 va = PGROUNDDOWN(start) + (uint64)i * PGSIZE;
    pte_t *pte = walk(p->pagetable, va, 0);
    if(pte && (*pte & PTE_V) && (*pte & PTE_U)){
      if(*pte & PTE_A){
        mask |= (1ULL << i);
        // 清掉访问位，便于下次检测
        *pte &= ~PTE_A;
      }
    }
  }

  if(copyout(p->pagetable, uaddr, (char*)&mask, sizeof(mask)) < 0)
    return -1;

  return 0;
}
#endif