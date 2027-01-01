/* Copyright (c) 2026 bhgv
 * EN: Prove finite back edges in an AVM2 method and reserve their work.
 * RU: Доказывать конечность обратных переходов метода AVM2 и резервировать работу.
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
    size_t step;             /* Verified induction arithmetic before the latch test. */
    size_t trips;            /* Body visits when both endpoints are constants. */
    RegisterCountRange range; /* Endpoints and test for the fixed or entry-dependent count. */
    bool test_at_head;      /* A forward test in the header and an unconditional latch. */
};


/* EN: Prove disjoint cycles from code using block starts and labels relative
 * to the first start. Spend state.scan_left when examining a candidate cycle.
 * RU: Доказать границы непересекающихся циклов по code, началам блоков и
 * относительным меткам. При проверке кандидата расходовать state.scan_left. */
bool prove_counted_cycles(RegisterLowering &state, const Instruction *code,
                          const fvm_detail::vector<size_t> &starts,
                          const fvm_detail::vector<size_t> &labels,
                          fvm_detail::vector<RegisterCountedCycle> &cycles);


/* EN: Select the Int32 form of a step already proved exact by the cycle bound.
 * RU: Выбрать форму Int32 для шага, точность которого доказана границей цикла. */
Opcode register_counted_step(Opcode opcode);


/* EN: Reserve the visits after the first for cycle, using a constant or entry guard.
 * RU: Зарезервировать проходы после первого для cycle по константе либо проверке входа. */
RegisterWork reserve_counted_repeats(RegisterLoop &loop, const RegisterCountedCycle &cycle);


/* EN: Extend worst_case with the cost of entering through prefix, following body,
 * testing first with test when needed, and executing each additional repetition.
 * Return false if the reservation overflows.
 * RU: Учесть в worst_case вход через prefix, путь body, начальную проверку test
 * при необходимости и каждый дополнительный повтор. Вернуть false при переполнении. */
bool extend_counted_work(RegisterLoop &loop, RegisterWork &worst_case, const RegisterCountedCycle &cycle,
                         RegisterWork prefix, const RegisterWork &body, const RegisterWork &test,
                         RegisterWork repeat_body, const RegisterWork &repeats);
}
#endif
#endif
