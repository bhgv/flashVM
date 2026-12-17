/* Copyright (c) 2026 bhgv
 * EN: Check ABC overrides against authored and native Player 9 event traits.
 * RU: Сверять переопределения ABC с авторскими и нативными членами событий Player 9.
 */


#define FIR_ABC_EVENT_FORMALS 5U /* Largest native event method signature. / Наибольшая сигнатура метода. */


/* EN: Describe a public native instance binding with an exact signature.
 * RU: Описать открытый нативный член экземпляра с точной сигнатурой. */
typedef struct
{
    const char *name; /* Unqualified public name. / Открытое короткое имя. */
    FirAbcAccessor accessor; /* Method or property side. / Метод или сторона свойства. */
    FirAbcType result; /* Declared return type. / Возвращаемый тип. */
    unsigned parameters; /* Fixed formals. / Фиксированные параметры. */
    unsigned optional; /* Trailing defaults. / Последние параметры с умолчаниями. */
    int rest; /* Accepts rest arguments. / Принимает rest. */
    FirAbcType arguments[FIR_ABC_EVENT_FORMALS]; /* Exact formal types. / Точные типы параметров. */
} FirAbcEventSignature;

static const FirAbcEventSignature event_signatures[] = {
    {"type", FIR_ABC_ACCESSOR_GET, {T_STRING, ""}, 0, 0, 0, {{T_VOID, ""}}},
    {"bubbles", FIR_ABC_ACCESSOR_GET, {T_BOOL, ""}, 0, 0, 0, {{T_VOID, ""}}},
    {"cancelable", FIR_ABC_ACCESSOR_GET, {T_BOOL, ""}, 0, 0, 0, {{T_VOID, ""}}},
    {"target", FIR_ABC_ACCESSOR_GET, {T_ABC_CLASS, "Object"}, 0, 0, 0, {{T_VOID, ""}}},
    {"currentTarget", FIR_ABC_ACCESSOR_GET, {T_ABC_CLASS, "Object"}, 0, 0, 0, {{T_VOID, ""}}},
    {"eventPhase", FIR_ABC_ACCESSOR_GET, {T_ABC_UINT, ""}, 0, 0, 0, {{T_VOID, ""}}},
    {"clone", FIR_ABC_ACCESSOR_NONE, {T_ABC_CLASS, "flash.events.Event"}, 0, 0, 0, {{T_VOID, ""}}},
    {"toString", FIR_ABC_ACCESSOR_NONE, {T_STRING, ""}, 0, 0, 0, {{T_VOID, ""}}},
    {"formatToString", FIR_ABC_ACCESSOR_NONE, {T_STRING, ""}, 1, 0, 1, {{T_STRING, ""}}},
    {"preventDefault", FIR_ABC_ACCESSOR_NONE, {T_VOID, ""}, 0, 0, 0, {{T_VOID, ""}}},
    {"isDefaultPrevented", FIR_ABC_ACCESSOR_NONE, {T_BOOL, ""}, 0, 0, 0, {{T_VOID, ""}}},
    {"stopPropagation", FIR_ABC_ACCESSOR_NONE, {T_VOID, ""}, 0, 0, 0, {{T_VOID, ""}}},
    {"stopImmediatePropagation", FIR_ABC_ACCESSOR_NONE, {T_VOID, ""}, 0, 0, 0, {{T_VOID, ""}}},
    {"dispatchEvent", FIR_ABC_ACCESSOR_NONE, {T_BOOL, ""}, 1, 0, 0, {{T_ABC_CLASS, "flash.events.Event"}}},
    {"hasEventListener", FIR_ABC_ACCESSOR_NONE, {T_BOOL, ""}, 1, 0, 0, {{T_STRING, ""}}},
    {"willTrigger", FIR_ABC_ACCESSOR_NONE, {T_BOOL, ""}, 1, 0, 0, {{T_STRING, ""}}},
    {"addEventListener", FIR_ABC_ACCESSOR_NONE, {T_VOID, ""}, 5, 3, 0,
        {{T_STRING, ""}, {T_ABC_CLASS, "Function"}, {T_BOOL, ""}, {T_I32, ""}, {T_BOOL, ""}}},
    {"removeEventListener", FIR_ABC_ACCESSOR_NONE, {T_VOID, ""}, 3, 1, 0,
        {{T_STRING, ""}, {T_ABC_CLASS, "Function"}, {T_BOOL, ""}}}
}; /* Declared public methods and accessors of the native event bases. */


