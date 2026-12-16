/* Copyright (c) 2026 bhgv
 * EN: Canonicalize ABC namespaces for linked script, interface and protected trait access.
 * RU: Согласовывать пространства имён ABC для скриптов, интерфейсов и защищённых членов.
 */
#include "abc_ids.h"
#include "amf_contracts.hpp"
#include "core_members.hpp"
#include "prepare.hpp"

namespace fvm_avm2
{


/* EN/RU: See prepare.hpp. / См. prepare.hpp. */
FVM_Result link_packages(Linker &linker, Block &block)
{
    Names &names = block.constants.names;
    for (size_t i = 1; i < names.spaces.size(); ++i)
    {
        Namespace &space = names.spaces[i];
        if (space.identity != i)
        {
            space.package = names.spaces[space.identity].package;
            space.id = names.spaces[space.identity].id;
            continue;
        }
        const FVM_Value *uri = space.uri ? &block.constants.strings[space.uri] : 0;
        const size_t length = uri ? fvm_value_string_size(uri) : 0;
        const bool protected_space = space.kind == FVM_ABC_PROTECTED_NS || space.kind == FVM_ABC_STATIC_PROTECTED_NS;
        if (!protected_space && space.kind != FVM_ABC_PACKAGE_NS &&
            space.kind != FVM_ABC_PACKAGE_INTERNAL && space.kind != FVM_ABC_NAMESPACE &&
            space.kind != FVM_ABC_EXPLICIT_NS)
        {
            space.id = linker.next_namespace++;
            continue;
        }
        if (length >= linker.lookup_budget)
        {
            return FVM_OUT_OF_MEMORY;
        }
        linker.lookup_budget -= length + 1;
        typedef fvm_detail::map<TraitKey, size_t> Packages;
        const bool public_space = !length && (space.kind == FVM_ABC_PACKAGE_NS ||
            space.kind == FVM_ABC_NAMESPACE);
        const unsigned int kind = public_space ? FVM_ABC_PACKAGE_NS : space.kind;
        const TraitKey spelling = {kind, uri ? uri->string : "", length};
        Packages::const_iterator prior = linker.packages.find(spelling);
        if (prior != linker.packages.end())
        {
            space.id = prior->second;
        }
        else
        {
            if (!linker.charge(sizeof(Packages::entry)))
            {
                return FVM_OUT_OF_MEMORY;
            }
            space.id = linker.next_namespace++;
            linker.packages[spelling] = space.id;
        }
        if (uri && space.kind == FVM_ABC_NAMESPACE)
        {
            link_amf_namespace(linker.movie, *uri, space.id);
            if (core_name(*uri, "http://www.adobe.com/2006/actionscript/flash/proxy"))
            {
                linker.movie.proxy_namespace = space.id;
            }
        }
        typedef fvm_detail::map<size_t, FVM_Value> NamespaceUris;
        NamespaceUris *uris = 0;
        if (space.kind == FVM_ABC_PROTECTED_NS)
        {
            uris = &linker.movie.protected_uris;
        }
        else if (length && (space.kind == FVM_ABC_NAMESPACE || space.kind == FVM_ABC_PACKAGE_NS ||
            space.kind == FVM_ABC_EXPLICIT_NS))
        {
            uris = &linker.movie.proxy_uris;
        }
        if (uris && uris->find(space.id) == uris->end())
        {
            const size_t retained = plan_size(linker.movie);
            const bool retain_kind = uris == &linker.movie.proxy_uris;
            const size_t width = sizeof(NamespaceUris::entry) +
                (retain_kind ? sizeof(fvm_detail::map<size_t, unsigned char>::entry) : 0);
            if (retained > linker.limit || width > linker.limit - retained)
            {
                return FVM_OUT_OF_MEMORY;
            }
            linker.movie.class_bytes += width;
            (*uris)[space.id] = uri ? *uri : empty_xml_uri();
            if (retain_kind)
            {
                linker.movie.namespace_kinds[space.id] = static_cast<unsigned char>(kind);
            }
        }
        if (public_space)
        {
            linker.movie.public_namespace = space.id;
        }
        space.package = public_space || space.kind == FVM_ABC_PACKAGE_NS ||
            space.kind == FVM_ABC_PACKAGE_INTERNAL ? space.id : 0;
    }
    return FVM_OK;
}
}
