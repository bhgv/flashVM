/* Copyright (c) 2027 bhgv
 * EN: Check stack-free x64 receiver composition and local transfers at every work limit.
 * RU: Проверить вычисление получателей и локальные пересылки x64 на каждой границе работы.
 */


/* EN: Select the original receiver path and its observable effects.
 * RU: Выбрать исходный путь получателя и его наблюдаемые эффекты. */
enum ReceiverCase
{
    ReceiverGetter,    /* Native getter returns a receiver for a named method. */
    ReceiverSaved,     /* Runtime method key, with the returned receiver also passed as an argument. */
    ReceiverKey,       /* Runtime property key supplies a receiver for a named method. */
    ReceiverPrimitive, /* Getter returns a String and continues with AS3 coercion. */
    ReceiverThrow,     /* The consuming method raises an exception. */
    ReceiverPrefix,    /* Ordinary call after ordered copies to temporary locals. */
    ReceiverResume,    /* The getter enables observation before the consuming call. */
    ReceiverField,     /* A second getter uses a temporary receiver. */
    ReceiverReturn,    /* A Number result returns directly from the final call. */
    ReceiverReturnFallback, /* A String result resumes at the Number conversion. */
    ReceiverBooleanReturn, /* A Boolean conversion shares the terminal return. */
    ReceiverBooleanFallback, /* A numeric result needs the ordinary Boolean conversion. */
    ReceiverReturnComputed, /* A getter and its consumer share the Number return. */
    ReceiverStaticReturn, /* An ordinary static call returns to the outer frame. */
    ReceiverInputPrologue, /* Entry receiver goes straight into its scope during input. */
    ReceiverArgument, /* Computed argument survives a local copy and overwrite. */
    ReceiverArgumentObserved, /* A getter enables observation before the argument moves. */
    ReceiverArgumentThrow, /* The consumer throws after using a computed argument. */
    ReceiverExpression, /* Runtime key, Boolean argument and arithmetic on the saved getter result. */
    ReceiverExpressionGuard, /* valueOf runs once after a failed numeric guard. */
    ReceiverExpressionObserved, /* Observation begins after the getter and before copies. */
    ReceiverExpressionThrow, /* The consumer raises after the numeric leaf. */
    ReceiverExpressionDirect, /* The computed receiver itself has no temporary slot. */
    ReceiverExpressionLocal, /* Numeric arguments with an ordinary local receiver. */
    ReceiverTemporaries, /* Arithmetic and an overwritten slot precede the consumer loads. */
    ReceiverTemporariesGuard, /* A user conversion resumes before any numeric assignments. */
    ReceiverChain, /* Two getters and the dynamic call share one entry. */
    ReceiverChainObserveFirst, /* The first getter installs a checkpoint observer. */
    ReceiverChainObserveSecond, /* The second getter installs a checkpoint observer. */
    ReceiverChainThrowSecond, /* The original handler catches an exception from the second getter. */
    ReceiverCount      /* Number of scenarios. */
};


bool receiver_chain(ReceiverCase scenario)
{
    return scenario >= ReceiverChain && scenario <= ReceiverChainThrowSecond;
}


bool receiver_temporaries(ReceiverCase scenario)
{
    return scenario == ReceiverTemporaries || scenario == ReceiverTemporariesGuard;
}


bool receiver_conversion(ReceiverCase scenario)
{
    return scenario == ReceiverExpressionGuard || scenario == ReceiverTemporariesGuard;
}


bool receiver_numeric(ReceiverCase scenario)
{
    return scenario >= ReceiverExpression && scenario <= ReceiverTemporariesGuard;
}


bool receiver_argument(ReceiverCase scenario)
{
    return (scenario >= ReceiverArgument && scenario <= ReceiverExpressionThrow);
}


bool receiver_throws(ReceiverCase scenario)
{
    return scenario == ReceiverThrow || scenario == ReceiverArgumentThrow || scenario == ReceiverExpressionThrow;
}


/* EN: Track host effects and receiver identity, including transient receivers.
 * RU: Считать эффекты хоста и сверять идентичность, в том числе временного получателя. */
