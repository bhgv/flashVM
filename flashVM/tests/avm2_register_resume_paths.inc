/* Copyright (c) 2027 bhgv
 * EN: Observe a paused forward caller and check resumption of its scalar locals.
 * RU: Наблюдать приостановленный прямой участок и проверять продолжение с числовыми локальными.
 */


/* EN: Retain the first internal passage's work and native entry count.
 * RU: Сохранить расход команд и число входов после первой внутренней порции. */
struct ForwardPoll
{
    FVM_Context *context; /* Live context, valid until playback finishes. */
    unsigned long work;   /* Work charged at the first qualifying checkpoint. */
    unsigned long entries; /* Register passages completed when the frame is published. */
};


/* EN: Turn on ordinary debug dispatch after a native checkpoint. This forces
 * fallback to the published ABC position with the already executed stores.
 * RU: Включить штатную отладочную диспетчеризацию после контрольной точки.
 * Работа продолжится с опубликованной команды ABC и уже записанных локальных. */
FVM_Result stop_forward_resume(void *data, bool &)
{
    ForwardPoll &poll = *static_cast<ForwardPoll *>(data);
    const unsigned long entries = poll.context->execution_mode.abc_register_regions;
    if (!poll.work && entries && poll.context->avm1_steps > FVM_JIT_POLL_MASK)
    {
        poll.work = poll.context->avm1_steps;
        poll.entries = entries;
        return fvm_debug_set_breakpoint_handler(poll.context, unexpected_stop, 0);
    }
    return FVM_OK;
}


/* EN: Install the host probe in the fresh fixture context before playback.
 * RU: Подключить опрос хоста к новому контексту перед запуском. */
FVM_Result install_forward_resume_probe(FVM_Context *context, void *data)
{
    ForwardPoll &poll = *static_cast<ForwardPoll *>(data);
    poll.context = context;
    fvm_debug_set_checkpoint_probe(context, stop_forward_resume, &poll);
    return FVM_OK;
}


/* EN: Check both paths, an observed side exit, and work cutoffs around the
 * matched native checkpoint. The fractional accumulator must survive unchanged.
 * RU: Проверить обе ветви, выход по опросу и лимиты около машинной контрольной
 * точки. Дробная сумма должна сохраниться при возобновлении. */
bool verify_resumed_paths(bool require)
{
    const InvokeCase cases[] = {InvokeResumePaths, InvokeResumeNaN};
    const char *answers[] = {"1224.5", "816.5"};
    const char *repeated_answers[] = {"9792.5", "6528.5"};
    const char *states[] = {"99", "charCodeAt"};
    const unsigned long repeats = 8;
    for (size_t i = 0; i < sizeof(cases) / sizeof(*cases); ++i)
    {
        const Bytes swf = invoke_movie(cases[i], 1, false);
        const Outcome base = play(swf, Modes[0], 0);
        const Outcome fast = play(swf, Modes[2], 0);
        ForwardPoll poll = {};
        const Outcome stopped = play(swf, Modes[2], 0, install_forward_resume_probe, &poll);
        if (base.status != FVM_OK || base.lines.size() != 3 || base.lines[1] != states[i] ||
            base.lines.back() != answers[i] || !general_same_outcome(base, fast) ||
            !general_same_outcome(base, stopped) ||
            (require && (!poll.work || poll.work >= base.work || fast.regions <= poll.entries || fast.regions > 6 ||
                stopped.regions != poll.entries)))
        {
            std::fprintf(stderr, "forward resume %lu: status %d/%d/%d work %lu/%lu/%lu checkpoint %lu regions %lu/%lu/%lu\n",
                static_cast<unsigned long>(i), base.status, fast.status, stopped.status, base.work,
                fast.work, stopped.work, poll.work, poll.entries, fast.regions, stopped.regions);
            return false;
        }
        const Bytes repeated = invoke_movie(cases[i], repeats, false);
        const Outcome repeated_base = play(repeated, Modes[0], 0);
        const Outcome repeated_fast = play(repeated, Modes[2], 0);
        if (repeated_base.status != FVM_OK || repeated_base.lines.size() != 3 ||
            repeated_base.lines[1] != states[i] || repeated_base.lines.back() != repeated_answers[i] ||
            !general_same_outcome(repeated_base, repeated_fast) ||
            (require && (repeated_fast.regions <= fast.regions || repeated_fast.regions > 6 * repeats)))
        {
            std::fprintf(stderr, "forward loop entry %lu: native regions %lu for %lu rounds\n",
                static_cast<unsigned long>(i), repeated_fast.regions, repeats);
            return false;
        }
        const unsigned long checkpoint = poll.work ? poll.work : FVM_AVM2_REGISTER_POLL_WORK;
        const unsigned long cutoffs[] = {31, checkpoint - 1, checkpoint, checkpoint + 1, checkpoint + 23, base.work - 1};
        for (size_t c = 0; c < sizeof(cutoffs) / sizeof(*cutoffs); ++c)
        {
            const Outcome ref = play(swf, Modes[0], cutoffs[c]);
            for (size_t mode = 1; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
            {
                const Outcome out = play(swf, Modes[mode], cutoffs[c]);
                if (!general_same_outcome(ref, out))
                {
                    std::fprintf(stderr, "forward resume %lu mode %lu limit %lu work %lu/%lu\n",
                        static_cast<unsigned long>(i), static_cast<unsigned long>(mode), cutoffs[c], out.work, ref.work);
                    return false;
                }
            }
        }
    }
    return true;
}
