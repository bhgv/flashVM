/* Copyright (c) 2026 bhgv
 * EN: Collect lexical XML namespace declarations with nearest-prefix precedence.
 * RU: Собрать объявления пространств XML с приоритетом ближайших префиксов.
 */
#include "xml_internal.hpp"
#include <cstring>

namespace fvm_xml
{


/* EN/RU: See xml_internal.hpp. / См. xml_internal.hpp. */
bool name_binding(const FVM_Object &attributes, const fvm_detail::string &key)
{
    const fvm_detail::map<fvm_detail::string, unsigned int>::const_iterator flag = attributes.attributes.find(key);
    return flag != attributes.attributes.end() && (flag->second & FVM_XML_NAME_BINDING);
}


/* [GC:] EN/RU: See xml_internal.hpp. / См. xml_internal.hpp. */
FVM_Result namespace_bindings(FVM_Object *node, bool ancestors, Properties &target, FVM_ExecutionWorkScope &work,
                              bool visible_only, FVM_Object *copy_flags)
{
    const char prefix[] = "xmlns:";
    for (unsigned int depth = 0; node && depth <= FVM_XML_MAX_DEPTH; ++depth)
    {
        FVM_Result status = work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        const FVM_Object *attributes = edge(node, "attributes");
        if (attributes)
        {
            for (Properties::const_iterator i = attributes->properties.begin(); i != attributes->properties.end(); ++i)
            {
                status = work.step();
                if (status != FVM_OK)
                {
                    return status;
                }
                const fvm_detail::string &key = i->first;
                const bool private_name = name_binding(*attributes, key);
                if (visible_only && private_name)
                {
                    continue;
                }
                if ((key == "xmlns" || (key.size() >= sizeof(prefix) &&
                    !std::memcmp(key.c_str(), prefix, sizeof(prefix) - 1))) && target.find(key) == target.end())
                {
                    if (target.size() >= FVM_XML_MAX_NODES)
                    {
                        return FVM_OUT_OF_MEMORY;
                    }
                    target[key] = i->second;
                    if (copy_flags && private_name)
                    {
                        copy_flags->attributes[key] = FVM_XML_NAME_BINDING;
                    }
                }
            }
        }
        node = ancestors ? edge(state(node->owner, node), "parent") : 0;
    }
    return FVM_OK;
}
}