/* EN: Check the borrowed override of the native bound member, including
 * argument types and the accessor side. A slot cannot replace a method or getter.
 * RU: Сверить типы параметров и вид аксессора нативного члена. Поле не может
 * подменить метод или getter. */
static int event_override(const FirAbcClassMember *member, const FirAbcMember *native, FirAbcDisplayBase base)
{
    if (!member->override_member || !member->body)
    {
        return 0;
    }
    if (native->flags & FIR_ABC_EVENT_PAYLOAD)
    {
        const FirAbcEventMember *event = fir_abc_event_member(native->name);
        const FirAbcDisplayBase owner = fir_abc_event_declaring(event, base);
        if (!owner || (event->slots & (1UL << (owner - FIR_ABC_EVENT))) ||
            member->defaults.count || fir_abc_member_variadic(member))
        {
            return 0;
        }
        if (native->flags & FIR_ABC_INVOKE)
        {
            return member->accessor == FIR_ABC_ACCESSOR_NONE && !member->parameters && member->type.kind == T_VOID;
        }
        const int setter = member->accessor == FIR_ABC_ACCESSOR_SET;
        const FirAbcType *property = setter ? member->parameter_types : &member->type;
        return (setter ? (native->flags & FIR_ABC_WRITE) && member->type.kind == T_VOID :
                    member->accessor == FIR_ABC_ACCESSOR_GET) && member->parameters == (unsigned)setter &&
                property->kind == event->type &&
                (property->kind != T_ABC_CLASS || !strcmp(property->name, event->name));
    }
    for (size_t i = 0; i < sizeof(event_signatures) / sizeof(*event_signatures); ++i)
    {
        const FirAbcEventSignature *signature = &event_signatures[i];
        if (signature->accessor == member->accessor && !strcmp(signature->name, member->name))
        {
            return member->parameters == signature->parameters && member->defaults.count == signature->optional &&
                fir_abc_member_variadic(member) == signature->rest && fir_abc_same_type(&member->type, &signature->result) &&
                fir_abc_same_formals(member->parameter_types, signature->arguments, signature->parameters);
        }
    }
    return 0;
}


/* EN: Check overrides against authored declarations and the resolved native base.
 * RU: Проверить переопределения по авторским объявлениям и разрешённой нативной базе. */
static int overrides(const FirAbcClassSource *source, FirAbcDisplayBase base, FirSourceDiagnostic *diagnostic,
    char *error, size_t capacity)
{
    for (size_t i = 0; i < source->count; ++i)
    {
        const FirAbcClassMember *member = &source->members[i];
        if (member->static_member)
        {
            continue;
        }
        const int write = member->accessor == FIR_ABC_ACCESSOR_SET;
        const FirAbcClassMember *parent = fir_abc_inherited_member(source, member->name, write, &member->visibility, NULL);
        const FirAbcClassMember *other = fir_abc_inherited_member(source, member->name, !write, &member->visibility, NULL);
        const FirAbcMember *native = !parent && fir_abc_event_base(base) &&
            member->visibility == FIR_ABC_VISIBLE ? fir_abc_source_member(member->name, base) : NULL;
        const int native_member = fir_abc_allows(native, base, FIR_ABC_READ | FIR_ABC_WRITE | FIR_ABC_INVOKE);
        const int accessors_match = parent == other ||
            fir_abc_accessor_pair(member->accessor, member->visibility, other);
        const int authored_match = member->override_member ?
            fir_abc_member_callable(parent) && !parent->final_member && member->body &&
                fir_abc_member_variadic(parent) == fir_abc_member_variadic(member) &&
                fir_abc_same_type(&member->type, &parent->type) && member->parameters == parent->parameters &&
                member->defaults.count >= parent->defaults.count && member->accessor == parent->accessor &&
                fir_abc_same_formals(member->parameter_types, parent->parameter_types, member->parameters) : parent == NULL;
        if (!(native_member ? accessors_match && event_override(member, native, base) : authored_match && accessors_match))
        {
            diagnostic->kind = FIR_DIAG_SEMANTIC;
            diagnostic->has_location = member->line != 0;
            diagnostic->line = member->line;
            if (error && capacity)
            {
                snprintf(error, capacity, "%s: %s", member->override_member ?
                    "invalid AS3 override" : "AS3 base member requires a matching override", member->name);
            }
            return 0;
        }
    }
    return 1;
}
