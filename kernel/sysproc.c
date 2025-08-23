#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"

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
  if(n < 0)
    n = 0;
  acquire(&tickslock);

  // Lab: traps
  backtrace();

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

// Labs: trap
uint64 
sys_sigalarm(void)
{
  int maxTick;
  uint64 handler;
  struct proc *p = myproc();

  argint(0, &maxTick);
  argaddr(1, &handler);

  p->maxTick = maxTick;
  p->alarmHandler = handler;
  p->tickCnt = 0;

  return 0;
}

uint64
sys_sigreturn(void)
{
  struct proc *p = myproc();

  p->trapframe->epc = p->context.ra;
  p->trapframe->s0 = p->context.s0; p->trapframe->s1 = p->context.s1;
  p->trapframe->s2 = p->context.s2; p->trapframe->s3 = p->context.s3;
  p->trapframe->s4 = p->context.s4; p->trapframe->s5 = p->context.s5;
  p->trapframe->s6 = p->context.s6; p->trapframe->s7 = p->context.s7;
  p->trapframe->s8 = p->context.s8; p->trapframe->s9 = p->context.s9;
  p->trapframe->s10 = p->context.s10; p->trapframe->s11 = p->context.s11;

  return 0;
}