/* Copyright (c) 2026 bhgv
 * [GC:] EN: Own ABC plans, rooted script globals and native code for loaded clips.
 * RU: Хранить планы ABC, корни скриптов и машинный код загруженных клипов.
 */
#include "../swf/air_profile.hpp"
#include "domain_resource.hpp"
#include "../swf/format_constants.h"
#include "prepare.hpp"
#include "../core/runtime.hpp"
#include "../gc/common/edges.hpp"
#include "../standard/movieclip_storage.hpp"
#include "../../ports/channel_sync.h"
#include <new>

namespace
{

const unsigned long DomainSlot = 0; /* Domain edge in private clip content or dictionary. */
const size_t LibraryReference = 0;  /* Reserved position before imported domains in GC metadata. */
uint64_t last_transfer_id = 0;      /* Last unique plan identity, protected by the port registry lock. */


/* EN: Allocate one process-local identity. Zero denotes exhaustion or an unpublished plan.
 * RU: Выдать идентификатор внутри процесса. Ноль означает исчерпание или неопубликованный план. */
uint64_t next_transfer_id()
{
    fvm_port_registry_lock();
    const uint64_t id = last_transfer_id == static_cast<uint64_t>(-1) ? 0 : ++last_transfer_id;
    fvm_port_registry_unlock();
    return id;
}


/* [GC:] EN: Release plan and code on the heap owner before the resource object is retired.
 * RU: Освободить план и код у владельца кучи до удаления объекта ресурса. */
void release_domain(void *state)
{
    FVM_AVM2Movie *movie = static_cast<FVM_AVM2Movie *>(state);
    --movie->owner->avm2_domains;
    delete movie;
}


/* [GC:] EN: Visit one retained value vector with the collector's owner-thread visitor.
 * RU: Обойти вектор удерживаемых значений обработчиком сборщика у владельца. */
void visit(const fvm_detail::vector<FVM_Value> &values, const FVM_GCVisitor &visitor)
{
    for (size_t i = 0; i < values.size(); ++i)
    {
        visitor.value(values[i]);
    }
}


/* EN: Attach the runtime plan to the members whose ordinals it owns.
 * RU: Указать план, которому принадлежат номера членов. */
void own_members(fvm_avm2::MemberLayout &layout, FVM_AVM2Movie &movie)
{
    typedef fvm_detail::map<fvm_avm2::TraitKey, fvm_avm2::ClassTraits> Members;
    for (Members::iterator it = layout.members.begin(); it != layout.members.end(); ++it)
    {
        it->second.read.domain = &movie;
        it->second.write.domain = &movie;
    }
}
}


