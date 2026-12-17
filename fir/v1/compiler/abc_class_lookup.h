/* Copyright (c) 2026 bhgv
 * EN: Resolve copied class members during source checking and trait emission.
 * RU: Разрешать скопированные члены при проверке и записи класса.
 */
#ifndef FIR_ABC_CLASS_LOOKUP_H
#define FIR_ABC_CLASS_LOOKUP_H
#include "fir_abc_class.h"
#include "fir_abc_display.h"


/* EN: Check the borrowed table's extent before reading any member.
 * RU: Сверить границы заимствованной таблицы до чтения членов. */
static inline int fir_abc_class_table(const FirAbcClassSource *source)
{
    return !source || (source->count <= source->capacity && (!source->count || source->members) &&
        source->open_count <= source->open_capacity && (!source->open_count || source->open_sets));
}


/* EN: Borrow one declared read or write side, optionally restricting visibility.
 * Return NULL when the borrowed table or member is absent.
 * RU: Заимствовать объявленный член из допустимой таблицы по короткому имени.
 * Вернуть NULL при отсутствии таблицы или члена. */
static inline const FirAbcClassMember *fir_abc_class_member(const FirAbcClassSource *source,
    const char *name, int write, int public_only, int static_member)
{
    for (size_t i = 0; source && i < source->count; ++i)
    {
        const FirAbcClassMember *member = &source->members[i];
        if (member->static_member == static_member && (!public_only || member->visibility == FIR_ABC_VISIBLE) &&
            member->accessor != (write ? FIR_ABC_ACCESSOR_GET : FIR_ABC_ACCESSOR_SET) &&
            memchr(member->name, 0, sizeof(member->name)) && !strcmp(member->name, name))
        {
            return member;
        }
    }
    return NULL;
}


/* EN: Check whether both qualified class names belong to the same package.
 * RU: Проверить принадлежность обоих полных имён классов одному пакету. */
static inline int fir_abc_same_package(const char *left, const char *right)
{
    if (!left || !right)
    {
        return 0;
    }
    const char *a = strrchr(left, '.');
    const char *b = strrchr(right, '.');
    const size_t length = a ? (size_t)(a - left) : 0;
    return length == (b ? (size_t)(b - right) : 0) && !memcmp(left, right, length);
}


/* EN: Borrow an inherited trait visible from source. When visibility is supplied,
 * check exactly that namespace kind. Optionally publish the declaring class.
 * RU: Заимствовать унаследованный член, видимый из source. При переданной видимости
 * сверить тип пространства. При необходимости вернуть владеющий класс. */
static inline const FirAbcClassMember *fir_abc_inherited_member(const FirAbcClassSource *source,
    const char *name, int write, const FirAbcVisibility *visibility, const FirAbcClassSource **declaring)
{
    const FirAbcClassSource *ancestor = source ? source->parent : NULL;
    for (unsigned depth = 0; ancestor && depth < 32U && fir_abc_class_table(ancestor); ++depth)
    {
        const FirAbcClassMember *member = fir_abc_class_member(ancestor, name, write, 0, 0);
        if (member && member->visibility != FIR_ABC_PRIVATE &&
            (member->visibility != FIR_ABC_INTERNAL || fir_abc_same_package(source->qualified_name, ancestor->qualified_name)) &&
            (!visibility || member->visibility == *visibility))
        {
            if (declaring)
            {
                *declaring = ancestor;
            }
            return member;
        }
        ancestor = ancestor->parent;
    }
    return NULL;
}


/* EN: Resolve an exact name in the local class, then its accessible ancestor chain.
 * RU: Найти точное имя в текущем классе, затем в доступных членах предков. */
static inline const FirAbcClassMember *fir_abc_exact_member(const FirAbcClassSource *source,
    const char *name, int write)
{
    const FirAbcClassMember *member = fir_abc_class_member(source, name, write, 0, 0);
    return member ? member : fir_abc_inherited_member(source, name, write, NULL, NULL);
}


/* EN: Resolve a verified operand against the inherited traits and its captured namespace set.
 * On malformed scope or multiple distinct candidates return NULL with a diagnostic.
 * RU: Разрешить операнд по унаследованным членам и сохранённому набору пространств.
 * При неверном наборе или нескольких кандидатах вернуть NULL и диагностику. */
