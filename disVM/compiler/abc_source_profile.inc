/* Copyright (c) 2026 bhgv
 * EN: Check the target against original AS3 declaration spans, before discovery.
 * RU: Сверять профиль с диапазонами деклараций AS3 до поиска исходников.
 */


/* EN/RU: Exact canonical native QName. See compiler_engine.h. / См. compiler_engine.h. */
unsigned dvm_as3_native_profile_minimum(const char *qualified_name)
{
    if (!qualified_name)
    {
        return 0;
    }
    static const struct
    {
        const char *name; /* Canonical native QName / Полное нативное имя. */
        unsigned minimum; /* Existing runtime gate / Порог runtime. */
    } names[] = {
#define FVM_AS3_NATIVE_LEVEL(id, name, first) {name, first},
#include "../../common/as3profile/native_names.inc"
#undef FVM_AS3_NATIVE_LEVEL
    };
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); ++i)
    {
        if (!strcmp(qualified_name, names[i].name))
        {
            return names[i].minimum;
        }
    }
    return 0;
}


/* EN: Inspect only selected declarations; unrelated editor buffers are not errors.
 * RU: Проверить только выбранные декларации; посторонние буферы не дают ошибку. */
static int profile_name(Selection *selection, size_t consumer, const FirAbcImport *item)
{
    const unsigned minimum = dvm_as3_native_profile_minimum(item->name);
    if (selection->profile && minimum > selection->profile)
    {
        char message[128];
        snprintf(message, sizeof(message), "AS3 native class requires profile %u, target profile %u",
            minimum, selection->profile);
        return report(selection, consumer, item, message);
    }
    return 1;
}


/* EN: Check exact parsed imports, annotations and hierarchy before source lookup.
 * RU: Проверить разобранные импорты, типы и иерархию до поиска исходников. */
static int profile_unit(Selection *selection, size_t consumer, const FirAbcSourceUnit *unit)
{
    if (!selection->profile)
    {
        return 1;
    }
    if (unit->superclass.name[0] && !profile_name(selection, consumer, &unit->superclass))
    {
        return 0;
    }
    for (unsigned i = 0; i < unit->interface_count; ++i)
    {
        if (!profile_name(selection, consumer, &unit->interfaces[i]))
        {
            return 0;
        }
    }
    for (unsigned i = 0; i < unit->count; ++i)
    {
        if (!profile_name(selection, consumer, &unit->imports[i]))
        {
            return 0;
        }
    }
    for (unsigned i = 0; i < unit->type_count; ++i)
    {
        if (!profile_name(selection, consumer, &unit->type_references[i]))
        {
            return 0;
        }
    }
    return 1;
}
