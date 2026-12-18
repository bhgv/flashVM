/* Copyright (c) 2026 bhgv
 * EN: Use Inferno's Linux declarations with the RV32 floating-point field encoding.
 * RU: Дополнить объявления Inferno для Linux полями плавающей точки RV32.
 */
#ifndef STYX_LINUX_RV32_LIB9_H
#define STYX_LINUX_RV32_LIB9_H

#include "Linux/386/include/lib9.h"

#undef FPINEX
#undef FPUNFL
#undef FPOVFL
#undef FPZDIV
#undef FPINVAL
#undef FPRNR
#undef FPRZ
#undef FPRPINF
#undef FPRNINF
#undef FPRMASK
#undef FPPEXT
#undef FPPSGL
#undef FPPDBL
#undef FPPMASK
#undef FPAINEX
#undef FPAUNFL
#undef FPAOVFL
#undef FPAZDIV
#undef FPAINVAL

#define FPINEX 0           /* RISC-V has no trap-enable bits. */
#define FPUNFL 0           /* Underflow is reported through accumulated status. */
#define FPOVFL 0           /* Overflow is reported through accumulated status. */
#define FPZDIV 0           /* Division by zero sets a status flag. */
#define FPINVAL 0          /* Invalid operations set a status flag. */
#define FPRNR (0u << 5)    /* FRM round to nearest, ties to even. */
#define FPRZ (1u << 5)     /* FRM round toward zero. */
#define FPRPINF (3u << 5)  /* FRM round toward positive infinity. */
#define FPRNINF (2u << 5)  /* FRM round toward negative infinity. */
#define FPRMASK (7u << 5)  /* FRM rounding field in FCSR. */
#define FPPEXT 0           /* Precision depends on the instruction. */
#define FPPSGL 0           /* No global single-precision selector. */
#define FPPDBL 0           /* No global double-precision selector. */
#define FPPMASK 0          /* No global precision field. */
#define FPAINEX (1u << 0)  /* FFLAGS inexact. */
#define FPAUNFL (1u << 1)  /* FFLAGS underflow. */
#define FPAOVFL (1u << 2)  /* FFLAGS overflow. */
#define FPAZDIV (1u << 3)  /* FFLAGS divide by zero. */
#define FPAINVAL (1u << 4) /* FFLAGS invalid operation. */

#endif
