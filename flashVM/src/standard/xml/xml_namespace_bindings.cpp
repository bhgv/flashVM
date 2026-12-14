/* Copyright (c) 2026 bhgv
 * EN: Collect lexical XML namespace declarations with nearest-prefix precedence.
 * RU: Собрать объявления пространств XML с приоритетом ближайших префиксов.
 */
#include "xml_internal.hpp"
#include <cstring>

namespace fvm_xml
{


/* [GC:] EN/RU: See xml_internal.hpp. / См. xml_internal.hpp. */
FVM_Result namespace_bindings(FVM_Object *node, bool ancestors, Properties &target, FVM_ExecutionWorkScope &work)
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
                if ((key == "xmlns" || (key.size() >= sizeof(prefix) &&
                    !std::memcmp(key.c_str(), prefix, sizeof(prefix) - 1))) && target.find(key) == target.end())
                {
                    if (target.size() >= FVM_XML_MAX_NODES)
                    {
                        return FVM_OUT_OF_MEMORY;
                    }
                    target[key] = i->second;
                }
            }
        }
        node = ancestors ? edge(state(node->owner, node), "parent") : 0;
    }
    return FVM_OK;
}
}
