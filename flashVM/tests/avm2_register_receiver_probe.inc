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
    ReceiverMixedChain, /* Arithmetic before a second getter and in a dynamic argument. */
    ReceiverMixedGuardBefore, /* Guard fails before the second getter. */
    ReceiverMixedGuardAfter, /* Guard fails after the second getter. */
    ReceiverMixedThrow, /* Second getter raises after numeric local stores. */
    ReceiverMixedObserve, /* Second getter enables observation before the last numeric interval. */
    ReceiverMixedInput, /* A rooted numeric chain spans an inactive GC poll during input. */
    ReceiverMixedInputObserve, /* The second getter enables an observable poll during input. */
    ReceiverMixedInputEnd, /* The first getter ends input deferral before the next poll. */
    ReceiverCount      /* Number of scenarios. */
};


/* EN: Select fixtures with an arithmetic interval between the getters.
 * RU: Выбрать сценарии с арифметическим участком между геттерами. */
bool receiver_mixed(ReceiverCase scenario)
{
    return scenario >= ReceiverMixedChain && scenario <= ReceiverMixedInputEnd;
}


/* EN: Select fixtures starting inside a turn with deferred input GC.
 * RU: Выбрать сценарии, начинающиеся при отложенной сборке во время ввода. */
bool receiver_input_chain(ReceiverCase scenario)
{
    return scenario >= ReceiverMixedInput && scenario <= ReceiverMixedInputEnd;
}


/* EN: Identify fixtures whose result depends on two property reads.
 * RU: Выделить сценарии, результат которых зависит от двух чтений свойств. */
bool receiver_chain(ReceiverCase scenario)
{
    return scenario >= ReceiverChain && scenario <= ReceiverMixedInputEnd;
}


/* EN: Identify calls preceded by repeated assignment to a numeric local.
 * RU: Выделить вызовы после повторных записей в числовую локальную переменную. */
bool receiver_temporaries(ReceiverCase scenario)
{
    return scenario == ReceiverTemporaries || scenario == ReceiverTemporariesGuard;
}


/* EN: Identify cases that must invoke the fixture valueOf.
 * RU: Выделить случаи, которые должны вызвать valueOf тестового объекта. */
bool receiver_conversion(ReceiverCase scenario)
{
    return scenario == ReceiverExpressionGuard || scenario == ReceiverTemporariesGuard ||
        scenario == ReceiverMixedGuardBefore || scenario == ReceiverMixedGuardAfter;
}


/* EN: Identify the original single-source numeric argument cases.
 * RU: Выделить исходные числовые аргументы с одним источником. */
bool receiver_numeric(ReceiverCase scenario)
{
    return scenario >= ReceiverExpression && scenario <= ReceiverTemporariesGuard;
}


/* EN: Identify cases whose first getter supplies an argument.
 * RU: Выделить случаи, где первый геттер поставляет аргумент. */
bool receiver_argument(ReceiverCase scenario)
{
    return (scenario >= ReceiverArgument && scenario <= ReceiverExpressionThrow);
}


/* EN: Identify cases where the terminal consumer must throw.
 * RU: Выделить случаи с исключением из последнего вызова. */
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
    FVM_Object *other;              /* Rooted by both objects' alternate property for loop coverage. */
};


/* EN: Check the original operands and return or throw 42.
 * RU: Проверить исходные операнды и вернуть либо выбросить 42. */
