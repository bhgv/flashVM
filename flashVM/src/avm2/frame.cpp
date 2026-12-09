/* Copyright (c) 2026 bhgv
 * EN: Register ABC blocks on the owning timeline and initialize scripts in tag order.
 * RU: Регистрировать ABC на таймлайне владельца и выполнять скрипты в порядке тегов.
 */
#include "activation.hpp"
#include "domain_resource.hpp"
#include "../core/object_root_scope.hpp"
#include <new>

namespace
{
using namespace fvm_avm2;


/* EN: Finish the document after the ABC tags of its frame have been registered.
 * RU: Создать экземпляр документа после регистрации тегов ABC его кадра. */
FVM_Result construct_document(FVM_Context *context, FVM_AVM2Movie &movie, FVM_Object *root,
                              unsigned long frame, size_t limit, FVM_ExecutionWorkScope &work)
{
    const size_t entry = movie.document_class.entry;
    if (movie.constructed || entry == FVM_AVM2_NO_ENTRY || movie.entries[entry].frame > frame)
    {
        return FVM_OK;
    }
    Script script(context, movie, entry, root, work);
    const FVM_Result result = script.initialize(limit, 0);
    if (result != FVM_OK)
    {
        return result;
    }
    movie.constructed = true;
    return script.run_document(limit);
}


/* EN: Expose each block before its eager entry, and construct the document at
 * the end of its frame. Lazy scripts execute only on lookup.
 * RU: Открыть объявления блока перед немедленным скриптом, вызвать конструктор
 * документа в конце его кадра. Ленивые скрипты исполняются при обращении. */
FVM_Result enter(FVM_Context *context, FVM_AVM2Movie &movie, FVM_Object *root,
                 unsigned long frame, FVM_ExecutionWorkScope &work)
{
    const unsigned long configured = context->runtime->config.memory_limit_bytes;
    const size_t limit = configured ? (size_t)configured : (size_t)FVM_SWF_DEFAULT_LIMIT;
    while (movie.next < movie.entries.size() && movie.entries[movie.next].frame <= frame)
    {
        const unsigned int registered = movie.entries[movie.next].frame;
        const FVM_Result constructor = construct_document(context, movie, root, registered - 1, limit, work);
        if (constructor != FVM_OK)
        {
            return constructor;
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
    return construct_document(context, movie, root, frame, limit, work);
}
}


/* [GC:] EN/RU: See initializer.hpp. / См. initializer.hpp. */
FVM_Result fvm_avm2_enter_frame(FVM_Context *context, FVM_Object *root, FVM_Object *domain,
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
        movie->fault = enter(context, *movie, root, frame, work);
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
