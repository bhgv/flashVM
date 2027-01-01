/* Copyright (c) 2027 bhgv
 * EN: Check complete and suspended native returns from general AVM2 loops.
 * RU: Проверить полные и приостановленные машинные возвраты из общих циклов AVM2.
 */


/* EN: Append a body first reached through its backward edge. Each visit
 * subtracts 2 + (remaining & 1) and copies remaining to seed on a match.
 * RU: Добавить тело с первым входом через обратное ребро. На каждом
 * проходе вычесть 2 + (remaining & 1), а при совпадении переписать seed. */
void append_general_loop(Bytes &code, bool stored_condition)
{
    const size_t first_test = branch(code, 0x10);
    const size_t head = code.size();
    const unsigned char equal[] = {0xd1, 0xd2}; /* remaining, match */
    append(code, equal);
    size_t skip_store;
    if (stored_condition)
    {
        const unsigned char save[] = {0xab, 0x63, 6, 0x62, 6}; /* Compiler-style saved Boolean. */
        append(code, save);
        const size_t hit = branch(code, 0x11); /* iftrue */
        skip_store = branch(code, 0x10);
        link(code, hit, code.size());
    }
    else
    {
        skip_store = branch(code, 0x14); /* ifne */
    }
    const unsigned char store[] = {0xd1, 0xd7}; /* seed = remaining */
    append(code, store);
    link(code, skip_store, code.size());
    const unsigned char visit[] = {0xd1, 0xd1, 0x24, 1, 0xa8, 0x24, 2, 0xc5, 0xc6, 0xd5,
        0xc2, 4}; /* remaining -= 2 + (remaining & 1); ++visits */
    append(code, visit);
    link(code, first_test, code.size());
    const unsigned char test[] = {0xd1, 0x24, 0};
    append(code, test);
    link(code, branch(code, 0x17), head); /* ifgt */
}


/* EN: Build a returning method with one loop or two successive resume targets.
 * RU: Собрать возвращающий метод с одним циклом либо двумя целями продолжения. */
Bytes general_return_movie(double remaining, double match, bool second = false)
{
    const unsigned char pools[] = {16, 0, 46, 0, 0, 0, 3};
    Bytes abc(pools, pools + sizeof(pools));
    number(abc, remaining);
    number(abc, match);
    abc.push_back(3);
    string(abc, "trace");
    string(abc, "Number");
    const unsigned char tables[] = {2, 0x16, 0, 0, 3, 7, 1, 1, 7, 1, 2,
        2, 0, 0, 0, 0, 3, 2, 2, 2, 2, 0, 0, 0, 0, 1, 0, 0, 2};
    append(abc, tables);
    const unsigned char entry[] = {0xd0, 0x30, 0x5d, 1, 0xd0,
        0x2f, 1, 0x2f, 2, 0x24, 90, 0x44, 1, 3, 0x4f, 1, 1, 0x47};
    body(abc, 0, 5, 1, 0, 1, entry, sizeof(entry));

    const unsigned char setup[] = {0xd0, 0x30, 0x24, 0, 0x63, 4};
    Bytes code(setup, setup + sizeof(setup));
    if (second)
    {
        const unsigned char keep[] = {0xd1, 0x63, 5}; /* Save the start for the second loop. */
        append(code, keep);
    }
    append_general_loop(code, false);
    if (second)
    {
        const unsigned char restart[] = {0x62, 5, 0xd5};
        append(code, restart);
        append_general_loop(code, true);
    }
    const unsigned char result[] = {0xd3, 0x62, 4, 0xc5, 0x48}; /* return seed + visits */
    append(code, result);
    body(abc, 1, 3, second ? 7 : 5, 0, 1, &code[0], code.size());
    return movie(abc, 0);
}


/* EN: Compare the halt, trace and exact amount charged at a guest cutoff.
 * RU: Сверить остановку, trace и точное число команд на гостевом лимите. */
bool general_same_outcome(const Outcome &reference, const Outcome &actual)
{
    return actual.status == reference.status && actual.work == reference.work &&
        actual.lines == reference.lines && actual.error == reference.error;
}


const size_t GeneralReturnDoses = 8; /* Space to observe checkpoints across both long loops. */
const unsigned long GeneralReturnReserve = 32; /* More than one traversal of either loop path. */
const unsigned long GeneralReturnRequest = FVM_AVM2_REGISTER_POLL_WORK + 100; /* After one full passage. */