FVM_Result receiver_finish(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv,
                           FVM_Value *out, void *data)
{
    ReceiverProbe &probe = *static_cast<ReceiverProbe *>(data);
    ++probe.calls;
    if (receiver_argument(probe.scenario) || probe.scenario == ReceiverExpressionDirect || receiver_mixed(probe.scenario))
    {
        probe.regions_between = context->execution_mode.abc_register_regions - probe.regions_before;
    }
    const bool mixed = receiver_numeric(probe.scenario) || receiver_chain(probe.scenario);
    const FVM_Object *expected = probe.other && probe.calls % 2 ? probe.other : probe.target;
    if (self != expected || argc != (mixed ? 2U : probe.transient ? 0U : 1U))
    {
        return FVM_ERROR;
    }
    if ((probe.scenario == ReceiverExpressionObserved || probe.scenario == ReceiverChainObserveFirst ||
            probe.scenario == ReceiverChainObserveSecond || probe.scenario == ReceiverMixedObserve ||
            probe.scenario == ReceiverMixedInputObserve) && context->execution_mode.breakpoint_probe != idle_probe)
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
FVM_Result receiver_produce(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *,
                            FVM_Value *out, void *data)
{
    ReceiverProbe &probe = *static_cast<ReceiverProbe *>(data);
    const FVM_Object *expected = probe.calls % 2 ? probe.target : probe.other;
    if (argc || (probe.other && self != expected))
    {
        return FVM_ERROR;
    }
    ++probe.reads;
    if (!receiver_mixed(probe.scenario) || probe.reads % 2)
    {
        probe.regions_before = context->execution_mode.abc_register_regions;
    }
    if (receiver_mixed(probe.scenario))
    {
        const bool first = (probe.reads % 2) != 0;
        if ((first && probe.scenario == ReceiverMixedGuardBefore) ||
            (!first && probe.scenario == ReceiverMixedGuardAfter))
        {
            fvm_value_undefined(out);
            out->type = FVM_VALUE_OBJECT;
            out->object = probe.target;
            return FVM_OK;
        }
        if (!first && probe.scenario == ReceiverMixedThrow)
        {
            fvm_value_number(out, 42);
            return fvm_exception_raise(context, out);
        }
        if (!first && (probe.scenario == ReceiverMixedObserve || probe.scenario == ReceiverMixedInputObserve))
        {
            fvm_debug_set_checkpoint_probe(context, idle_probe, 0);
        }
        if (first && probe.scenario == ReceiverMixedInputEnd)
        {
            fvm_gc_background_set_input(context, 0);
        }
        fvm_value_number(out, first ? (probe.scenario == ReceiverMixedGuardAfter ? 10.5 : 20.0) : 1.0);
        return FVM_OK;
    }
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


/* [GC:] EN: Link two rooted live objects with reciprocal alternate properties.
 * Their methods use the same test data, which outlives both objects.
 * RU: Связать два удерживаемых объекта взаимными свойствами alternate.
 * Их методы используют общие данные теста, живущие дольше объектов. */
FVM_Result receiver_setup_alternate(FVM_Context *context, ReceiverProbe &probe, const FVM_Value &fixture)
{
    FVM_Result ready = fvm_object_create(context, &probe.other);
    if (ready != FVM_OK)
    {
        return ready;
    }
    FVM_ObjectRootScope root(context, probe.other);
    probe.other->resource_kind = FVM_RESOURCE_OBJECT;
    FVM_Value other = fixture;
    other.object = probe.other;
    ready = fvm_object_set(context, fixture.object, "alternate", &other);
    if (ready == FVM_OK)
    {
        ready = fvm_object_set(context, other.object, "alternate", &fixture);
    }
    if (ready == FVM_OK)
    {
        FVM_Object *function;
        FVM_NativeLease lease;
        ready = fvm_native_lease_create(context, receiver_finish, &probe, 0, &function, &lease);
        if (ready == FVM_OK)
        {
            FVM_ObjectRootScope function_root(context, function);
            FVM_Value callback = fixture;
            callback.object = function;
            ready = fvm_object_set(context, other.object, "recv", &callback);
        }
    }
    if (ready == FVM_OK)
    {
        ready = fvm_object_define_accessor_rooted(context, other.object, "computed", receiver_produce, 0, &probe, 0);
    }
    return ready;
}


/* [GC:] EN: Install the test object and its callbacks. Host data outlives playback.
 * RU: Установить объект и обработчики. Данные хоста живут до конца воспроизведения. */
FVM_Result receiver_setup(FVM_Context *context, void *data)
{
    ReceiverProbe &probe = *static_cast<ReceiverProbe *>(data);
    if (probe.scenario == ReceiverInputPrologue || receiver_input_chain(probe.scenario))
    {
        fvm_gc_background_set_input(context, 1);
    }
    if (probe.scenario == ReceiverInputPrologue)
    {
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
    if (ready == FVM_OK && probe.scenario == ReceiverMixedChain)
    {
        ready = receiver_setup_alternate(context, probe, fixture);
    }
    return ready;
}
