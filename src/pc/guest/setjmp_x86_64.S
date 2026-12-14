/* The game's jmp_buf is the Psy-Q int[12] at a fixed guest address, 48
 * bytes. The 64-bit x86 callee-saved state does not fit: rbx, rbp, rdi, rsi,
 * r12-r15, the stack pointer and the return address are 80 bytes, and Win64
 * adds xmm6-xmm15, 240 in all. It is kept in a host slot chosen by the
 * buffer's address (Memories_JumpSlot, state.c); setjmp_i386.S is the 32-bit
 * version, which fits.
 *
 * System V (linux-x64) keeps rbx, rbp, r12-r15 only, and passes the buffer in
 * rdi and the value in esi; Win64 keeps rdi, rsi and xmm6-xmm15 too, passes
 * them in rcx and edx, and needs 32 bytes of shadow space for each call.
 * Both save the same 240-byte slot (state.c's jump_slots): the fields a
 * convention does not keep are saved and restored anyway, which is harmless,
 * as nothing depends on them there. Each helper call is made on a
 * 16-byte aligned stack (Win64: with its shadow space), and keeps the
 * callee-saved registers this saves or has yet to restore. */
#ifdef _WIN32
#define ARG1 %rcx
#define ARG2 %edx
#define FUNCTION(name)
#define END(name)
#else
#define ARG1 %rdi
#define ARG2 %esi
#define FUNCTION(name) .type name, @function
#define END(name) .size name, . - name
#endif
    .text
    .globl Psx_setjmp
    FUNCTION(Psx_setjmp)
Psx_setjmp:
#ifdef _WIN32
    subq $40, %rsp
#else
    subq $8, %rsp                   /* the return address: 16-byte aligned for the call */
#endif
    call Memories_JumpSlot          /* ARG1: the buffer; rax: its slot */
#ifdef _WIN32
    addq $40, %rsp
#else
    addq $8, %rsp
#endif
    movq %rbx, 0(%rax)
    movq %rbp, 8(%rax)
    movq %rdi, 16(%rax)
    movq %rsi, 24(%rax)
    movq %r12, 32(%rax)
    movq %r13, 40(%rax)
    movq %r14, 48(%rax)
    movq %r15, 56(%rax)
    leaq 8(%rsp), %rcx
    movq %rcx, 64(%rax)
    movq (%rsp), %rcx
    movq %rcx, 72(%rax)
#ifdef _WIN32
    movdqu %xmm6, 80(%rax)
    movdqu %xmm7, 96(%rax)
    movdqu %xmm8, 112(%rax)
    movdqu %xmm9, 128(%rax)
    movdqu %xmm10, 144(%rax)
    movdqu %xmm11, 160(%rax)
    movdqu %xmm12, 176(%rax)
    movdqu %xmm13, 192(%rax)
    movdqu %xmm14, 208(%rax)
    movdqu %xmm15, 224(%rax)
#endif
    xorl %eax, %eax
    ret
    END(Psx_setjmp)

    .globl Psx_longjmp
    FUNCTION(Psx_longjmp)
Psx_longjmp:
#ifdef _WIN32
    subq $40, %rsp
    movl %edx, 32(%rsp)
#else
    subq $8, %rsp                   /* 16-byte aligned for the call */
    movl %esi, 4(%rsp)
#endif
    call Memories_JumpSlot          /* ARG1: the buffer; rax: its slot */
#ifdef _WIN32
    movl 32(%rsp), %edx
    addq $40, %rsp
#else
    movl 4(%rsp), %esi
    addq $8, %rsp
#endif
#ifdef _WIN32
    movl %edx, %edx
#else
    movl %esi, %edx
#endif
    testl %edx, %edx
    jnz 1f
    incl %edx
1:  movq 0(%rax), %rbx
    movq 8(%rax), %rbp
    movq 16(%rax), %rdi
    movq 24(%rax), %rsi
    movq 32(%rax), %r12
    movq 40(%rax), %r13
    movq 48(%rax), %r14
    movq 56(%rax), %r15
#ifdef _WIN32
    movdqu 80(%rax), %xmm6
    movdqu 96(%rax), %xmm7
    movdqu 112(%rax), %xmm8
    movdqu 128(%rax), %xmm9
    movdqu 144(%rax), %xmm10
    movdqu 160(%rax), %xmm11
    movdqu 176(%rax), %xmm12
    movdqu 192(%rax), %xmm13
    movdqu 208(%rax), %xmm14
    movdqu 224(%rax), %xmm15
#endif
    movq 64(%rax), %rsp
    movq 72(%rax), %rcx
    movl %edx, %eax
    jmp *%rcx
    END(Psx_longjmp)

#ifndef _WIN32
    .section .note.GNU-stack, "", @progbits
#endif