/* EN/RU: See domain_resource.hpp. / См. domain_resource.hpp. */
FVM_Result fvm_avm2_make_domain(FVM_Context *context, FVM_AVM2Movie &plan, FVM_Object **out)
{
    *out = 0;
    if (!plan.enabled)
    {
        return FVM_OK;
    }
    if (plan.swf_version < FVM_SWF_ABC_MIN_VERSION || (plan.swf_version > FVM_SWF_AVM2_PLAYBACK_MAX_VERSION &&
        !fvm_air::retained(plan.swf_version)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const uint64_t identity = plan.transfer_id ? plan.transfer_id : next_transfer_id();
    if (!identity)
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_AVM2Movie *movie = new (std::nothrow) FVM_AVM2Movie;
    if (!movie)
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_Object *resource = 0;
    const FVM_Result result = fvm_object_create(context, &resource);
    if (result != FVM_OK)
    {
        delete movie;
        return result;
    }
    movie->owner = context;
    movie->transfer_id = identity;
    movie->resource = resource;
    movie->swf_version = plan.swf_version;
    movie->api_profile = plan.api_profile;
    movie->enabled = true;
    movie->document_class = plan.document_class;
    movie->amf_output_namespace = plan.amf_output_namespace;
    movie->amf_writer_namespace = plan.amf_writer_namespace;
    movie->amf_external_namespace = plan.amf_external_namespace;
    movie->proxy_namespace = plan.proxy_namespace;
    movie->proxy_uris.swap(plan.proxy_uris);
    movie->namespace_kinds.swap(plan.namespace_kinds);
    movie->protected_uris.swap(plan.protected_uris);
    movie->public_namespace = plan.public_namespace;
    movie->external_bases = plan.external_bases;
    movie->external_interface_edges = plan.external_interface_edges;
    movie->class_bytes = plan.class_bytes;
    movie->abc_bytes.swap(plan.abc_bytes);
    movie->abc_blocks.swap(plan.abc_blocks);
    movie->entries.swap(plan.entries);
    movie->script_traits.swap(plan.script_traits);
    movie->exported_traits.swap(plan.exported_traits);
    movie->parameters.swap(plan.parameters);
    movie->properties.swap(plan.properties);
    movie->slots.swap(plan.slots);
    movie->activation_slots.swap(plan.activation_slots);
    movie->methods.swap(plan.methods);
    movie->instructions.swap(plan.instructions);
    movie->source_locations.swap(plan.source_locations);
    movie->debug_locals.swap(plan.debug_locals);
    movie->handlers.swap(plan.handlers);
    movie->switch_targets.swap(plan.switch_targets);
    movie->classes.swap(plan.classes);
    size_t reference = LibraryReference + 1;
    for (size_t i = 0; i < movie->classes.size(); ++i)
    {
        fvm_avm2::Class &klass = movie->classes[i];
        own_members(klass.instance, *movie);
        own_members(klass.statics, *movie);
        if (klass.external_base.movie)
        {
            const FVM_GCReferences refs = {klass.external_base.movie->resource, 0, 0};
            movie->linked_references.store(reference++, refs);
        }
        const fvm_avm2::ExternalInterfaces &interfaces = klass.external_interfaces;
        for (fvm_avm2::ExternalInterfaces::const_iterator j = interfaces.begin(); j != interfaces.end(); ++j)
        {
            const FVM_GCReferences refs = {j->first.movie->resource, 0, 0};
            movie->linked_references.store(reference++, refs);
        }
    }
    movie->fields.swap(plan.fields);
    movie->protected_spaces.swap(plan.protected_spaces);
    movie->member_names.swap(plan.member_names);
    movie->symbols.swap(plan.symbols);
    resource->resource_kind = FVM_RESOURCE_AVM2_DOMAIN;
    resource->resource = movie;
    resource->release_resource = release_domain;
    ++context->avm2_domains;
    *out = resource;
    return FVM_OK;
}


/* EN/RU: See domain_resource.hpp. / См. domain_resource.hpp. */
void fvm_avm2_bind_domain(FVM_Object *content, FVM_Object *library, FVM_Object *domain)
{
    FVM_AVM2Movie &movie = *fvm_avm2_domain_plan(domain);
    fvm_avm2_bind_timeline(content, domain);
    library->indexed[DomainSlot] = fvm_movieclip_storage::object(domain);
    movie.library = library;
    const FVM_GCReferences refs = {library, 0, 0};
    movie.linked_references.store(LibraryReference, refs);
}


/* EN/RU: See domain_resource.hpp. / См. domain_resource.hpp. */
void fvm_avm2_bind_timeline(FVM_Object *content, FVM_Object *domain)
{
    content->indexed[DomainSlot] = fvm_movieclip_storage::object(domain);
}


/* EN/RU: See domain_resource.hpp. / См. domain_resource.hpp. */
FVM_Object *fvm_avm2_bound_domain(const FVM_Object *content)
{
    const fvm_movieclip_storage::Slots::const_iterator match = content->indexed.find(DomainSlot);
    return match != content->indexed.end() && match->second.type == FVM_VALUE_OBJECT ? match->second.object : 0;
}


/* EN/RU: See domain_resource.hpp. / См. domain_resource.hpp. */
FVM_Object *fvm_avm2_timeline_domain(const FVM_Object *content)
{
    FVM_Object *domain = fvm_avm2_bound_domain(content);
    if (domain)
    {
        return domain;
    }
    typedef fvm_movieclip_storage::Properties Properties;
    const Properties::const_iterator library = content->properties.find("library");
    if (library != content->properties.end() && library->second.type == FVM_VALUE_OBJECT && library->second.object)
    {
        domain = fvm_avm2_bound_domain(library->second.object);
    }
    return domain;
}


/* EN/RU: See domain_resource.hpp. / См. domain_resource.hpp. */
FVM_AVM2Movie *fvm_avm2_domain_plan(const FVM_Object *domain)
{
    return domain && domain->resource_kind == FVM_RESOURCE_AVM2_DOMAIN ?
        static_cast<FVM_AVM2Movie *>(domain->resource) : 0;
}


/* [GC:] EN/RU: See domain_resource.hpp. / См. domain_resource.hpp. */
FVM_AVM2Movie *fvm_avm2_class_domain(FVM_Context *context, const FVM_Value &value)
{
    const FVM_Object *token = value.type == FVM_VALUE_OBJECT ? value.object : 0;
    return token && token->owner == context && token->resource_kind == FVM_RESOURCE_AVM2_CLASS &&
        token->resource_result_valid && token->resource_result.type == FVM_VALUE_OBJECT ?
        fvm_avm2_domain_plan(token->resource_result.object) : 0;
}


/* EN/RU: See domain_resource.hpp. / См. domain_resource.hpp. */
size_t fvm_avm2_domain_bytes(const FVM_AVM2Movie &movie)
{
    return movie.abc_bytes.size() + fvm_avm2::plan_size(movie);
}


/* [GC:] EN/RU: See domain_resource.hpp. / См. domain_resource.hpp. */
size_t fvm_avm2_domain_edges(const FVM_Object *domain, bool versions)
{
    const FVM_AVM2Movie *movie = fvm_avm2_domain_plan(domain);
    if (movie && versions && movie->linked_references.valid() && movie->live_references.valid())
    {
        return 2;
    }
    return movie ? 1 + movie->state_bytes / sizeof(FVM_Value) +
        (movie->external_bases ? movie->classes.size() : 0) + movie->external_interface_edges : 0;
}


/* [GC:] EN/RU: See domain_resource.hpp. / См. domain_resource.hpp. */
void fvm_avm2_visit_domain(const FVM_Object *domain, const FVM_GCVisitor &visitor)
{
    const FVM_AVM2Movie *movie = fvm_avm2_domain_plan(domain);
    if (!movie)
    {
        return;
    }
    if (movie->linked_references.valid() && movie->live_references.valid() &&
        visitor.publish(movie->linked_references))
    {
        visitor.publish(movie->live_references);
        return;
    }
    visitor.value(fvm_movieclip_storage::object(movie->library));
    for (size_t i = 0; i < movie->entries.size(); ++i)
    {
        const fvm_avm2::ScriptState &state = movie->entries[i].state;
        visit(state.values, visitor);
    }
    for (size_t i = 0; i < movie->classes.size(); ++i)
    {
        const fvm_avm2::Class &klass = movie->classes[i];
        visit(klass.scope, visitor);
        if (klass.external_base.movie)
        {
            visitor.value(fvm_movieclip_storage::object(klass.external_base.movie->resource));
        }
        const fvm_avm2::ExternalInterfaces &interfaces = klass.external_interfaces;
        for (fvm_avm2::ExternalInterfaces::const_iterator j = interfaces.begin(); j != interfaces.end(); ++j)
        {
            visitor.value(fvm_movieclip_storage::object(j->first.movie->resource));
        }
    }
}
