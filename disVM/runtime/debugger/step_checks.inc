/* Copyright (c) 2026 bhgv
 * EN: Apply an admitted Dis step at the source owner's instruction boundary.
 * RU: Применять принятый шаг Dis на границе инструкции исходного владельца.
 */


/* EN/RU: See internal.h. / См. internal.h. */
void dvm_debug_clear_step(DebugTarget *target)
{
    target->step_after = 0;
    target->step_over = NULL;
    target->step_out = 0;
    target->step_frame = NULL;
    target->step_module = NULL;
    target->step_end = 0;
}


/* EN: Skip nested frames for Next/Finish, and forward PCs inside an admitted interval.
 * A backward edge stops even on the same line so a single-line loop remains inspectable.
 * RU: Пропустить вложенные кадры для Next/Finish и прямой ход внутри интервала.
 * Обратный переход останавливает даже на той же строке, чтобы видеть однострочный цикл. */
static int step_at(DebugTarget *target, const REG *registers, const DVM_DiagnosticLocation *location)
{
    if (!target->step_after || (target->step_over &&
        ((target->step_out && registers->FP == target->step_over) ||
         dvm_debug_nested(registers->FP, target->step_over))))
    {
        return 0;
    }
    if (target->step_end && registers->FP == target->step_frame && registers->M == target->step_module &&
        (location->flags & DVM_LOCATION_VALID) && location->next_pc > target->step_pc &&
        location->next_pc < target->step_end)
    {
        target->step_pc = location->next_pc;
        return 0;
    }
    return 1;
}