static inline const FirAbcClassMember *fir_abc_resolve_member(const FirAbcClassSource *source,
    const char *operand, int write, const FirAbcMember *native, const char **error)
{
    unsigned index;
    const char *local = fir_abc_reference_name(operand, &index);
    if (!local || (index && (!source || index > source->open_count || !fir_abc_class_table(source))))
    {
        *error = "invalid AS3 open namespace scope";
        return NULL;
    }
    const FirAbcClassMember *member = *operand == FIR_ABC_BASE_REFERENCE ?
        fir_abc_inherited_member(source, local, write, NULL, NULL) : fir_abc_exact_member(source, local, write);
    if (!index)
    {
        return member;
    }
    if (*local == FIR_ABC_NATIVE_PREFIX)
    {
        ++local;
    }
    const FirAbcOpenSet *set = &source->open_sets[index - 1U];
    const size_t length = strlen(local);
    if (set->count > FIR_AS_ARGUMENTS - 2U || length >= FIR_TEXT - 1U)
    {
        *error = "invalid AS3 open namespace scope";
        return NULL;
    }
    char name[FIR_TEXT];
    memcpy(name, local, length);
    name[length] = FIR_ABC_MEMBER_NAMESPACE;
    for (unsigned i = 0; i < set->count; ++i)
    {
        const char *end = memchr(set->uris[i], 0, FIR_TEXT);
        if (!end || end == set->uris[i])
        {
            *error = "invalid AS3 open namespace URI";
            return NULL;
        }
        const size_t size = (size_t)(end - set->uris[i]);
        if (size >= FIR_TEXT - length - 1U)
        {
            continue; /* No qualified declaration could use this spelling. */
        }
        memcpy(name + length + 1U, set->uris[i], size + 1U);
        const FirAbcClassMember *candidate = fir_abc_exact_member(source, name, write);
        if (candidate)
        {
            if (native || (member && member != candidate))
            {
                *error = "ambiguous AS3 member in open namespaces";
                return NULL;
            }
            member = candidate;
        }
    }
    return member;
}


/* EN: Accept an absent counterpart or the complementary accessor in the indicated namespace.
 * RU: Допустить отсутствующую сторону или дополнительный аксессор в указанном пространстве имён. */
static inline int fir_abc_accessor_pair(FirAbcAccessor accessor, FirAbcVisibility visibility,
    const FirAbcClassMember *other)
{
    return !other || (accessor != FIR_ABC_ACCESSOR_NONE && other->accessor != FIR_ABC_ACCESSOR_NONE &&
        accessor != other->accessor && visibility == other->visibility);
}


/* EN: Check the arity and declared types of both accessor forms.
 * RU: Сверить число параметров и объявленные типы обеих форм аксессора. */
static inline int fir_abc_accessor_signature(const FirAbcClassMember *member)
{
    switch (member->accessor)
    {
    case FIR_ABC_ACCESSOR_NONE:
        return 1;
    case FIR_ABC_ACCESSOR_GET:
        return fir_abc_parameter_type(member->type.kind) && !member->parameters && !fir_abc_member_variadic(member);
    case FIR_ABC_ACCESSOR_SET:
        return member->type.kind == T_VOID && member->parameters == 1 &&
            fir_abc_parameter_type(member->parameter_types[0].kind) &&
            !member->defaults.count && !fir_abc_member_variadic(member);
    }
    return 0;
}

/* EN: Resolve an inherited event or display-list trait when the parser only knew the
 * authored parent. An authored implementation takes precedence, including for super.
 * RU: Разрешить нативный член события или списка сцены, если парсер знал только авторского предка.
 * Авторская реализация имеет приоритет, в том числе при вызове super. */
static inline const FirAbcMember *fir_abc_linked_member(FirAbcDisplayBase base, const FirAbcClassSource *source,
    const char *operand, int write)
{
    const FirAbcMember *native = fir_abc_member(operand);
    if (native || (!fir_abc_event_base(base) && base != FIR_ABC_SPRITE &&
                   base != FIR_ABC_MOVIECLIP && base != FIR_ABC_SIMPLEBUTTON))
    {
        return native;
    }
    const char *error = NULL;
    if (fir_abc_resolve_member(source, operand, write, NULL, &error) || error)
    {
        return NULL;
    }
    native = fir_abc_source_member(operand, base);
    return (fir_abc_event_base(base) || (native && (native->flags & (FIR_ABC_CONTAINER | FIR_ABC_DISPLAY_LINK)))) &&
        fir_abc_allows(native, base, FIR_ABC_READ | FIR_ABC_WRITE | FIR_ABC_INVOKE) ? native : NULL;
}
#endif
