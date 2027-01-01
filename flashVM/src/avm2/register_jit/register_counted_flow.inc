/* Copyright (c) 2027 bhgv
 * EN: Compute the longest charged path in a register graph with proved counts.
 * RU: Считать наибольшую оплачиваемую работу в графе с доказанным числом повторов.
 */

#include "register_header_count.inc"


/* EN: Combine the original instructions in block with its routed callee work.
 * RU: Сложить исходные команды блока с работой встроенных на его пути методов. */
bool block_work(RegisterLoop &loop, const RegisterBlock &block, RegisterWork &cost)
{
    cost.fixed = block.work;
    return combine_register_work(loop, WorkAdd, cost, block.extra_work);
}


/* EN: Charge every body visit of cycle and the final failed header test followed by continuation.
 * RU: Учесть все проходы тела cycle, последнюю ложную проверку и продолжение. */
bool header_count_work(RegisterLoop &loop, const RegisterCountedCycle &cycle, const RegisterWork &continuation,
                       const RegisterWork &visits, RegisterWork &work)
{
    RegisterWork test = RegisterWork();
    if (!block_work(loop, loop.blocks[cycle.header], test))
    {
        return false;
    }
    RegisterWork iteration = test;
    for (size_t i = cycle.header + 2; i <= cycle.latch; ++i)
    {
        RegisterWork body = RegisterWork();
        if (!block_work(loop, loop.blocks[i], body) || !combine_register_work(loop, WorkAdd, iteration, body))
        {
            return false;
        }
    }
    return combine_register_work(loop, WorkMultiply, iteration, visits) &&
        combine_register_work(loop, WorkAdd, work, iteration) && combine_register_work(loop, WorkAdd, work, test) &&
        combine_register_work(loop, WorkAdd, work, continuation);
}


/* EN: Reserve a complete passage. Resolve a counted back edge at its preheader
 * after all its block costs have been computed. An ordinary loop reserves one
 * iteration and has a separate machine budget check at its repeated entry.
 * RU: Зарезервировать полный проход. Учесть доказанный повтор в предзаголовке
 * после подсчёта работы всех его блоков. Обычный цикл резервирует одну итерацию
 * и отдельно проверяет бюджет на машинном обратном переходе. */
bool maximum_work(RegisterLowering &state, fvm_detail::vector<RegisterCountedCycle> &cycles)
{
    RegisterLoop &loop = state.loop;
    const fvm_detail::vector<RegisterBlock> &blocks = loop.blocks;
    fvm_detail::vector<RegisterWork> remaining(blocks.size() + 1);
    size_t pending = cycles.size();
    for (size_t i = blocks.size(); i != 0; --i)
    {
        const size_t index = i - 1;
        const RegisterBlock &block = blocks[index];
        RegisterWork next = remaining[block.taken > index ? block.taken : blocks.size()];
        RegisterWork cost = RegisterWork();
        if ((block.condition.left != NoRegisterValue && block.next &&
             !combine_register_work(loop, WorkMaximum, next, remaining[block.next])) ||
            !block_work(loop, block, cost))
        {
            return false;
        }
        RegisterWork &work = remaining[index];
        work = cost;
        if (!combine_register_work(loop, WorkAdd, work, next))
        {
            return false;
        }
        if (pending && i == cycles[pending - 1].header)
        {
            RegisterCountedCycle &cycle = cycles[--pending];
            if (cycle.test_at_head)
            {
                work = cost;
                if (!prove_header_count(state, cycle) || !header_count_work(loop, cycle,
                        remaining[cycle.header + 1], reserve_counted_repeats(loop, cycle), work))
                {
                    return false;
                }
                continue;
            }
            const RegisterWork repeats = reserve_counted_repeats(loop, cycle);
            RegisterWork extra = RegisterWork();
            RegisterWork test = RegisterWork();
            if (repeats.fixed || repeats.expression || cycle.range.top_tested)
            {
                for (size_t j = cycle.header; j <= cycle.latch; ++j)
                {
                    test = RegisterWork();
                    if (!block_work(loop, blocks[j], test) || !combine_register_work(loop, WorkAdd, extra, test))
                    {
                        return false;
                    }
                }
            }
            if (!extend_counted_work(loop, work, cycle, cost, remaining[cycle.header], test, extra, repeats))
            {
                return false;
            }
        }
    }
    loop.maximum_work = remaining[0];
    return true;
}
