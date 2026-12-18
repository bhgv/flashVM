/* Copyright (c) 2026 bhgv
 * EN: Exact integer bounds for converting between Styx values and ActionScript Numbers.
 * RU: Границы целых при обмене между значениями Styx и числами ActionScript.
 */
#ifndef FVM_STYXRPC_BIG_LIMITS_H
#define FVM_STYXRPC_BIG_LIMITS_H

#include <stdint.h>

#define FVM_STYXRPC_UINT64_MAX ((uint64_t)-1)       /* Unsigned bound without a C99 literal suffix. */
#define FVM_STYXRPC_INT64_MAX (FVM_STYXRPC_UINT64_MAX >> 1) /* Signed positive range as an unsigned value. */
#define FVM_STYXRPC_AS_INTEGER_MAX 9007199254740991.0 /* Greatest uniformly exact integer in a Number. */

#endif