struct ReceiverProbe
{
    ReceiverCase scenario;  /* Original operand arrangement. */
    FVM_Object *target;     /* Last produced identity. GC roots live in the guest frame or fixture. */
    unsigned long reads;    /* Successful getter or factory entries. */
    unsigned long calls;    /* Consumer entries. */
    bool transient;        /* Produce a receiver without a persistent root. */
    unsigned long regions_before;  /* Register count when the getter begins. */
    unsigned long regions_between; /* Register count added by the time the consumer begins. */
};


/* EN: Check the original operands and return or throw 42.
 * RU: Проверить исходные операнды и вернуть либо выбросить 42. */
FVM_Result receiver_finish(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv,
                           FVM_Value *out, void *data)
{
    ReceiverProbe &probe = *static_cast<ReceiverProbe *>(data);
    ++probe.calls;
    if (receiver_argument(probe.scenario) || probe.scenario == ReceiverExpressionDirect)
    {
        probe.regions_between = context->execution_mode.abc_register_regions - probe.regions_before;
    }
    const bool mixed = receiver_numeric(probe.scenario) || receiver_chain(probe.scenario);
    if (self != probe.target || argc != (mixed ? 2U : probe.transient ? 0U : 1U))
    {
        return FVM_ERROR;
    }
    if ((probe.scenario == ReceiverExpressionObserved || probe.scenario == ReceiverChainObserveFirst ||
            probe.scenario == ReceiverChainObserveSecond) && context->execution_mode.breakpoint_probe != idle_probe)
    {
        return FVM_ERROR;
    }
    const FVM_Value *number = mixed ? argv + 1 : argv;
    if ((mixed && (argv[0].type != FVM_VALUE_BOOLEAN || !argv[0].boolean)) ||
        (argc && (probe.scenario == ReceiverSaved ?
        number->type != FVM_VALUE_OBJECT || number->object != self :
        number->type != FVM_VALUE_NUMBER || number->number != 41)))
    {
        return FVM_ERROR;
    }
    if (probe.transient)
    {
        FVM_Value marker;
        if (fvm_object_get(context, self, "marker", &marker) != FVM_OK ||
            marker.type != FVM_VALUE_NUMBER || marker.number != 9)
        {
            return FVM_ERROR;
        }
    }
    if (probe.scenario == ReceiverBooleanReturn)
    {
        fvm_value_boolean(out, 1);
    }
    else if (probe.scenario == ReceiverReturnFallback)
    {
        fvm_value_string(out, "42");
    }
    else
    {
        fvm_value_number(out, 42);
    }
    return receiver_throws(probe.scenario) ? fvm_exception_raise(context, out) : FVM_OK;
}


/* [GC:] EN: Return a fixture receiver or create one that has no persistent root.
 * RU: Вернуть получателя теста либо создать нового без постоянного корня. */
FVM_Result receiver_produce(FVM_Context *context, FVM_Object *, unsigned int argc, const FVM_Value *,
                            FVM_Value *out, void *data)
{
    ReceiverProbe &probe = *static_cast<ReceiverProbe *>(data);
    if (argc)
    {
        return FVM_ERROR;
    }
    ++probe.reads;
    probe.regions_before = context->execution_mode.abc_register_regions;
    if (receiver_chain(probe.scenario))
    {
        const bool first = (probe.reads % 2) != 0;
        if ((first && probe.scenario == ReceiverChainObserveFirst) ||
            (!first && probe.scenario == ReceiverChainObserveSecond))
        {
            fvm_debug_set_checkpoint_probe(context, idle_probe, 0);
        }
        if (first)
        {
            fvm_value_boolean(out, 1);
        }
        else
        {
            fvm_value_number(out, probe.scenario == ReceiverChainThrowSecond ? 42 : 41);
            if (probe.scenario == ReceiverChainThrowSecond)
            {
                return fvm_exception_raise(context, out);
            }
        }
        return FVM_OK;
    }
    if (probe.scenario == ReceiverPrimitive)
    {
        return fvm_value_string(out, "X");
    }
    if (receiver_argument(probe.scenario) || receiver_temporaries(probe.scenario))
    {
        if (probe.scenario == ReceiverArgumentObserved || probe.scenario == ReceiverExpressionObserved)
        {
            fvm_debug_set_checkpoint_probe(context, idle_probe, 0);
        }
        if (receiver_conversion(probe.scenario))
        {
            fvm_value_undefined(out);
            out->type = FVM_VALUE_OBJECT;
            out->object = probe.target;
            return FVM_OK;
        }
        fvm_value_number(out, receiver_numeric(probe.scenario) ? 20 : 41);
        return FVM_OK;
    }
    if (probe.transient)
    {
        FVM_Value marker;
        fvm_value_number(&marker, 9);
        FVM_Result ready = fvm_object_create(context, &probe.target);
        if (ready != FVM_OK)
        {
            return ready;
        }
        FVM_ObjectRootScope root(context, probe.target);
        probe.target->resource_kind = FVM_RESOURCE_OBJECT;
        ready = fvm_object_set(context, probe.target, "marker", &marker);
        if (ready == FVM_OK)
        {
            ready = fvm_object_define_accessor_rooted(context, probe.target, "recv", receiver_finish, 0, data, 0);
        }
        if (ready != FVM_OK)
        {
            return ready;
        }
    }
    if (probe.scenario == ReceiverResume)
    {
        fvm_debug_set_checkpoint_probe(context, idle_probe, 0);
    }
    fvm_value_undefined(out);
    out->type = FVM_VALUE_OBJECT;
    out->object = probe.target;
    return FVM_OK;
}


