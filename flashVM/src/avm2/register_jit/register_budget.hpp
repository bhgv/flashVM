/* Copyright (c) 2026 bhgv
 * EN: Work reservations for register regions with fixed or entry-dependent trip counts.
 * RU: Резервы работы регистровых участков с постоянным или входным числом повторов.
 */
#ifndef FLASHVM_AVM2_REGISTER_BUDGET_HPP
#define FLASHVM_AVM2_REGISTER_BUDGET_HPP

#include <cstddef>
#include <stdint.h>

struct FVM_Value;

namespace fvm_avm2
{
struct RegisterLoop;
struct RegisterLoopHeader;


/* EN: An exact integer literal or a local that the entire region leaves unchanged.
 * RU: Точный целочисленный литерал либо локальный слот, неизменный на всём участке. */
struct RegisterCountInput
{
    size_t local;    /* Activation local, or NoRegisterValue for an embedded literal. */
    int32_t literal; /* Literal when no local is used. */
    bool unsigned_conversion; /* An unsigned conversion must preserve the admitted input. */
};


/* EN: Predicates with an induction step of one signed word per visit.
 * RU: Предикаты с единичным знаковым шагом при каждом проходе. */
enum RegisterCountTest
{
    CountToZero,  /* Decrement and repeat while the word is nonzero. */
    CountBelow,   /* Increment and repeat while the word is below the bound. */
    CountThrough  /* Increment and repeat while the word is at or below the bound. */
};


/* EN: The endpoints of a finite count, checked without executing any guest code.
 * RU: Границы конечного цикла, проверяемые без исполнения гостевых команд. */
struct RegisterCountRange
{
    RegisterCountInput initial;
    RegisterCountInput limit;
    RegisterCountTest test;
    bool top_tested; /* An ascending test may skip the first body visit. */
};


/* EN: A reservation is a constant or the result of one previously defined work expression.
 * RU: Резерв является константой либо результатом уже определённого выражения работы. */
struct RegisterWork
{
    size_t fixed;      /* Constant when expression is zero. */
    size_t expression; /* One-based result ordinal, zero for a constant. */
};


/* EN: Checked operations for assembling a bound on the number of guest instructions.
 * RU: Проверяемые операции для расчёта границы числа гостевых команд. */
enum RegisterWorkOp
{
    WorkAdd,       /* Both sections may execute along the same path. */
    WorkMaximum,   /* Either path may execute. */
    WorkMultiply,  /* One expression counts repeated passages of the other. */
    WorkCount,     /* The input range supplies the number of extra trips beyond the first. */
    WorkTrips,     /* The input range supplies every trip, excluding the final failed test. */
    WorkBeforeExit, /* Trips before the final visit, clamped to zero. */
    WorkIfVisited  /* Use the left cost when the right trip count is nonzero. */
};


/* EN: One operation in the topologically ordered reservation expressions.
 * RU: Одна операция в топологически упорядоченных выражениях резерва. */
struct RegisterWorkExpression
{
    RegisterWorkOp opcode;
    RegisterWork left;
    RegisterWork right;
    size_t count; /* Range ordinal for WorkCount. */
};


/* EN: Combine costs, folding constants and rejecting overflow where both sides are known.
 * RU: Объединить затраты, свернув константы и отклонив переполнение известных операндов. */
bool combine_register_work(RegisterLoop &loop, RegisterWorkOp opcode, RegisterWork &left, const RegisterWork &right);


/* EN: Compute the number of visits without signed wrap. Endpoints are already validated.
 * RU: Вычислить число проходов без знакового переполнения по проверенным границам. */
bool register_trip_count(const RegisterCountRange &range, int32_t initial, int32_t limit, size_t &trips);


/* EN: Register an entry-dependent count, using every visit when all_visits is set.
 * RU: Зарегистрировать входную границу, учитывая все проходы при all_visits. */
RegisterWork reserve_register_count(RegisterLoop &loop, const RegisterCountRange &range, bool all_visits);


/* EN: Evaluate a serialized work reservation before transferring any written guest state.
 * RU: Вычислить записанный резерв работы до переноса любого изменённого гостевого состояния. */
bool resolve_register_work(const FVM_Value *locals, const unsigned char *source,
                           const RegisterLoopHeader &header, size_t &required);
}
#endif
