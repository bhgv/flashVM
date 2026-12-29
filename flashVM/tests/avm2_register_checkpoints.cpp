/* Copyright (c) 2026 bhgv
 * EN: Exercise an observed long loop with pause, step, exact breakpoint and cancellation.
 * RU: Проверить паузу, шаг, точную остановку и отмену в наблюдаемом длинном цикле.
 */
#include "avm2_register_callee_fixture.hpp"
#include "flashvm/source_debug.h"
#include "../src/avm2/debug_values.hpp"
#include "../src/jit/mode_internal.hpp"
#include "../src/avm2/register_jit/register_checkpoint.hpp"

namespace
{
const unsigned long DoseBound = 512;          /* Visits in one complete inner countdown. */
const unsigned long TriggerWork = 240;        /* Request Pause while the first dose is still running. */
const unsigned long CancelWork = 8200;        /* Request cancellation after native work has progressed. */
const unsigned long DoseHeader = 2;            /* Offset of getlocal0 after init in dose_body(). */
const unsigned long DoseUpdate = 11;           /* Offset of declocal_i after the field write. */


/* EN: Results of mailbox observation on the active owner.
 * RU: Результаты опроса управляющего ящика у активного владельца. */
struct Observation
{
    FVM_Context *context;                 /* Borrowed while the fixture runs. */
    unsigned long first_native;           /* Native entries at first dose observation. */
    unsigned long stopped_native;         /* Native entries at the delivered Pause. */
    unsigned long requested_at;           /* Work charged at the request. */
    unsigned long stops;                  /* Number of delivered debugger stops. */
    double visits;                         /* Field value copied at Pause. */
    double counter;                       /* Live countdown local observed at Pause. */
    bool static_point;                     /* Arm the selected stop before execution instead of inside a probe. */
};


/* EN: Request a pause only at the inner loop header, after some of its writes.
 * RU: Запросить паузу у заголовка внутреннего цикла после нескольких записей. */
FVM_Result ask_pause(void *state, bool &pause)
{
    Observation &probe = *static_cast<Observation *>(state);
    FVM_Context &context = *probe.context;
    if (context.debug_function != fvm_detail::string("abc#3") || context.debug_offset != DoseHeader)
    {
        return FVM_OK;
    }
    if (!probe.first_native)
    {
        probe.first_native = context.execution_mode.stats.native_entries;
    }
    if (!probe.requested_at && context.avm1_steps >= TriggerWork)
    {
        probe.requested_at = context.avm1_steps;
        pause = true;
    }
    return FVM_OK;
}


/* EN: Check the published counter and the field, then request one exact bytecode step.
 * RU: Сверить опубликованный счётчик и поле, затем запросить один шаг байткода. */
FVM_Result stop(FVM_Context *context, const FVM_DebugBreakpoint *point, void *state)
{
    Observation &probe = *static_cast<Observation *>(state);
    FVM_Value receiver, counter, field;
    if (std::strcmp(point->function, "abc#3") || fvm_crash_register(context, 0, 0, &receiver) != FVM_OK ||
        fvm_crash_register(context, 0, 2, &counter) != FVM_OK || receiver.type != FVM_VALUE_OBJECT ||
        fvm_avm2::debug_declared_field(*receiver.object, "value", 5, field) != FVM_OK ||
        field.type != FVM_VALUE_NUMBER || counter.type != FVM_VALUE_NUMBER)
    {
        return FVM_ERROR;
    }
    ++probe.stops;
    if (probe.static_point)
    {
        return probe.stops == 1 && point->offset == DoseUpdate && field.number == 1 &&
            counter.number == DoseBound ? fvm_debug_set_breakpoint(context, point->function, DoseUpdate, 0) : FVM_ERROR;
    }
    if (probe.stops == 1 && point->offset == DoseHeader && field.number > 0 &&
        field.number + counter.number == DoseBound)
    {
        probe.visits = field.number;
        probe.counter = counter.number;
        probe.stopped_native = context->execution_mode.stats.native_entries;
        return fvm_debug_step_action(context);
    }
    return probe.stops == 2 && point->offset == DoseHeader + 1 &&
        field.number == probe.visits && counter.number == probe.counter ? FVM_OK : FVM_ERROR;
}


/* EN: Set the actual debugger and mailbox hooks before entering the fixture.
 * RU: Подключить штатные крючки отладчика и почтового ящика перед запуском. */
FVM_Result install_debugger(FVM_Context *context, void *state)
{
    Observation &probe = *static_cast<Observation *>(state);
    probe.context = context;
    FVM_Result result = fvm_debug_set_breakpoint_handler(context, stop, &probe);
    if (result != FVM_OK)
    {
        return result;
    }
    if (probe.static_point)
    {
        result = fvm_debug_set_breakpoint(context, "abc#3", 99, 1);
        return result == FVM_OK ? fvm_debug_set_breakpoint(context, "abc#3", DoseUpdate, 1) : result;
    }
    fvm_debug_set_checkpoint_probe(context, ask_pause, &probe);
    return FVM_OK;
}


/* EN: Cancel at the first owner checkpoint beyond the requested guest work.
 * RU: Отменить в первой контрольной точке за заданным объёмом работы. */
FVM_Result ask_cancel(void *state, bool &)
{
    Observation &probe = *static_cast<Observation *>(state);
    if (probe.context->avm1_steps < CancelWork)
    {
        return FVM_OK;
    }
    probe.requested_at = probe.context->avm1_steps;
    probe.stopped_native = probe.context->execution_mode.stats.native_entries;
    return FVM_ERROR;
}


/* EN: Install the Test Movie style cancel probe without a debugger.
 * RU: Подключить опрос отмены как у Test Movie без отладчика. */
FVM_Result install_cancel(FVM_Context *context, void *state)
{
    Observation &probe = *static_cast<Observation *>(state);
    probe.context = context;
    fvm_debug_set_checkpoint_probe(context, ask_cancel, &probe);
    return FVM_OK;
}


/* EN: Attach a line stop from the owner probe after an actual slice of work.
 * RU: Установить точку строки из опроса владельца после реальной порции работы. */
FVM_Result arm_inner_line(void *state, bool &)
{
    Observation &probe = *static_cast<Observation *>(state);
    FVM_Context *context = probe.context;
    if (probe.requested_at || context->debug_line != 41 || context->debug_offset != DoseHeader + 4)
    {
        return FVM_OK;
    }
    if (!probe.first_native)
    {
        probe.first_native = context->execution_mode.stats.native_entries;
    }
    if (context->avm1_steps < TriggerWork)
    {
        return FVM_OK;
    }
    probe.requested_at = context->avm1_steps;
    probe.stopped_native = context->execution_mode.stats.native_entries;
    const char condition[] = "this.value > 0";
    return fvm_debug_set_abc_source_condition(context, "Counter.as", 42, condition, sizeof(condition) - 1);
}


/* EN: Require an exact first stop after the write, followed by one at the continuation.
 * RU: Проверить точную остановку после записи и следующую у продолжения цикла. */
FVM_Result line_stop(FVM_Context *context, const FVM_DebugBreakpoint *point, void *state)
{
    Observation &probe = *static_cast<Observation *>(state);
    FVM_Value receiver, counter, field;
    if (std::strcmp(point->source, "Counter.as") || std::strcmp(point->function, "abc#3") ||
        fvm_crash_register(context, 0, 0, &receiver) != FVM_OK || receiver.type != FVM_VALUE_OBJECT ||
        fvm_crash_register(context, 0, 2, &counter) != FVM_OK || counter.type != FVM_VALUE_NUMBER ||
        fvm_avm2::debug_declared_field(*receiver.object, "value", 5, field) != FVM_OK ||
        field.type != FVM_VALUE_NUMBER)
    {
        return FVM_ERROR;
    }
    ++probe.stops;
    if (probe.stops == 1 && point->line == 42 && point->offset == DoseUpdate + 4 &&
        field.number + counter.number == DoseBound + 1 && counter.number > 0 &&
        (probe.static_point ? field.number == 1 : field.number > 1))
    {
        return fvm_debug_set_abc_source_breakpoint(context, point->source, point->line, 0);
    }
    if (probe.stops == 2 && point->line == 43 && counter.number == 0 && field.number == DoseBound)
    {
        return fvm_debug_set_abc_source_breakpoint(context, point->source, point->line, 0);
    }
    return FVM_ERROR;
}


/* EN: Arm a namesake in another file, a stop at the exit and a static or delayed inner stop.
 * RU: Задать одноимённую строку в другом файле, выход и немедленную либо отложенную точку внутри. */
FVM_Result install_lines(FVM_Context *context, void *state)
{
    Observation &probe = *static_cast<Observation *>(state);
    probe.context = context;
    if (fvm_debug_set_breakpoint_handler(context, line_stop, &probe) != FVM_OK ||
        fvm_debug_set_abc_source_breakpoint(context, "Other.as", 42, 1) != FVM_OK ||
        fvm_debug_set_abc_source_breakpoint(context, "Counter.as", 43, 1) != FVM_OK)
    {
        return FVM_ERROR;
    }
    if (probe.static_point)
    {
        return fvm_debug_set_abc_source_breakpoint(context, "Counter.as", 42, 1);
    }
    fvm_debug_set_checkpoint_probe(context, arm_inner_line, &probe);
    return FVM_OK;
}


/* EN: Compare mapped runs to the unobserved interpreter and prove native work before rearming.
 * RU: Сверить размеченные запуски с интерпретатором и проверить машинную работу до смены точек. */
bool verify_lines(bool require)
{
    const Bytes swf = program(Nested, 0, DoseBound, 1, 0, true);
    const Outcome base = play(swf, Modes[0], 0);
    for (size_t i = 0; i < sizeof(Modes) / sizeof(*Modes); ++i)
    {
        for (unsigned delayed = 0; delayed < 2; ++delayed)
        {
            Observation probe = Observation();
            probe.static_point = !delayed;
            const Outcome out = play(swf, Modes[i], 0, install_lines, &probe);
            if (out.status != FVM_OK || base.status != FVM_OK || out.lines != base.lines || out.work != base.work ||
                probe.stops != 2 || (delayed && require && i == 2 && probe.stopped_native <= probe.first_native))
            {
                std::fprintf(stderr, "mode %d delayed %u status %d stops %lu work %lu/%lu native %lu/%lu\n",
                    Modes[i], delayed, out.status, probe.stops, out.work, base.work, probe.stopped_native, probe.first_native);
                return false;
            }
        }
    }
    return true;
}


/* EN: Check Pause and step at a published header, byte-offset precision and exact final work.
 * RU: Проверить паузу и шаг на опубликованном заголовке, точную остановку и итоговый учёт работы. */
bool verify(bool require)
{
    const Bytes swf = program(Nested, 0, DoseBound, 1, 0);
    const Outcome base = play(swf, Modes[0], 0);
    if (base.status != FVM_OK || base.lines != std::vector<std::string>(1, "262144"))
    {
        return false;
    }
    for (size_t i = 0; i < sizeof(Modes) / sizeof(*Modes); ++i)
    {
        Observation pause = Observation();
        const Outcome resumed = play(swf, Modes[i], 0, install_debugger, &pause);
        if (resumed.status != base.status || resumed.lines != base.lines || resumed.work != base.work ||
            pause.stops != 2 || (require && i == 2 && pause.stopped_native <= pause.first_native))
        {
            std::fprintf(stderr, "mode %d pause %d stops %lu work %lu/%lu native %lu/%lu\n",
                Modes[i], resumed.status, pause.stops, resumed.work, base.work, pause.stopped_native, pause.first_native);
            return false;
        }
        Observation point = Observation();
        point.static_point = true;
        const Outcome with_point = play(swf, Modes[i], 0, install_debugger, &point);
        if (with_point.status != base.status || with_point.lines != base.lines || with_point.work != base.work ||
            point.stops != 1)
        {
            std::fprintf(stderr, "mode %d offset %d stops %lu work %lu/%lu\n",
                         Modes[i], with_point.status, point.stops, with_point.work, base.work);
            return false;
        }
        Observation cancel = Observation();
        const Outcome halted = play(swf, Modes[i], 0, install_cancel, &cancel);
        if (halted.status != FVM_ERROR || !halted.lines.empty() || !cancel.requested_at ||
            halted.work != cancel.requested_at || halted.work < CancelWork || halted.work >= base.work ||
            (require && i == 2 && halted.work - CancelWork > FVM_AVM2_REGISTER_POLL_WORK))
        {
            std::fprintf(stderr, "mode %d cancellation %d work %lu request %lu\n",
                         Modes[i], halted.status, halted.work, cancel.requested_at);
            return false;
        }
    }
    return true;
}
}


/* EN: Check observation and continuation using all three engine choices.
 * RU: Проверить наблюдение и продолжение во всех трёх режимах. */
int main(int argc, char **argv)
{
    const bool require = argc == 2 && std::strcmp(argv[1], "--require-register-checkpoints") == 0;
    if (!verify_lines(require) || !verify(require))
    {
        return 1;
    }
    std::puts("PASS AVM2 bounded native checkpoints, pause with live fields, step, source lines, exact offset and cancellation");
    return 0;
}