/* [GC:] EN: Install the test object and its callbacks. Host data outlives playback.
 * RU: Установить объект и обработчики. Данные хоста живут до конца воспроизведения. */
FVM_Result receiver_setup(FVM_Context *context, void *data)
{
    ReceiverProbe &probe = *static_cast<ReceiverProbe *>(data);
    if (probe.scenario == ReceiverInputPrologue)
    {
        fvm_gc_background_set_input(context, 1);
        const FVM_Result configured = fvm_crash_configure(context, FVM_CRASH_BACKTRACE, 0, 0, 0);
        if (configured != FVM_OK)
        {
            return configured;
        }
    }
    FVM_Result ready = fvm_object_create(context, &probe.target);
    if (ready != FVM_OK)
    {
        return ready;
    }
    FVM_Value fixture;
    probe.target->resource_kind = FVM_RESOURCE_OBJECT;
    fvm_value_undefined(&fixture);
    fixture.type = FVM_VALUE_OBJECT;
    fixture.object = probe.target;
    ready = fvm_set_global(context, "styxTerminal", &fixture);
    if (ready == FVM_OK)
    {
        ready = fvm_object_define_method_rooted(context, fixture.object, "recv", receiver_finish, data, 0);
    }
    if (ready == FVM_OK)
    {
        ready = fvm_object_define_method_rooted(context, fixture.object, "previewPaneDrag", receiver_produce, data, 0);
    }
    if (ready == FVM_OK)
    {
        ready = fvm_object_define_accessor_rooted(context, fixture.object, "computed", receiver_produce, 0, data, 0);
    }
    return ready;
}


/* EN: Build one real ABC method. Larger rounds repeat the same already compiled region.
 * RU: Собрать один настоящий метод ABC. При больших rounds повторять готовый участок. */
