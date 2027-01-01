/* Copyright (c) 2027 bhgv
 * EN: Size of a stack-free load/store run in the AVM2 call plan.
 * RU: Размер серии пар чтения и записи без стека в плане вызовов AVM2.
 */
#ifndef FVM_AVM2_REGISTER_DIRECT_CONSTANTS_H
#define FVM_AVM2_REGISTER_DIRECT_CONSTANTS_H

#define FVM_AVM2_MOVE_MIN_PAIRS 2U /* Smaller runs keep the ordinary handlers. */
#define FVM_AVM2_MOVE_MAX_PAIRS 8U /* Also the radix for encoding the pair count minus one. */

#endif