/* EN: Capture each observed native passage and optionally cancel on the owner.
 * RU: Записать наблюдаемые машинные проходы и при необходимости отменить у владельца. */
struct GeneralReturnProbe
{
    FVM_Context *context; /* Context owning the work counters. */
    unsigned long before; /* Work at the last observation before native entry. */
    unsigned long resumed[GeneralReturnDoses]; /* Work after each of the first machine passages. */
    unsigned long regions; /* Last observed count of executed machine passages. */
    size_t samples; /* Number of work measurements stored. */
    unsigned long cancel_at; /* Work threshold for the host request, or zero. */
    unsigned long canceled; /* Work charged when the host canceled. */
};


/* EN: Sample newly executed passages and deliver cancellation at a checkpoint.
 * RU: Записать новые проходы и доставить отмену в контрольной точке. */
FVM_Result observe_general_return(void *data, bool &)
{
    GeneralReturnProbe &probe = *static_cast<GeneralReturnProbe *>(data);
    const unsigned long work = probe.context->avm1_steps;
    const unsigned long regions = probe.context->execution_mode.abc_register_regions;
    if (!regions)
    {
        probe.before = work;
    }
    else if (regions != probe.regions && probe.samples < GeneralReturnDoses)
    {
        probe.resumed[probe.samples++] = work;
        probe.regions = regions;
    }
    if (probe.cancel_at && work >= probe.cancel_at)
    {
        probe.canceled = work;
        return FVM_ERROR;
    }
    return FVM_OK;
}


/* EN: Require successive machine checkpoints with near-quantum doses.
 * RU: Потребовать последовательные машинные контрольные точки с почти полным квантом. */
bool full_general_doses(const GeneralReturnProbe &probe, size_t count)
{
    unsigned long previous = probe.before;
    if (!previous || probe.samples < count)
    {
        return false;
    }
    for (size_t i = 0; i < count; ++i)
    {
        const unsigned long next = probe.resumed[i];
        if (next <= previous || next - previous < FVM_AVM2_REGISTER_POLL_WORK - GeneralReturnReserve ||
            next - previous > FVM_AVM2_REGISTER_POLL_WORK)
        {
            return false;
        }
        previous = next;
    }
    return true;
}


/* EN: Enable checkpoints without arming a breakpoint or changing execution.
 * RU: Включить контрольные точки без останова и изменения исполнения. */
FVM_Result install_general_return_probe(FVM_Context *context, void *data)
{
    static_cast<GeneralReturnProbe *>(data)->context = context;
    fvm_debug_set_checkpoint_probe(context, observe_general_return, data);
    return FVM_OK;
}


/* EN: Compare every short-loop cutoff through both sides of the conditional store.
 * RU: Сверить все отсечки короткого цикла по обе стороны от условной записи. */
