/* FlashVM: shared Flash case comparison and versioned implicit scope keywords. */
#include "scope_keywords.hpp"
#include "../core/string_internal.hpp"
#include "../standard/movieclip_state.hpp"
#include "../../external/flash_case/case_table.hpp"
#include <cstring>

namespace
{


/* Fold one UTF-16 unit through the same pinned table as loaded String casing. */
unsigned long lower_unit(unsigned long unit)
{
    size_t first = 0, last = sizeof(fvm_flash_lowercase) / sizeof(fvm_flash_lowercase[0]);
    while (first < last)
    {
        size_t middle = first + (last - first) / 2;
        if (fvm_flash_lowercase[middle][FVM_SCOPE_CASE_SOURCE_COLUMN] < unit)
        {
            first = middle + 1;
        }
        else
        {
            last = middle;
        }
    }
    if (first < sizeof(fvm_flash_lowercase) / sizeof(fvm_flash_lowercase[0]) &&
        fvm_flash_lowercase[first][FVM_SCOPE_CASE_SOURCE_COLUMN] == unit)
    {
        return fvm_flash_lowercase[first][FVM_SCOPE_CASE_RESULT_COLUMN];
    }
    return unit;
}


/* EN: Read the next folded UTF-16 unit, or return false on invalid encoded text.
 * RU: Прочитать следующую приведённую единицу UTF-16 либо вернуть false при ошибке текста. */
bool next_folded(const fvm_detail::string &name, size_t &offset, unsigned long &pending, unsigned long &unit)
{
    if (pending)
    {
        unit = pending;
        pending = 0;
    }
    else
    {
        if (fvm_string_read(name.data(), name.size(), offset, unit) != FVM_OK)
        {
            return false;
        }
        if (unit >= FVM_UTF16_SUPPLEMENTARY_OFFSET)
        {
            unit -= FVM_UTF16_SUPPLEMENTARY_OFFSET;
            pending = FVM_UTF16_LOW_SURROGATE_BASE + (unit & FVM_UTF16_PAIR_PAYLOAD_MASK);
            unit = FVM_UTF16_HIGH_SURROGATE_BASE + (unit >> FVM_UTF16_PAIR_PAYLOAD_BITS);
        }
    }
    unit = lower_unit(unit);
    return true;
}
}


/* Compare counted names by individually folded UTF-16 units without allocating or invoking script. */
bool fvm_avm1_folded_name_equal(const fvm_detail::string &left, const fvm_detail::string &right)
{
    size_t lhs = 0, rhs = 0;
    unsigned long low_left = 0, low_right = 0;
    while (low_left || lhs != left.size())
    {
        unsigned long l = 0, r = 0;
        if ((!low_right && rhs == right.size()) || !next_folded(left, lhs, low_left, l) ||
            !next_folded(right, rhs, low_right, r) || l != r)
        {
            return false;
        }
    }
    return !low_right && rhs == right.size();
}


/* EN/RU: See scope_keywords.hpp. / См. scope_keywords.hpp. */
unsigned long fvm_avm1_folded_name_hash(const fvm_detail::string &name, unsigned long seed)
{
    const unsigned long prime = 16777619UL; /* FNV-1a 32-bit multiplication. */
    const unsigned long mask = 0xffffffffUL; /* Retain the same width on LP64. */
    size_t offset = 0;
    unsigned long pending = 0;
    while (pending || offset != name.size())
    {
        unsigned long unit = 0;
        if (!next_folded(name, offset, pending, unit))
        {
            return 0;
        }
        seed = ((seed ^ unit) * prime) & mask;
    }
    return seed;
}


/* Match counted UCS2 keyword units using the pinned Flash lowercase map when needed. */
bool fvm_avm1_keyword_name(const fvm_detail::string &name, const char *expected, size_t units, bool sensitive)
{
    if (sensitive)
    {
        return name.size() == units && !std::memcmp(name.data(), expected, units);
    }
    size_t offset = 0;
    for (size_t i = 0; i < units; ++i)
    {
        unsigned long unit = 0;
        if (fvm_string_read(name.data(), name.size(), offset, unit) != FVM_OK)
        {
            return false;
        }
        unit = lower_unit(unit);
        if (unit != (unsigned char)expected[i])
        {
            return false;
        }
    }
    return offset == name.size();
}


