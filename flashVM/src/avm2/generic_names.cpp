/* Copyright (c) 2026 bhgv
 * EN: Check the finite graph of ABC TypeName references before linking.
 * RU: Проверить конечный граф ссылок ABC TypeName до связывания.
 */
#include "names.hpp"

namespace fvm_avm2
{
namespace
{
enum Visit
{
    Unvisited, /* This record has not been reached by a parameter walk. */
    Visiting,  /* This record belongs to the current unfinished walk. */
    Complete   /* The walk from this record is known to terminate. */
};
}


/* EN/RU: See names.hpp. / См. names.hpp. */
FVM_Result validate_generic_names(const Names &names, size_t limit)
{
    const size_t count = names.values.size();
    bool present = false;
    for (size_t i = 1; i < count; ++i)
    {
        const Name &name = names.values[i];
        if (!name.generic_base)
        {
            continue;
        }
        present = true;
        if (name.generic_base >= count || name.generic_argument >= count ||
            names.values[name.generic_base].generic_base)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    if (!present)
    {
        return FVM_OK;
    }
    if (count > limit / sizeof(unsigned char))
    {
        return FVM_OUT_OF_MEMORY;
    }

    /* EN: A TypeName has at most one outgoing parameter edge. Follow these
     * edges iteratively; each record is visited at most twice, even if a large
     * number of records share a suffix. No recursion on hostile ABC data.
     * RU: TypeName имеет не более одного ребра аргумента. Идём итеративно;
     * к каждой записи обращаемся не более двух раз даже при общем хвосте.
     * Рекурсия на недоверенном ABC отсутствует. */
    fvm_detail::vector<unsigned char> visits(count);
    for (size_t i = 1; i < count; ++i)
    {
        if (!names.values[i].generic_base || visits[i] != Unvisited)
        {
            continue;
        }
        size_t at = i;
        while (at && names.values[at].generic_base && visits[at] == Unvisited)
        {
            visits[at] = Visiting;
            at = names.values[at].generic_argument;
        }
        if (at && visits[at] == Visiting)
        {
            return FVM_INVALID_ARGUMENT;
        }
        at = i;
        while (at && visits[at] == Visiting)
        {
            visits[at] = Complete;
            at = names.values[at].generic_argument;
        }
    }
    return FVM_OK;
}
}
