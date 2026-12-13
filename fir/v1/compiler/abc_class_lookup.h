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


/* EN: Borrow a declared member from a valid table by its unqualified name.
 * Return NULL when the borrowed table or member is absent.
 * RU: Заимствовать объявленный член из допустимой таблицы по короткому имени.
 * Вернуть NULL при отсутствии таблицы или члена. */
static inline const FirAbcClassMember *fir_abc_class_member(const FirAbcClassSource *source, const char *name)
{
    for (size_t i = 0; source && i < source->count; ++i)
    {
        if (memchr(source->members[i].name, 0, sizeof(source->members[i].name)) &&
            !strcmp(source->members[i].name, name))
        {
            return &source->members[i];
        }
    }
    return NULL;
}


/* EN: Find a public inherited trait using the linked source hierarchy.
 * RU: Найти публичный унаследованный член в связанной цепочке исходников. */
static inline const FirAbcClassMember *fir_abc_inherited_member(const FirAbcClassSource *source, const char *name)
{
    const FirAbcClassSource *ancestor = source ? source->parent : NULL;
    for (unsigned depth = 0; ancestor && depth < 32U && fir_abc_class_table(ancestor); ++depth)
    {
        const FirAbcClassMember *member = fir_abc_class_member(ancestor, name);
        if (member && !member->private_member)
        {
            return member;
        }
        ancestor = ancestor->parent;
    }
    return NULL;
}
#endif
