#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"
#include "sysinfo.h"

uint64
sys_exit(void)
{
  int n;
  argint(0, &n);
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
  argaddr(0, &p);
  return wait(p);
}

uint64
sys_sbrk(void)
{
  uint64 addr;
  int n;

  argint(0, &n);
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

  argint(0, &n);
  acquire(&tickslock);
  ticks0 = ticks;
  while(ticks - ticks0 < n){
    if(killed(myproc())){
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

  argint(0, &pid);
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

// new System call tracing
uint64
sys_trace(void)
{
  int mask;

  argint(0, &mask);
  myproc()->tracemask = mask;
  return 0;
}

// new System call Sysinfo
/*
 * The system call takes one argument: a pointer to a struct sysinfo (see kernel/sysinfo.h). 
 * The kernel should fill out the fields of this struct: 
 * the freemem field should be set to the number of bytes of free memory
 * and the nproc field should be set to the number of processes whose state is not UNUSED.
 */
uint64
sys_sysinfo(void)
{
  uint64 sysinfo_p;
  struct proc *p = myproc();
  struct sysinfo si;

  si.freemem = kfreemem();
  si.nproc   = notunused();

  argaddr(0, &sysinfo_p); // 指向struct sysinfo结构的虚拟地址
  if(copyout(p->pagetable, sysinfo_p, (char *)&si, sizeof(si)) < 0)
    return -1;
  
  return 0;
}