bool verify_short_general_return(bool require)
{
    const Bytes swf = general_return_movie(11, 8);
    const Outcome base = play(swf, Modes[0], 0);
    if (base.status != FVM_OK || base.lines != std::vector<std::string>(1, "13"))
    {
        std::fprintf(stderr, "short general return status %d work %lu\n", base.status, base.work);
        return false;
    }
    for (unsigned long cutoff = 0; cutoff <= base.work; ++cutoff)
    {
        const Outcome reference = cutoff ? play(swf, Modes[0], cutoff) : base;
        for (size_t mode = 1; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
        {
            const Outcome out = play(swf, Modes[mode], cutoff);
            const unsigned long entries = 3; /* Script, method and one region through the return. */
            if (!general_same_outcome(reference, out) ||
                (require && !cutoff && mode == 2 && (out.regions != 1 || out.native != entries)))
            {
                std::fprintf(stderr, "short general return cutoff %lu mode %d work %lu/%lu status %d/%d native %lu regions %lu\n",
                    cutoff, Modes[mode], out.work, reference.work, out.status, reference.status, out.native, out.regions);
                return false;
            }
        }
    }
    return true;
}


/* EN: Run beyond one slice. The returned sum detects restoration of visits
 * and either the value written in the first slice or the untouched argument.
 * RU: Исполнить больше одной порции. Возвращаемая сумма проверяет перенос
 * счётчика посещений и записанного в первой порции либо исходного аргумента. */
bool verify_long_general_return(double match, const char *answer, bool require, bool second = false)
{
    const Bytes swf = general_return_movie(2000, match, second);
    const Outcome base = play(swf, Modes[0], 0);
    if (base.status != FVM_OK || base.lines != std::vector<std::string>(1, answer) ||
        base.work <= FVM_AVM2_REGISTER_POLL_WORK)
    {
        std::fprintf(stderr, "long general return match %.0f status %d work %lu\n", match, base.status, base.work);
        return false;
    }
    for (size_t mode = 1; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
    {
        GeneralReturnProbe probe = GeneralReturnProbe();
        const Outcome out = play(swf, Modes[mode], base.work + GeneralReturnReserve, install_general_return_probe, &probe);
        const size_t complete_doses = second ? 8 : 3;
        const bool complete = out.regions == complete_doses + 1 &&
            full_general_doses(probe, complete_doses) && probe.resumed[complete_doses - 1] < base.work;
        if (!general_same_outcome(base, out) || (require && mode == 2 && !complete))
        {
            std::fprintf(stderr, "long general return match %.0f mode %d work %lu/%lu status %d/%d regions %lu checkpoint %lu..%lu..%lu..%lu\n",
                match, Modes[mode], out.work, base.work, out.status, base.status, out.regions,
                probe.before, probe.resumed[0], probe.resumed[1], probe.resumed[2]);
            return false;
        }
    }
    return true;
}


/* EN: Exhaust budgets both just after a full passage and within the next one.
 * RU: Исчерпать бюджет сразу после полного прохода и внутри следующего. */
bool verify_general_resume_limits(bool require)
{
    const Bytes swf = general_return_movie(2000, 1);
    const unsigned long cutoffs[] = {FVM_AVM2_REGISTER_POLL_WORK + 6, FVM_AVM2_REGISTER_POLL_WORK + 960};
    for (size_t test = 0; test < sizeof(cutoffs) / sizeof(*cutoffs); ++test)
    {
        const unsigned long cutoff = cutoffs[test];
        const Outcome base = play(swf, Modes[0], cutoff);
        if (base.status == FVM_OK || base.work != cutoff || !base.lines.empty())
        {
            return false;
        }
        for (size_t mode = 1; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
        {
            GeneralReturnProbe probe = GeneralReturnProbe();
            const Outcome out = play(swf, Modes[mode], cutoff, install_general_return_probe, &probe);
            const bool resumed = full_general_doses(probe, 1) &&
                (!test || (out.regions >= 2 && probe.samples >= 2 && probe.resumed[1] > probe.resumed[0] &&
                           probe.resumed[1] <= cutoff));
            if (!general_same_outcome(base, out) || (require && mode == 2 && !resumed))
            {
                std::fprintf(stderr, "general resume limit %lu mode %d work %lu/%lu status %d/%d regions %lu checkpoint %lu..%lu..%lu\n",
                    cutoff, Modes[mode], out.work, base.work, out.status, base.status, out.regions,
                    probe.before, probe.resumed[0], probe.resumed[1]);
                return false;
            }
        }
    }
    return true;
}


/* EN: Cancel at the first checkpoint after the second native passage begins.
 * RU: Отменить в первой контрольной точке после начала второго машинного прохода. */
bool verify_general_resume_cancel(bool require)
{
    const Bytes swf = general_return_movie(2000, 1998);
    for (size_t mode = 0; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
    {
        GeneralReturnProbe probe = GeneralReturnProbe();
        probe.cancel_at = GeneralReturnRequest;
        const Outcome out = play(swf, Modes[mode], 0, install_general_return_probe, &probe);
        const bool canceled = probe.canceled >= probe.cancel_at && out.work == probe.canceled;
        const bool two_doses = full_general_doses(probe, 2) && probe.canceled == probe.resumed[1] && out.regions == 2;
        if (!canceled || out.status != FVM_ERROR || !out.lines.empty() || (require && mode == 2 && !two_doses))
        {
            std::fprintf(stderr, "general cancellation mode %d work %lu request %lu status %d regions %lu checkpoint %lu..%lu..%lu\n",
                Modes[mode], out.work, probe.canceled, out.status, out.regions, probe.before, probe.resumed[0], probe.resumed[1]);
            return false;
        }
    }
    return true;
}


const unsigned long GeneralReturnHead = 10; /* Byte offset of getlocal1 after the setup and first jump. */


/* EN: Track a pause requested at the backward target and one subsequent ABC step.
 * RU: Отследить паузу в цели обратного перехода и один последующий шаг ABC. */
struct GeneralReturnPause
{
    FVM_Context *context; /* Context that owns the active frame. */
    unsigned long requested; /* Charged work at the pause request. */
    unsigned int stops; /* Pause and exact bytecode step seen by the handler. */
    double remaining; /* Live countdown observed before the first stop. */
    double visits; /* Completed visits observed before the first stop. */
};


/* EN: Ask for pause at the loop header once work has passed one quantum.
 * RU: Запросить паузу на заголовке после первого полного кванта работы. */
FVM_Result request_general_pause(void *data, bool &pause)
{
    GeneralReturnPause &probe = *static_cast<GeneralReturnPause *>(data);
    FVM_Context &context = *probe.context;
    if (!probe.requested && context.avm1_steps >= GeneralReturnRequest &&
        context.debug_function == fvm_detail::string("abc#1") && context.debug_offset == GeneralReturnHead)
    {
        probe.requested = context.avm1_steps;
        pause = true;
    }
    return FVM_OK;
}


/* EN: Inspect the original locals at pause and require one exact ABC step.
 * RU: Проверить исходные локальные на паузе и потребовать один точный шаг ABC. */
FVM_Result general_pause_stop(FVM_Context *context, const FVM_DebugBreakpoint *point, void *data)
{
    GeneralReturnPause &probe = *static_cast<GeneralReturnPause *>(data);
    FVM_Value remaining, seed, visits;
    if (std::strcmp(point->function, "abc#1") ||
        fvm_crash_register(context, 0, 1, &remaining) != FVM_OK || remaining.type != FVM_VALUE_NUMBER ||
        fvm_crash_register(context, 0, 3, &seed) != FVM_OK || seed.type != FVM_VALUE_NUMBER || seed.number != 1998 ||
        fvm_crash_register(context, 0, 4, &visits) != FVM_OK || visits.type != FVM_VALUE_NUMBER ||
        visits.number <= 1 || remaining.number + 2 * visits.number != 2000)
    {
        return FVM_ERROR;
    }
    ++probe.stops;
    if (probe.stops == 1 && point->offset == GeneralReturnHead)
    {
        probe.remaining = remaining.number;
        probe.visits = visits.number;
        return fvm_debug_step_action(context);
    }
    return probe.stops == 2 && point->offset == GeneralReturnHead + 1 &&
        probe.remaining == remaining.number && probe.visits == visits.number ? FVM_OK : FVM_ERROR;
}


/* EN: Set the debugger and owner checkpoint observer before the method starts.
 * RU: Подключить отладчик и наблюдатель владельца до начала метода. */
FVM_Result install_general_pause(FVM_Context *context, void *data)
{
    const FVM_Result ready = fvm_debug_set_breakpoint_handler(context, general_pause_stop, data);
    if (ready == FVM_OK)
    {
        static_cast<GeneralReturnPause *>(data)->context = context;
        fvm_debug_set_checkpoint_probe(context, request_general_pause, data);
    }
    return ready;
}


/* EN: Check the real ABI frame at pause and step, then finish the same loop.
 * RU: Проверить исходный кадр на паузе и шаге и завершить тот же цикл. */
bool verify_general_pause()
{
    const Bytes swf = general_return_movie(2000, 1998);
    const Outcome base = play(swf, Modes[0], 0);
    for (size_t mode = 0; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
    {
        GeneralReturnPause pause = GeneralReturnPause();
        const Outcome out = play(swf, Modes[mode], 0, install_general_pause, &pause);
        if (!general_same_outcome(base, out) || !pause.requested || pause.stops != 2)
        {
            std::fprintf(stderr, "general pause mode %d work %lu/%lu request %lu status %d/%d stops %u\n",
                Modes[mode], out.work, base.work, pause.requested, out.status, base.status, pause.stops);
            return false;
        }
    }
    return true;
}


#include "avm2_register_sliced_fields.inc"


/* EN: Check both ordinary and observed exits from the general loop graph.
 * RU: Проверить обычные и наблюдаемые выходы из графа общего цикла. */
bool verify_general_returns(bool require)
{
    return verify_short_general_return(require) &&
        verify_long_general_return(1998, "2998", require) &&
        verify_long_general_return(1, "1090", require) &&
        verify_long_general_return(1998, "3998", require, true) &&
        verify_general_resume_limits(require) && verify_general_resume_cancel(require) && verify_general_pause() &&
        verify_sliced_fields(require);
}
