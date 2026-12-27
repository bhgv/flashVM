/* Copyright (c) 2026 bhgv
 * EN: Compile-time availability of separately targeted vector instructions.
 * RU: Доступность изолированных векторных инструкций при сборке.
 */
#ifndef FVM_COMPUTE_ISA_HPP
#define FVM_COMPUTE_ISA_HPP

#if (defined(__i386__) || defined(__x86_64__)) && (defined(__GNUC__) || defined(__clang__))
#define FVM_COMPUTE_X86 1 /* GCC/Clang isolated target functions / Целевые функции. */
#define FVM_TARGET_SSE2 __attribute__((target("sse2,no-avx")))
#define FVM_TARGET_AVX2 __attribute__((target("avx2,no-fma")))
#elif defined(_M_X64) && defined(_MSC_VER)
#define FVM_COMPUTE_X86 1 /* SSE2 is in x64 ABI / SSE2 входит в x64 ABI. */
#define FVM_TARGET_SSE2
#endif

#if defined(__aarch64__) && (defined(__GNUC__) || defined(__clang__))
#define FVM_COMPUTE_NEON 1 /* AArch64 FP64 Advanced SIMD / ARM64 SIMD FP64. */
#endif

#if defined(FVM_COMPUTE_X86) && (defined(__GNUC__) || defined(__clang__))
#define FVM_COMPUTE_AVX2 1 /* AVX2 isolated from baseline / AVX2 отдельно от baseline. */
#endif

#endif
