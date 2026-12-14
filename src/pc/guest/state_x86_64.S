/* The 64-bit x86 build's VSync entry and stack switch (state_i386.S is the
 * 32-bit one). Two calling conventions share this file, and what they keep
 * across a call differs:
 *
 *   Win64 (_WIN32, windows-x64) keeps rbx, rbp, rdi, rsi, r12-r15 and
 *   xmm6-xmm15, passes the first two arguments in rcx and rdx, and gives
 *   every callee 32 bytes of shadow space.
 *   System V (linux-x64) keeps rbx, rbp, r12-r15 only (rdi and rsi are
 *   caller-saved, and so are all the xmm registers), passes the first two
 *   arguments in rdi and rsi, and has no shadow space; the stack must be
 *   16-byte aligned before a call.
 *
 * MemoriesStateEntry (state.h) holds the Win64 set on both, so that the
 * "entry" chunk of a state has one layout whichever system saved it: the
 * SysV build saves rdi and rsi too (they are its argument registers, and
 * VSync's own are used up by the time it stores them), and the xmm words
 * stay zero for the SysV build, whose caller expects none of them back. */
#ifdef _WIN32
#define ARG1 %rcx
#define ARG2 %rdx
#define FUNCTION(name)
#define END(name)
#else
#define ARG1 %rdi
#define ARG2 %rsi
#define FUNCTION(name) .type name, @function
#define END(name) .size name, . - name
#endif
    .text

/* VSync is the save-state boundary (see state.h). The entry records the
 * callee-saved registers and where the caller's return address is, and
 * continues in the C implementation on the same frame, its argument still
 * in the first argument register. */
    .globl VSync
    FUNCTION(VSync)
VSync:
    movq %rbx, Memories_StateEntry(%rip)
    movq %rbp, Memories_StateEntry+8(%rip)
    movq %rdi, Memories_StateEntry+16(%rip)
    movq %rsi, Memories_StateEntry+24(%rip)
    movq %r12, Memories_StateEntry+32(%rip)
    movq %r13, Memories_StateEntry+40(%rip)
    movq %r14, Memories_StateEntry+48(%rip)
    movq %r15, Memories_StateEntry+56(%rip)
    movq %rsp, Memories_StateEntry+64(%rip)
#ifdef _WIN32
    /* xmm6-xmm15, which Win64 keeps across a call too. */
    movdqu %xmm6, Memories_StateEntry+72(%rip)
    movdqu %xmm7, Memories_StateEntry+88(%rip)
    movdqu %xmm8, Memories_StateEntry+104(%rip)
    movdqu %xmm9, Memories_StateEntry+120(%rip)
    movdqu %xmm10, Memories_StateEntry+136(%rip)
    movdqu %xmm11, Memories_StateEntry+152(%rip)
    movdqu %xmm12, Memories_StateEntry+168(%rip)
    movdqu %xmm13, Memories_StateEntry+184(%rip)
    movdqu %xmm14, Memories_StateEntry+200(%rip)
    movdqu %xmm15, Memories_StateEntry+216(%rip)
#endif
    jmp Memories_VSync
    END(VSync)

/* void Memories_StateReturn(const MemoriesStateEntry *entry, int value):
 * return `value` from the VSync call that `entry` describes, with the
 * registers it recorded (xmm6-xmm15 included on Windows). The arguments:
 * rdi (the entry) and esi (the value) in System V, rcx and edx in Win64. */
    .globl Memories_StateReturn
    FUNCTION(Memories_StateReturn)
Memories_StateReturn:
#ifdef _WIN32
    movl %edx, %eax
#else
    movl %esi, %eax
#endif
    movq 0(ARG1), %rbx
    movq 8(ARG1), %rbp
#ifdef _WIN32
    movq 16(ARG1), %rdi
    movq 24(ARG1), %rsi
#endif
    movq 32(ARG1), %r12
    movq 40(ARG1), %r13
    movq 48(ARG1), %r14
    movq 56(ARG1), %r15
#ifdef _WIN32
    movdqu 72(ARG1), %xmm6
    movdqu 88(ARG1), %xmm7
    movdqu 104(ARG1), %xmm8
    movdqu 120(ARG1), %xmm9
    movdqu 136(ARG1), %xmm10
    movdqu 152(ARG1), %xmm11
    movdqu 168(ARG1), %xmm12
    movdqu 184(ARG1), %xmm13
    movdqu 200(ARG1), %xmm14
    movdqu 216(ARG1), %xmm15
#endif
    movq 64(ARG1), %rsp   /* System V keeps neither rdi nor rsi: ARG1 stays good to here */
    ret
    END(Memories_StateReturn)

/* void Memories_ContextSwitch(uintptr_t *from_sp, const uintptr_t *to_sp):
 * the ucontext stand-in (state.c). Keeps the callee-saved registers on the
 * stack being left and resumes the one whose stack pointer `to_sp` holds.
 * The frame, from the saved stack pointer up: xmm6-xmm15 (160 bytes, Win64
 * only), then r15, r14, r13, r12, rdi, rsi (Win64: both kept), rbx, rbp and
 * the return address. */
    .globl Memories_ContextSwitch
    FUNCTION(Memories_ContextSwitch)
Memories_ContextSwitch:
    pushq %rbp
    pushq %rbx
#ifdef _WIN32
    pushq %rsi
    pushq %rdi
#endif
    pushq %r12
    pushq %r13
    pushq %r14
    pushq %r15
#ifdef _WIN32
    subq $160, %rsp
    movdqu %xmm6, 0(%rsp)
    movdqu %xmm7, 16(%rsp)
    movdqu %xmm8, 32(%rsp)
    movdqu %xmm9, 48(%rsp)
    movdqu %xmm10, 64(%rsp)
    movdqu %xmm11, 80(%rsp)
    movdqu %xmm12, 96(%rsp)
    movdqu %xmm13, 112(%rsp)
    movdqu %xmm14, 128(%rsp)
    movdqu %xmm15, 144(%rsp)
#endif
    movq %rsp, (ARG1)
    movq (ARG2), %rsp
#ifdef _WIN32
    movdqu 0(%rsp), %xmm6
    movdqu 16(%rsp), %xmm7
    movdqu 32(%rsp), %xmm8
    movdqu 48(%rsp), %xmm9
    movdqu 64(%rsp), %xmm10
    movdqu 80(%rsp), %xmm11
    movdqu 96(%rsp), %xmm12
    movdqu 112(%rsp), %xmm13
    movdqu 128(%rsp), %xmm14
    movdqu 144(%rsp), %xmm15
    addq $160, %rsp
#endif
    popq %r15
    popq %r14
    popq %r13
    popq %r12
#ifdef _WIN32
    popq %rdi
    popq %rsi
#endif
    popq %rbx
    popq %rbp
    ret
    END(Memories_ContextSwitch)

#ifndef _WIN32
    .section .note.GNU-stack, "", @progbits
#endif
