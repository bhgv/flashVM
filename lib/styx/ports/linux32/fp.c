/* Copyright (c) 2026 bhgv
 * EN: Map Inferno lib9 floating-point controls to Linux x86, ARMv7 and RV32.
 * RU: Связать управление плавающей точкой lib9 Inferno с Linux x86, ARMv7 и RV32.
 */
#include "lib9.h"

#if defined(__i386__)
#define X86_EXCEPTION_FLAGS (FPINEX | FPUNFL | FPOVFL | FPZDIV | FPINVAL) /* Status and inverted trap masks. */
#define X86_SSE_MASK_SHIFT 7u   /* MXCSR places exception masks seven bits above status. */
#define X86_SSE_ROUND_SHIFT 3u  /* MXCSR round mode relative to the x87 control field. */
#elif defined(__arm__) && defined(__ARM_PCS_VFP) && ARM_FPSCR_VFP
#define ARM_CONTROL_MASK (ARM_FPSCR_ROUND_MASK | ARM_FPSCR_ENABLE_MASK) /* Fields writable through setfcr. */
#elif !(defined(__riscv) && __riscv_xlen == 32 && defined(__riscv_float_abi_double))
#error unsupported 32-bit Linux floating-point ABI
#endif


/* EN: Set thread-local rounding, precision and trap enables from the supported bits in value.
 * RU: Установить округление, точность и разрешения исключений потока по поддерживаемым битам value. */
void setfcr(ulong value)
{
#if defined(__i386__)
    uint environment[7];
    __asm__ volatile("fnstenv %0" : "=m"(environment));
    environment[0] = (environment[0] & ~(X86_EXCEPTION_FLAGS | FPRMASK | FPPMASK)) |
        (~value & X86_EXCEPTION_FLAGS) | (value & (FPRMASK | FPPMASK));
#if defined(__SSE__)
    uint simd;
    const uint mask = (X86_EXCEPTION_FLAGS << X86_SSE_MASK_SHIFT) | (FPRMASK << X86_SSE_ROUND_SHIFT);
    __asm__ volatile("stmxcsr %0" : "=m"(simd));
    simd = (simd & ~mask) | ((~value & X86_EXCEPTION_FLAGS) << X86_SSE_MASK_SHIFT) |
        ((value & FPRMASK) << X86_SSE_ROUND_SHIFT);
    __asm__ volatile("ldmxcsr %0" : : "m"(simd) : "memory");
#endif
    __asm__ volatile("fldenv %0" : : "m"(environment) : "memory");
#elif defined(__arm__)
    ulong fpscr;
    __asm__ volatile("vmrs %0, fpscr" : "=r"(fpscr));
    fpscr = (fpscr & ~(ulong)ARM_CONTROL_MASK) | (value & ARM_CONTROL_MASK);
    __asm__ volatile("vmsr fpscr, %0" : : "r"(fpscr) : "memory");
#else
    ulong rounding = value & FPRMASK;
    /* RUP is the largest of the four rounding modes exposed by lib9. */
    if (rounding <= FPRPINF)
    {
        ulong fcsr;
        __asm__ volatile("frcsr %0" : "=r"(fcsr));
        fcsr = (fcsr & ~(ulong)FPRMASK) | rounding;
        __asm__ volatile("fscsr %0" : : "r"(fcsr) : "memory");
    }
#endif
}


/* EN: Read the current thread's lib9 floating-point controls.
 * RU: Вернуть управляющие биты плавающей точки lib9 текущего потока. */
ulong getfcr(void)
{
#if defined(__i386__)
    unsigned short control;
    __asm__ volatile("fnstcw %0" : "=m"(control));
    return (~control & X86_EXCEPTION_FLAGS) | (control & (FPRMASK | FPPMASK));
#elif defined(__arm__)
    ulong fpscr;
    __asm__ volatile("vmrs %0, fpscr" : "=r"(fpscr));
    return fpscr & ARM_CONTROL_MASK;
#else
    ulong fcsr;
    __asm__ volatile("frcsr %0" : "=r"(fcsr));
    return fcsr & FPRMASK;
#endif
}


/* EN: Read the current thread's accumulated floating-point status flags.
 * RU: Вернуть накопленные флаги плавающей точки текущего потока. */
ulong getfsr(void)
{
#if defined(__i386__)
    unsigned short status;
    __asm__ volatile("fnstsw %0" : "=am"(status));
#if defined(__SSE__)
    uint simd;
    __asm__ volatile("stmxcsr %0" : "=m"(simd));
    return (status | simd) & X86_EXCEPTION_FLAGS;
#else
    return status & X86_EXCEPTION_FLAGS;
#endif
#elif defined(__arm__)
    ulong fpscr;
    __asm__ volatile("vmrs %0, fpscr" : "=r"(fpscr));
    return fpscr & ARM_FPSCR_STATUS_MASK;
#else
    ulong status;
    __asm__ volatile("frflags %0" : "=r"(status));
    return status;
#endif
}


/* EN: Replace the thread's represented floating-point status flags using value.
 * RU: Заменить поддерживаемые флаги плавающей точки потока из value. */
void setfsr(ulong value)
{
#if defined(__i386__)
    uint environment[7];
    const uint status = value & X86_EXCEPTION_FLAGS;
    __asm__ volatile("fnstenv %0" : "=m"(environment));
    environment[1] = (environment[1] & ~X86_EXCEPTION_FLAGS) | status;
    __asm__ volatile("fldenv %0" : : "m"(environment) : "memory");
#if defined(__SSE__)
    uint simd;
    __asm__ volatile("stmxcsr %0" : "=m"(simd));
    simd = (simd & ~X86_EXCEPTION_FLAGS) | status;
    __asm__ volatile("ldmxcsr %0" : : "m"(simd) : "memory");
#endif
#elif defined(__arm__)
    ulong fpscr;
    __asm__ volatile("vmrs %0, fpscr" : "=r"(fpscr));
    fpscr = (fpscr & ~(ulong)ARM_FPSCR_STATUS_MASK) | (value & ARM_FPSCR_STATUS_MASK);
    __asm__ volatile("vmsr fpscr, %0" : : "r"(fpscr) : "memory");
#else
    const ulong flags = value & (FPAINEX | FPAUNFL | FPAOVFL | FPAZDIV | FPAINVAL);
    __asm__ volatile("fsflags %0" : : "r"(flags) : "memory");
#endif
}