/* Global namespace fallback starts in SWF6; unloaded host names retain exact spelling. */
bool fvm_avm1_global_keyword(FVM_Context *c, const fvm_detail::string &name)
{
    if (c->swf_loaded && c->swf_info.version < FVM_SWF_VERSION_6)
    {
        return false;
    }
    return fvm_avm1_keyword_name(name,
                                 FVM_SCOPE_KEYWORD_GLOBAL_NAME,
                                 FVM_SCOPE_KEYWORD_GLOBAL_UNITS,
                                 !c->swf_loaded || c->swf_info.version >= FVM_SWF_VERSION_7);
}


/* Recognize virtual path membership without obtaining a value or traversing parent edges. */
unsigned int fvm_avm1_movieclip_path_kind(FVM_Context *c, FVM_Object *object, const fvm_detail::string &name)
{
    if (!c || !c->swf_loaded || c->swf_info.version < FVM_SWF_VERSION_5 || !object || object->owner != c ||
        object->resource_kind != FVM_RESOURCE_MOVIECLIP || fvm_movieclip_is_class_prototype(object))
    {
        return FVM_SCOPE_PATH_NONE;
    }
    if (fvm_avm1_global_keyword(c, name))
    {
        return FVM_SCOPE_PATH_GLOBAL;
    }
    bool sensitive = c->swf_info.version >= FVM_SWF_VERSION_7;
    if (fvm_avm1_keyword_name(name, FVM_SCOPE_KEYWORD_ROOT_NAME, FVM_SCOPE_KEYWORD_ROOT_UNITS, sensitive))
    {
        return FVM_SCOPE_PATH_ROOT;
    }
    if (fvm_avm1_keyword_name(name, FVM_SCOPE_KEYWORD_PARENT_NAME, FVM_SCOPE_KEYWORD_PARENT_UNITS, sensitive))
    {
        return FVM_SCOPE_PATH_PARENT;
    }
    return FVM_SCOPE_PATH_NONE;
}


/* EN/RU: See scope_keywords.hpp. / См. scope_keywords.hpp. */
const char *fvm_avm1_movieclip_classic_alias(FVM_Context *c, FVM_Object *object, const fvm_detail::string &name)
{
    if (!c->swf_loaded || c->swf_info.version < FVM_SWF_VERSION_7 || !object ||
        object->resource_kind != FVM_RESOURCE_MOVIECLIP || fvm_movieclip_is_class_prototype(object) ||
        name.empty() || name[0] != '_')
    {
        return 0;
    }

    /* Classic named fields with a canonical implementation on MovieClip.
     * Классические поля с реализацией канонического имени на MovieClip. */
    const char *names[] = {"_alpha", "_currentframe", "_focusrect", "_framesloaded", "_height", "_highquality",
        "_name", "_quality", "_rotation", "_soundbuftime", "_target", "_totalframes", "_url", "_visible",
        "_width", "_x", "_xmouse", "_xscale", "_y", "_ymouse", "_yscale"};
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); ++i)
    {
        if (name.size() == std::strlen(names[i]) && name != names[i] &&
            fvm_avm1_keyword_name(name, names[i], name.size(), false))
        {
            return names[i];
        }
    }
    return 0;
}


/* [GC:] EN/RU: See scope_keywords.hpp. / См. scope_keywords.hpp. */
FVM_Result fvm_avm1_movieclip_path_property(
    FVM_Context *c, FVM_Object *object, const fvm_detail::string &name, FVM_Value *out, int *present)
{
    if (!c || !out || !present || (object && object->owner != c))
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned int kind = fvm_avm1_movieclip_path_kind(c, object, name);
    if (kind == FVM_SCOPE_PATH_NONE)
    {
        const char *alias = fvm_avm1_movieclip_classic_alias(c, object, name);
        if (alias)
        {
            FVM_Result status = fvm_object_get(c, object, alias, out);
            if (status == FVM_OK)
            {
                *present = 1;
            }
            return status;
        }
        *present = 0;
        return FVM_OK;
    }
    FVM_Value value;
    fvm_value_undefined(&value);
    if (kind == FVM_SCOPE_PATH_GLOBAL)
    {
        value.type = FVM_VALUE_OBJECT;
        value.object = c->global;
    }
    else
    {
        bool parent = kind == FVM_SCOPE_PATH_PARENT;
        FVM_Result status = fvm_movieclip_preload_display(c, object, parent, &value);
        if (status != FVM_OK)
        {
            return status;
        }
        /* The low-level provenance helper retains its host null sentinel; property reads
         * expose undefined for a parentless loaded clip. */
        if (parent && value.type == FVM_VALUE_NULL)
        {
            fvm_value_undefined(&value);
        }
    }
    FVM_Result validated = fvm_validate_value(c, &value);
    if (validated != FVM_OK)
    {
        return validated;
    }
    *out = value;
    *present = 1;
    return FVM_OK;
}
