/* Copyright (c) 2027 bhgv
 * EN: Size of a stack-free load/store run in the AVM2 call plan.
 * RU: Размер серии пар чтения и записи без стека в плане вызовов AVM2.
 */
#ifndef FVM_AVM2_REGISTER_DIRECT_CONSTANTS_H
#define FVM_AVM2_REGISTER_DIRECT_CONSTANTS_H

#define FVM_AVM2_MOVE_MIN_PAIRS 2U /* Smaller runs keep the ordinary handlers. */
#define FVM_AVM2_MOVE_MAX_PAIRS 8U /* Also the radix for encoding the pair count minus one. */

#define FVM_DRAW_XMM_COUNT 8U         /* SSE2 temporaries without REX extensions. */
#define FVM_DRAW_SAVED 8U             /* SysV volatile xmm8..15 for scalar locals. */
#define FVM_DRAW_LEAF_MARK 0x80000000U /* Byte offset into the last child's expression records. */

#endif
