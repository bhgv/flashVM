/* Copyright (c) 2026 bhgv
 * EN: Register ABC blocks on the owning timeline and initialize scripts in tag order.
 * RU: Регистрировать ABC на таймлайне владельца и выполнять скрипты в порядке тегов.
 */
#include "activation.hpp"
#include "domain_resource.hpp"
#include "scene.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/movieclip_storage.hpp"
#include <new>

namespace
{
using namespace fvm_avm2;


/* EN: Register the ABC blocks of the root movie through frame, executing eager entries in order.
 * RU: Зарегистрировать блоки ABC корневого фильма до frame и выполнить немедленные скрипты по порядку. */
FVM_Result register_blocks(FVM_Context *context, FVM_AVM2Movie &movie, FVM_Object *root, unsigned long frame,
                           size_t limit, FVM_ExecutionWorkScope &work)
{
    while (movie.next < movie.entries.size() && movie.entries[movie.next].frame <= frame)
    {
        const unsigned int registered = movie.entries[movie.next].frame;
        if (registered > movie.registered_frame)
        {
            movie.registered_frame = registered - 1;
        }
        movie.visible = movie.entries[movie.next].visible;
        while (movie.next < movie.visible)
        {
            const size_t entry = movie.next++;
            if (movie.entries[entry].eager)
            {
                Script script(context, movie, entry, root, work);
                const FVM_Result result = script.initialize(limit, 0);
                if (result != FVM_OK)
                {
                    return result;
                }
            }
        }
    }
    if (frame > movie.registered_frame)
    {
        movie.registered_frame = static_cast<unsigned int>(frame);
    }
    return FVM_OK;
}


/* [GC:] EN: Construct a frame's new instances in its movie domain, retaining the native root.
 * RU: Создать новые экземпляры кадра в его домене, удерживая нативный корень. */
FVM_Result enter(FVM_Context *context, FVM_AVM2Movie &movie, FVM_Object *clip,
                 unsigned long frame, FVM_ExecutionWorkScope &work)
{
    const unsigned long configured = context->runtime->config.memory_limit_bytes;
    const size_t limit = configured ? static_cast<size_t>(configured) : FVM_SWF_DEFAULT_LIMIT;
    FVM_Object *root = 0;
    const FVM_Result found = fvm_movieclip_storage::private_object(movie.library, "root", root);
    if (found != FVM_OK)
    {
        return found;
    }
    FVM_ObjectRootScope retained(context, root);
    if (clip == root)
    {
        const FVM_Result registered = register_blocks(context, movie, root, frame, limit, work);
        if (registered != FVM_OK)
        {
            return registered;
        }
        if (!movie.constructed && movie.document_class != FVM_AVM2_NO_CLASS)
        {
            const Class &document = movie.classes[movie.document_class];
            Script script(context, movie, document.entry, root, work);
            movie.constructed = true;
            return construct_instance(script, root, movie.document_class, 0, 0, limit, 0);
        }
    }
    if (!movie.symbols.empty())
    {
        Script script(context, movie, 0, root, work);
        return construct_children(script, clip, limit, 0);
    }
    return FVM_OK;
}
}


/* [GC:] EN/RU: See initializer.hpp. / См. initializer.hpp. */
FVM_Result fvm_avm2_enter_frame(FVM_Context *context, FVM_Object *clip, FVM_Object *domain,
                               unsigned long frame, FVM_ExecutionWorkScope &work)
{
    FVM_AVM2Movie *movie = fvm_avm2_domain_plan(domain);
    if (!movie)
    {
        return FVM_OK;
    }
    if (context->avm2_running)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (movie->fault != FVM_OK)
    {
        return movie->fault;
    }
    FVM_ObjectRootScope domain_root(context, domain);
    context->avm2_running = true;
    try
    {
        movie->fault = enter(context, *movie, clip, frame, work);
    }
    catch (const std::bad_alloc &)
    {
        movie->fault = FVM_OUT_OF_MEMORY;
    }
    catch (...)
    {
        movie->fault = FVM_ERROR;
    }
    context->avm2_running = false;
    return movie->fault;
}