Bytes receiver_movie(ReceiverCase scenario, unsigned long rounds)
{
    const unsigned char version[] = {16, 0, 46, 0, 0, 0, 0};
    Bytes abc(version, version + sizeof(version));
    const char *names[] = {"trace", "StyxTerminal", "computed", "previewPaneDrag", "recv", "charCodeAt", "start", "flashvm",
        "Number", "valueOf", "converted"};
    const unsigned int names_count = sizeof(names) / sizeof(*names);
    u30(abc, names_count + 1);
    for (unsigned int i = 0; i < names_count; ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char spaces[] = {3, 0x16, 0, 0x16, 8, 2, 1, 1};
    append(abc, spaces);
    u30(abc, names_count + 1);
    for (unsigned int i = 1; i < 8; ++i)
    {
        const unsigned char qname[] = {7, static_cast<unsigned char>(i == 2 ? 2 : 1), static_cast<unsigned char>(i)};
        append(abc, qname);
    }
    const unsigned char pool_tail[] = {0x1b, 1, 7, 1, 9, 7, 1, 10, 7, 1, 11};
    append(abc, pool_tail);
    if (scenario == ReceiverStaticReturn)
    {
        const unsigned char methods[] = {3, 0, 0, 0, 0, 0, 9, 0, 0, 0, 9, 0, 0, 0, 0, 1, 0, 0, 3};
        const unsigned char entry[] = {0xd0, 0x30, 0x5d, 1, 0x40, 1, 0xd0, 0x41, 0, 0x4f, 1, 1, 0x47};
        const unsigned char outer[] = {0x02, 0xd0, 0x44, 2, 0, 0x48};
        const unsigned char inner[] = {0x24, 42, 0x48};
        append(abc, methods);
        body(abc, 0, 3, 1, 0, 1, entry, sizeof(entry));
        body(abc, 1, 1, 1, 1, 1, outer, sizeof(outer));
        body(abc, 2, 1, 1, 1, 1, inner, sizeof(inner));
        return movie(abc, 0);
    }
    const bool boolean = scenario == ReceiverBooleanReturn || scenario == ReceiverBooleanFallback;
    if (boolean || scenario == ReceiverReturn || scenario == ReceiverReturnFallback || scenario == ReceiverReturnComputed)
    {
        const unsigned char methods[] = {2, 0, 0, 0, 0, 1, static_cast<unsigned char>(boolean ? 0 : 9), 0, 0, 0, 0, 0, 1, 0, 0, 2};
        const unsigned char entry[] = {0xd0, 0x30, 0x5d, 1, 0x40, 1, 0xd0, 0x60, 2, 0x41, 1, 0x4f, 1, 1, 0x47};
        const unsigned char returned[] = {0x02, 0xd1, 0x24, 41, 0x46, 5, 1, 0x48};
        const unsigned char computed[] = {0x02, 0xd1, 0x66, 3, 0x24, 41, 0x46, 5, 1, 0x48};
        append(abc, methods);
        body(abc, 0, 4, 1, 0, 1, entry, sizeof(entry));
        if (boolean)
        {
            const unsigned char body_code[] = {0x02, 0xd1, 0x24, 41, 0x46, 5, 1, 0x76, 0x48};
            body(abc, 1, 2, 2, 1, 1, body_code, sizeof(body_code));
        }
        else if (scenario == ReceiverReturnComputed)
        {
            body(abc, 1, 2, 2, 1, 1, computed, sizeof(computed));
        }
        else
        {
            body(abc, 1, 2, 2, 1, 1, returned, sizeof(returned));
        }
        return movie(abc, 0);
    }
    if (receiver_conversion(scenario))
    {
        const unsigned char methods[] = {2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 2};
        append(abc, methods);
    }
    else
    {
        const unsigned char tail[] = {1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1};
        append(abc, tail);
    }
    const unsigned char init[] = {0xd0, 0x30, 0x60, 2, 0xd5, 0x24, 0, 0xd7};
    Bytes code(init, init + sizeof(init));
    if (receiver_conversion(scenario))
    {
        const unsigned char conversion[] = {0xd1, 0x40, 1, 0x61, 10};
        append(code, conversion);
    }
    if (rounds > 1)
    {
        const unsigned char start[] = {0x5d, 1, 0x2c, 7, 0x4f, 1, 1};
        append(code, start);
    }
    const size_t head = code.size();
    size_t producer_throw = 0;
    if (scenario == ReceiverPrefix)
    {
        const unsigned char prefix[] = {0xd1, 0xd6, 0x24, 41, 0x63, 4, 0xd2, 0x62, 4, 0x46, 5, 1};
        append(code, prefix);
    }
    else if (scenario == ReceiverSaved)
    {
        const unsigned char saved[] = {0xd1, 0x46, 4, 0, 0xd6, 0xd2, 0x2c, 5, 0xd2, 0x46, 8, 1};
        append(code, saved);
    }
    else if (scenario == ReceiverField)
    {
        const unsigned char read[] = {0xd1, 0x66, 3, 0x66, 5};
        append(code, read);
    }
    else if (receiver_chain(scenario))
    {
        const unsigned char first[] = {0xd1, 0x66, 3, 0xd6, 0xd2, 0x63, 4,
            0xd1, 0x63, 2, 0x2c, 3, 0x63, 5, 0xd2, 0x62, 5};
        const unsigned char second[] = {0x66, 8, 0x63, 5, 0xd1, 0x2c, 5, 0x62, 4, 0x62, 5, 0x46, 8, 2};
        append(code, first);
        if (scenario == ReceiverChainThrowSecond)
        {
            producer_throw = code.size();
        }
        append(code, second);
    }
    else if (receiver_temporaries(scenario))
    {
        const unsigned char temporaries[] = {0xd1, 0x66, 3, 0xd6, 0xd2, 0x24, 2, 0xa2, 0x63, 4,
            0x62, 4, 0x24, 1, 0xa0, 0x63, 4, 0xd1, 0x2c, 5, 0x26, 0x62, 4, 0x46, 8, 2};
        append(code, temporaries);
    }
    else if (receiver_numeric(scenario))
    {
        if (receiver_argument(scenario))
        {
            const unsigned char temporary[] = {0xd1, 0x66, 3, 0xd6,
                0xd2, 0x63, 4, 0x24, 0, 0xd6};
            append(code, temporary);
        }
        code.push_back(0xd1);
        if (scenario == ReceiverExpressionDirect)
        {
            const unsigned char get[] = {0x66, 3};
            append(code, get);
        }
        const unsigned char operands[] = {0x2c, 5, 0x26};
        append(code, operands);
        if (receiver_argument(scenario))
        {
            const unsigned char local[] = {0x62, 4};
            append(code, local);
        }
        else
        {
            const unsigned char literal[] = {0x24, 20};
            append(code, literal);
        }
        const unsigned char numeric[] = {0x24, 2, 0xa2, 0x24, 1, 0xa0, 0x46, 8, 2};
        append(code, numeric);
    }
    else if (receiver_argument(scenario))
    {
        const unsigned char argument[] = {0xd1, 0x2c, 3, 0x66, 8, 0xd6,
            0xd2, 0x63, 4, 0x24, 0, 0xd6, 0xd1, 0x62, 4, 0x46, 5, 1};
        append(code, argument);
    }
    else
    {
        code.push_back(0xd1);
        if (scenario == ReceiverKey)
        {
            const unsigned char key[] = {0x2c, 3};
            append(code, key);
        }
        const bool primitive = scenario == ReceiverPrimitive;
        const unsigned char access[] = {0x66, static_cast<unsigned char>(scenario == ReceiverKey ? 8 : 3),
            0x24, static_cast<unsigned char>(primitive ? 0 : 41),
            0x46, static_cast<unsigned char>(primitive ? 6 : 5), 1};
        append(code, access);
    }
    const size_t consumer = code.size() - 3;
    const unsigned char save[] = {0x63, 5};
    append(code, save);
    if (rounds > 1)
    {
        const unsigned char count[] = {0xc2, 3, 0xd3};
        append(code, count);
        repeat(code, head, rounds);
    }
    const unsigned char result[] = {0x5d, 1, 0x62, 5, 0x4f, 1, 1, 0x47};
    append(code, result);
    const size_t handler = code.size();
    if (receiver_throws(scenario) || producer_throw)
    {
        const unsigned char caught[] = {0x63, 5, 0xd0, 0x30, 0x5d, 1, 0x62, 5, 0x4f, 1, 1, 0x47};
        append(code, caught);
    }
    body(abc, 0, receiver_numeric(scenario) || receiver_chain(scenario) ? 5 : 3, 6, 0, 1, &code[0], code.size());
    if (receiver_conversion(scenario))
    {
        const unsigned char value_of[] = {0x5d, 1, 0x2c, 11, 0x4f, 1, 1, 0x24, 20, 0x48};
        body(abc, 1, 2, 1, 1, 1, value_of, sizeof(value_of));
    }
    if (receiver_throws(scenario) || producer_throw)
    {
        abc.resize(abc.size() - 2);
        u30(abc, 1);
        u30(abc, producer_throw ? producer_throw : consumer);
        u30(abc, producer_throw ? producer_throw + 2 : consumer + 3);
        u30(abc, handler);
        u30(abc, 0);
        u30(abc, 0);
        u30(abc, 0);
    }
    return movie(abc, 0);
}


/* EN: Compare effects, result and charged work at every interruption point.
 * RU: Сверить эффекты, результат и списанную работу на каждой границе прерывания. */
bool verify_receivers(bool require)
{
    for (int id = 0; id < ReceiverCount; ++id)
    {
        const ReceiverCase scenario = static_cast<ReceiverCase>(id);
        const bool transient = scenario == ReceiverField;
        const Bytes swf = receiver_movie(scenario, 1);
        ReceiverProbe effect = {scenario, 0, 0, 0, transient, 0, 0};
        const Outcome complete = play(swf, Modes[0], 0, receiver_setup, &effect);
        const bool primitive = scenario == ReceiverPrimitive;
        const bool boolean = scenario == ReceiverBooleanReturn || scenario == ReceiverBooleanFallback;
        const bool direct = !primitive && scenario != ReceiverResume && scenario != ReceiverReturnFallback &&
            scenario != ReceiverBooleanFallback;
        const bool has_call = !primitive && scenario != ReceiverStaticReturn && scenario != ReceiverChainThrowSecond;
        const bool has_getter = scenario != ReceiverPrefix && scenario != ReceiverReturn &&
            scenario != ReceiverReturnFallback && scenario != ReceiverStaticReturn &&
            scenario != ReceiverExpressionLocal && !boolean;
        const bool observed_call = scenario == ReceiverArgumentObserved || scenario == ReceiverExpressionObserved ||
            scenario == ReceiverChainObserveFirst || scenario == ReceiverChainObserveSecond;
        const bool fallback = receiver_conversion(scenario) || scenario == ReceiverChainThrowSecond;
        const bool check_entry = !fallback && scenario != ReceiverExpressionObserved &&
            (receiver_argument(scenario) || scenario == ReceiverExpressionDirect);
        std::vector<std::string> expected;
        if (receiver_conversion(scenario))
        {
            expected.push_back("converted");
        }
        expected.push_back(primitive ? "88" : boolean ? "true" : "42");
        if (complete.status != FVM_OK || complete.lines != expected ||
            effect.reads != (receiver_chain(scenario) ? 2UL : has_getter ? 1UL : 0UL) ||
            effect.calls != (has_call ? 1UL : 0UL))
        {
            std::fprintf(stderr, "receiver fixture %d status %d error %.0f work %lu reads %lu calls %lu\n",
                id, complete.status, complete.error, complete.work, effect.reads, effect.calls);
            return false;
        }
        for (unsigned long limit = 0; limit <= complete.work; ++limit)
        {
            ReceiverProbe reference = {scenario, 0, 0, 0, transient, 0, 0};
            const Outcome ref = play(swf, Modes[0], limit, receiver_setup, &reference);
            for (size_t mode = 1; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
            {
                ReceiverProbe observed = {scenario, 0, 0, 0, transient, 0, 0};
                const Outcome out = play(swf, Modes[mode], limit, receiver_setup, &observed);
                if (out.status != ref.status || out.work != ref.work || out.lines != ref.lines ||
                    reference.reads != observed.reads || reference.calls != observed.calls ||
                    (require && !limit && mode == 2 && ((!observed_call && !fallback && direct != (out.regions != 0)) ||
                        (check_entry && observed.regions_between != (observed_call ? 0UL : 1UL)) ||
                        (scenario == ReceiverInputPrologue && out.regions < 2))))
                {
                    std::fprintf(stderr, "receiver %d limit %lu mode %lu status %d/%d work %lu/%lu regions %lu between %lu\n",
                        id, limit, static_cast<unsigned long>(mode), out.status, ref.status, out.work, ref.work,
                        out.regions, observed.regions_between);
                    return false;
                }
            }
        }
    }
    return true;
}


bool benchmark_receiver_argument(ReceiverCase scenario = ReceiverArgument)
{
    const unsigned long rounds = 8192;
    const Bytes swf = receiver_movie(scenario, rounds);
    const char *names[] = {"interpreter", "legacy", "register"};
    unsigned long work = 0;
    for (size_t mode = 0; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
    {
        ReceiverProbe effect = {scenario, 0, 0, 0, false, 0, 0};
        const Outcome out = play(swf, Modes[mode], 0, receiver_setup, &effect);
        if (out.status != FVM_OK || out.lines.size() != 2 || out.lines.front() != "start" || out.lines.back() != "42" ||
            effect.reads != rounds * (receiver_chain(scenario) ? 2 : 1) ||
            effect.calls != rounds || out.end <= out.start || (work && work != out.work))
        {
            return false;
        }
        work = out.work;
        std::printf("%s %s %.4f ms work=%lu regions=%lu\n",
            receiver_chain(scenario) ? "property-chain" : receiver_temporaries(scenario) ? "call-temporaries" :
                receiver_numeric(scenario) ? "numeric-arguments" : "property-argument",
            names[mode], out.end - out.start, out.work, out.regions);
    }
    return true;
}
