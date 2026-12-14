/* Copyright (c) 2026 bhgv
 * EN: Resolve copied class members during source checking and trait emission.
 * RU: Разрешать скопированные члены при проверке и записи класса.
 */
#ifndef FIR_ABC_CLASS_LOOKUP_H
#define FIR_ABC_CLASS_LOOKUP_H
#include "fir_abc_class.h"


/* EN: Check the borrowed table's extent before reading any member.
 * RU: Сверить границы заимствованной таблицы до чтения членов. */
static inline int fir_abc_class_table(const FirAbcClassSource *source)
{
    return !source || (source->count <= source->capacity && (!source->count || source->members));
}


/* EN: Borrow one declared read or write side, optionally restricting visibility.
 * Return NULL when the borrowed table or member is absent.
 * RU: Заимствовать объявленный член из допустимой таблицы по короткому имени.
 * Вернуть NULL при отсутствии таблицы или члена. */
static inline const FirAbcClassMember *fir_abc_class_member(const FirAbcClassSource *source,
    const char *name, int write, int public_only)
{
    for (size_t i = 0; source && i < source->count; ++i)
    {
        const FirAbcClassMember *member = &source->members[i];
        if ((!public_only || !member->private_member) &&
            member->accessor != (write ? FIR_ABC_ACCESSOR_GET : FIR_ABC_ACCESSOR_SET) &&
            memchr(member->name, 0, sizeof(member->name)) && !strcmp(member->name, name))
        {
            return member;
        }
    }
    return NULL;
}


/* EN: Find a public inherited trait using the linked source hierarchy.
 * RU: Найти публичный унаследованный член в связанной цепочке исходников. */
static inline const FirAbcClassMember *fir_abc_inherited_member(const FirAbcClassSource *source,
    const char *name, int write)
{
    const FirAbcClassSource *ancestor = source ? source->parent : NULL;
    for (unsigned depth = 0; ancestor && depth < 32U && fir_abc_class_table(ancestor); ++depth)
    {
        const FirAbcClassMember *member = fir_abc_class_member(ancestor, name, write, 1);
        if (member)
        {
            return member;
        }
        ancestor = ancestor->parent;
    }
    return NULL;
}


/* EN: Accept an absent counterpart or the complementary accessor in the indicated namespace.
 * RU: Допустить отсутствующую сторону или дополнительный аксессор в указанном пространстве имён. */
static inline int fir_abc_accessor_pair(FirAbcAccessor accessor, int private_member,
    const FirAbcClassMember *other)
{
    return !other || (accessor != FIR_ABC_ACCESSOR_NONE && other->accessor != FIR_ABC_ACCESSOR_NONE &&
        accessor != other->accessor && private_member == other->private_member);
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
        return fir_abc_parameter_type(member->type) && !member->parameters;
    case FIR_ABC_ACCESSOR_SET:
        return member->type == T_VOID && member->parameters == 1 &&
            fir_abc_parameter_type(member->parameter_types[0]) &&
            !member->defaults.count;
    }
    return 0;
}
#endif
