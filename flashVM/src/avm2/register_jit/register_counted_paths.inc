/* Copyright (c) 2027 bhgv
 * EN: Reserve work for the repeated and exiting paths of a verified counted body.
 * RU: Резервировать работу повторяющихся и выходящих путей проверенного счётного тела.
 */


/* EN: One possible destination kind with its longest path cost.
 * RU: Достижимость одного вида завершения и наибольшая работа до него. */
struct CountedPath
{
    RegisterWork work; /* Work along the longest path of this kind. */
    bool reachable;    /* A path reaches this destination kind. */
};


/* EN: Distinguish returning to the loop header from leaving the counted body.
 * RU: Различать переход к заголовку цикла и выход из счётного тела. */
struct CountedPaths
{
    CountedPath repeat; /* Through the sole latch, excluding the next header test. */
    CountedPath exit;   /* Through a side exit and the continuation to method return. */
};


/* EN: Read paths from a later body block or a previously reserved forward exit.
 * RU: Прочитать пути позднего блока тела либо ранее посчитанного прямого выхода. */
CountedPaths counted_successor(size_t target, size_t first, const fvm_detail::vector<CountedPaths> &body,
                               const fvm_detail::vector<RegisterWork> &remaining)
{
    if (target - first < body.size())
    {
        return body[target - first];
    }
    CountedPaths paths = CountedPaths();
    paths.exit.work = remaining[target];
    paths.exit.reachable = true;
    return paths;
}


/* EN: Join the two arms reaching the same destination kind, checking overflow.
 * RU: Объединить две ветви с одним видом завершения, проверяя переполнение. */
bool join_counted_path(RegisterLoop &loop, CountedPath &left, const CountedPath &right)
{
    if (!left.reachable)
    {
        left = right;
        return true;
    }
    return !right.reachable || combine_register_work(loop, WorkMaximum, left.work, right.work);
}


/* EN: Summarize the body from last block to first. Count a continuation only
 * on paths leaving the cycle, so it is never multiplied by the number of visits.
 * RU: Посчитать работу тела от последнего блока к первому. Продолжение входит
 * только в выходящие пути и не умножается на число проходов. */
bool counted_body_paths(RegisterLoop &loop, const RegisterCountedCycle &cycle,
                        const fvm_detail::vector<RegisterWork> &remaining, CountedPaths &entry)
{
    const size_t first = cycle.header + 2;
    fvm_detail::vector<CountedPaths> body(cycle.latch + 1 - first);
    for (size_t i = cycle.latch + 1; i > first; --i)
    {
        const size_t index = i - 1;
        const RegisterBlock &block = loop.blocks[index];
        if (!block.work)
        {
            continue;
        }
        CountedPaths &paths = body[index - first];
        if (index == cycle.latch)
        {
            paths.repeat.reachable = true;
        }
        else
        {
            paths = counted_successor(block.taken, first, body, remaining);
            if (block.condition.left != NoRegisterValue)
            {
                const CountedPaths next = counted_successor(block.next, first, body, remaining);
                if (!join_counted_path(loop, paths.repeat, next.repeat) || !join_counted_path(loop, paths.exit, next.exit))
                {
                    return false;
                }
            }
        }
        RegisterWork cost = RegisterWork();
        if (!block_work(loop, block, cost) ||
            (paths.repeat.reachable && !combine_register_work(loop, WorkAdd, paths.repeat.work, cost)) ||
            (paths.exit.reachable && !combine_register_work(loop, WorkAdd, paths.exit.work, cost)))
        {
            return false;
        }
    }
    entry = body.front();
    return entry.repeat.reachable;
}


/* EN: Add a work expression after the values on which it depends.
 * RU: Добавить выражение работы после значений, от которых оно зависит. */
RegisterWork append_counted_work(RegisterLoop &loop, RegisterWorkOp op, const RegisterWork &left,
                                 const RegisterWork &right)
{
    const RegisterWorkExpression expression = {op, left, right, 0};
    loop.work_expressions.push_back(expression);
    const RegisterWork result = {0, loop.work_expressions.size()};
    return result;
}


/* EN: Raise the normal completion bound if a side exit on the final possible
 * visit costs more. A zero-trip loop cannot execute the side exit.
 * RU: Повысить резерв полного прохода, если выход на последнем возможном
 * повторе дороже. Цикл с нулём проходов не исполняет боковой выход. */
bool reserve_side_exit(RegisterLoop &loop, RegisterWork &normal, const RegisterWork &iteration,
                       const RegisterWork &finish, const RegisterWork &visits, RegisterWork exit)
{
    if ((!visits.expression && !visits.fixed) || (!iteration.expression && !finish.expression && !exit.expression &&
        (exit.fixed <= finish.fixed || exit.fixed - finish.fixed <= iteration.fixed)))
    {
        return true;
    }
    RegisterWork prior = visits;
    if (visits.expression)
    {
        prior = append_counted_work(loop, WorkBeforeExit, visits, RegisterWork());
    }
    else
    {
        --prior.fixed;
    }
    if (!combine_register_work(loop, WorkMultiply, prior, iteration) ||
        !combine_register_work(loop, WorkAdd, exit, prior))
    {
        return false;
    }
    if (visits.expression)
    {
        exit = append_counted_work(loop, WorkIfVisited, exit, visits);
    }
    return combine_register_work(loop, WorkMaximum, normal, exit);
}


/* EN: Reserve every repeating visit and the failed header test, or a shorter
 * sequence followed by an early exit. Prefix work is already in work.
 * RU: Зарезервировать повторы и ложную проверку либо меньше повторов с ранним
 * выходом. Работа предзаголовка уже содержится в work. */
bool header_count_work(RegisterLoop &loop, const RegisterCountedCycle &cycle,
                       const fvm_detail::vector<RegisterWork> &remaining, const RegisterWork &visits, RegisterWork &work)
{
    CountedPaths paths;
    RegisterWork test = RegisterWork();
    if (!counted_body_paths(loop, cycle, remaining, paths) || !block_work(loop, loop.blocks[cycle.header], test))
    {
        return false;
    }
    RegisterWork iteration = paths.repeat.work;
    RegisterWork finish = remaining[cycle.header + 1];
    if (!combine_register_work(loop, WorkAdd, iteration, test) || !combine_register_work(loop, WorkAdd, finish, test))
    {
        return false;
    }
    RegisterWork normal = iteration;
    if (!combine_register_work(loop, WorkMultiply, normal, visits) || !combine_register_work(loop, WorkAdd, normal, finish))
    {
        return false;
    }
    if (paths.exit.reachable && (!combine_register_work(loop, WorkAdd, paths.exit.work, test) ||
        !reserve_side_exit(loop, normal, iteration, finish, visits, paths.exit.work)))
    {
        return false;
    }
    return combine_register_work(loop, WorkAdd, work, normal);
}
