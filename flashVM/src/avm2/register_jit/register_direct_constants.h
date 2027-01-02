/* Copyright (c) 2027 bhgv
 * EN: Size of a stack-free load/store run in the AVM2 call plan.
 * RU: Размер серии пар чтения и записи без стека в плане вызовов AVM2.
 */
#ifndef FVM_AVM2_REGISTER_DIRECT_CONSTANTS_H
#define FVM_AVM2_REGISTER_DIRECT_CONSTANTS_H

#define FVM_AVM2_MOVE_MIN_PAIRS 2U /* Smaller runs keep the ordinary handlers. */
#define FVM_AVM2_MOVE_MAX_PAIRS 8U /* Also the radix for encoding the pair count minus one. */
#define FVM_AVM2_MOVE_TRACE_WORK 16U /* Maximum ABC work per trace and the radix for its encoded length. */

#define FVM_COMPARE_LEAF 0x80000000U /* Test descriptor in the method's shared leaf buffer. */
#define FVM_COMPARE_ADMIT 1U        /* No input guard failed. */
#define FVM_COMPARE_RAW 2U          /* Comparison before the optional Not. */
#define FVM_COMPARE_FINAL 4U        /* Decision consumed by the forward branch. */
#define FVM_COMPARE_NULL 16U        /* One operand is a freshly stored null or undefined. */
#define FVM_COMPARE_STORES 64U      /* Closed arithmetic assignments without a branch. */
#define FVM_COMPARE_DIRECT 32U      /* The comparison branches without a materialized Boolean. */

#define FVM_INVOKE_LOCAL 0x20000000U /* Nonzero call PC with borrowed operands. */
#define FVM_INVOKE_PLAN 0x10000000U  /* Compiled method or Graphics continuation. */
#define FVM_INVOKE_TEST 0x08000000U  /* Third route to the taken branch target. */
#define FVM_INVOKE_SPAN 0x04000000U  /* All actual arguments occupy consecutive local slots. */
#define FVM_INVOKE_RECEIVER 0x02000000U /* Two operations share a computed operand. */
#define FVM_INVOKE_SOURCE_SPAN 0x01000000U /* The receiver producer also borrows its arguments. */
#define FVM_INVOKE_PREFIX 0x00800000U /* Local transfers are included before the call's loads. */
#define FVM_INVOKE_TYPED 0x00400000U  /* A guarded coercion and local store consume the call result. */
#define FVM_INVOKE_SCRATCH 8U        /* Larger scattered lists use ordinary operand loads. */

#define FVM_CHAIN_SCATTERED 0U    /* Arguments copied from scattered locals or literals. */
#define FVM_CHAIN_SPAN 1U         /* Arguments borrowed from consecutive locals. */
#define FVM_CHAIN_NUMERIC_BASE 2U /* First index into the trailing numeric argument records. */

#define FVM_READ_LOCAL 0x40000000U /* Direct property read with a separate store continuation. */
#define FVM_READ_BRANCH 0x10000000U /* Getter result consumed by a local test and forward branch. */
#define FVM_READ_PCS 65536U         /* Low 16 bits hold a verified PC, the rest hold flags. */
#define FVM_READ_COPY 0x20000000U  /* A second store consumes the same result. */
#define FVM_READ_EQUAL 0x08000000U /* Compare the indexed result with a local and store the Boolean. */
#define FVM_READ_TYPED 0x04000000U /* Coerce a copied local before overwriting its destination. */

#define FVM_TEST_EQUAL 1U   /* Compare two rooted locals and save the Boolean. */
#define FVM_TEST_NOT 2U     /* Invert the decision before the branch. */
#define FVM_TEST_BOOLEAN 4U /* Materialize the truth conversion in a local. */
#define FVM_TEST_COPY 8U    /* Publish an additional alias before branching. */

#define FVM_DRAW_XMM_COUNT 8U         /* SSE2 temporaries without REX extensions. */
#define FVM_DRAW_SAVED 8U             /* SysV volatile xmm8..15 for scalar locals. */
#define FVM_DRAW_LEAF_MARK 0x80000000U /* Byte offset into the last child's expression records. */

#endif
