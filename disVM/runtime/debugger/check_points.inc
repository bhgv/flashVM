/* Copyright (c) 2026 bhgv
 * EN: Apply admitted module coordinates at the resident's own instruction boundary.
 * RU: Применять принятые координаты модуля на границе инструкции самой задачи.
 */


/* [GC:] EN: Check exact coordinates before sampling operands. An unavailable operand parks the owner
 * with a diagnostic. An independent pause or step takes precedence over a conditional point.
 * RU: Проверить точные координаты перед чтением операндов. Недоступный операнд останавливает задачу
 * с диагностикой. Независимая пауза или завершение шага имеют приоритет над условием. */
static void apply_points(DebugTarget *target, const REG *registers, const DVM_DiagnosticLocation *location,
                         int returning, const Inst *store)
{
    const int mask = DVM_LOCATION_VALID | DVM_LOCATION_PATH_TRUNCATED;
    if (target->requested || (location->flags & mask) != DVM_LOCATION_VALID)
    {
        return;
    }
    for (unsigned i = 0; i < target->point_count; ++i)
    {
        const DebugPoint *point = target->points + i;
        if (point->pc >= location->nprog || strcmp(point->path, location->path))
        {
            continue;
        }
        int pc = location->next_pc;
        DebugReturnValue returned = {0};
        if (point->condition.on_return)
        {
            if (!returning || !return_line(registers, point->pc, pc))
            {
                continue;
            }
            returned = read_return_value(registers, store);
        }
        else if (point->pc != pc)
        {
            continue;
        }
        int match = dvm_debug_match_condition(&point->condition, registers, location->nprog, pc, &returned);
        if (match)
        {
            target->guard_error = match < 0;
            dvm_debug_clear_step(target);
            target->requested = 1;
            return;
        }
    }
}
