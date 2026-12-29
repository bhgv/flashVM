/* Copyright (c) 2026 bhgv
 * EN: Prove finite back edges in a lowered inline method.
 * RU: Доказывать конечность обратных переходов встроенного метода.
 */
#ifndef FLASHVM_AVM2_REGISTER_INLINE_COUNTED_HPP
#define FLASHVM_AVM2_REGISTER_INLINE_COUNTED_HPP

#include "register_lowering.hpp"
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
namespace fvm_avm2
{
/* EN: A bounded cycle with one initial entry and one repeating edge.
 * RU: Ограниченный цикл с одним начальным входом и одним обратным переходом. */
struct RegisterCountedCycle
{
    size_t header;   /* First block of the body. */
    size_t latch;    /* Last block of the cycle, with the conditional back edge. */
    size_t trips;    /* Maximum number of visits to the body from the preheader. */
    bool top_tested; /* The preheader jumps to the latch before executing the body. */
};

/* EN: Find disjoint cycles whose trip bounds can be proved from bytecode.
 * RU: Найти непересекающиеся циклы с выводимой из байткода границей повторов. */
bool prove_inline_cycles(RegisterLowering &state, const Instruction *code,
                         const fvm_detail::vector<size_t> &starts,
                         const fvm_detail::vector<size_t> &labels,
                         fvm_detail::vector<RegisterCountedCycle> &cycles);
}
#endif
#endif
