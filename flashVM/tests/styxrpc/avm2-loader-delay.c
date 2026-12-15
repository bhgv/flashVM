/* Copyright (c) 2026 bhgv
 * EN: Prove that a held Styx reply does not stall the Loader's playback owner.
 * RU: Проверить, что задержанный ответ Styx не останавливает владельца Loader.
 */
#define _POSIX_C_SOURCE 200809L /* Expose nanosleep for short polling intervals. */
#include "avm2-movies.h"
#include "../../src/styxrpc/movie_load.h"
#include "flashvm/avm1.h"
#include "flashvm/mouse.h"
#include "flashvm/movieclip.h"
#include "flashvm/standard.h"
#include "styxrpc/vfs_client.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

#define LOADER_POLL_NANOSECONDS 1000000L /* Test polls at approximately 1 ms. */
#define LOADER_DELAY_POLLS 2000U         /* Safety deadline for a parked callback. */


/* EN/RU: See avm2-movies.h. / См. avm2-movies.h. */
void test_avm2_loader_pause(void)
{
    const struct timespec delay = {0, LOADER_POLL_NANOSECONDS};
    nanosleep(&delay, NULL);
}


/* EN/RU: See avm2-movies.h. / См. avm2-movies.h. */
void test_avm2_loader_hold(HeldMovieRead *read)
{
    __atomic_store_n(&read->entered, 1, __ATOMIC_RELEASE);
    for (unsigned int attempt = 0; attempt < LOADER_DELAY_POLLS; ++attempt)
    {
        if (styxrpc_server_io_cancelled())
        {
            __atomic_store_n(&read->cancelled, 1, __ATOMIC_RELEASE);
            break;
        }
        if (__atomic_load_n(&read->leave, __ATOMIC_ACQUIRE))
        {
            break;
        }
        test_avm2_loader_pause();
    }
    __atomic_store_n(&read->finished, 1, __ATOMIC_RELEASE);
}


/* EN/RU: See avm2-movies.h. / См. avm2-movies.h. */
void test_avm2_loader_closed(void *cookie)
{
    Image *image = cookie;
    if (image->held)
    {
        __atomic_store_n(&image->held->closed, 1, __ATOMIC_RELEASE);
    }
}


/* EN: Count Loader traces that must not be published for a cancelled source.
 * RU: Считать события Loader, запрещённые после отмены источника. */
static FVM_Result load_trace(FVM_Context *context, FVM_Object *receiver, unsigned int argc,
    const FVM_Value *args, FVM_Value *result, void *state)
{
    (void)context;
    (void)receiver;
    (void)result;
    if (argc != 1 || args[0].type != FVM_VALUE_STRING)
    {
        return FVM_ERROR;
    }
    static const char *const prefixes[] = {"progress ", "complete ", "ioError "};
    for (size_t i = 0; i < sizeof(prefixes) / sizeof(*prefixes); ++i)
    {
        const size_t size = strlen(prefixes[i]);
        if (fvm_value_string_size(args) >= size && !memcmp(args[0].string, prefixes[i], size))
        {
            ++*(unsigned int *)state;
        }
    }
    return FVM_OK;
}


/* EN/RU: See avm2-movies.h. / См. avm2-movies.h. */
int test_avm2_loader_cancel_read(FVM_Runtime *runtime, StyxClient *session,
    const Image *main, const Image *replacement, HeldMovieRead *read, FVM_ExecutionMode mode)
{
    FVM_StyxRpcMovies movies = {0};
    unsigned int published = 0;
    movies.session = session;
    movies.limit = FVM_SWF_DEFAULT_LIMIT;
    int ok = fvm_context_create(runtime, &movies.context) == FVM_OK;
    if (ok)
    {
        FVM_Context *context = movies.context;
        ok = fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
            fvm_load_memory(context, main->bytes, main->size) == FVM_OK &&
            fvm_standard_install(context) == FVM_OK &&
            fvm_swf_root(context, &movies.root) == FVM_OK &&
            fvm_styxrpc_movies_bind(&movies) == FVM_OK &&
            fvm_avm1_set_trace_rooted(context, load_trace, &published, NULL) == FVM_OK;
        for (unsigned int attempt = 0; ok && attempt < LOADER_DELAY_POLLS &&
            !__atomic_load_n(&read->entered, __ATOMIC_ACQUIRE); ++attempt)
        {
            ok = fvm_movieclip_advance(context, movies.root, 1) == FVM_OK;
            test_avm2_loader_pause();
        }
        StyxRpcFileInfo file;
        const int multiplexed = styxclientcancellable(session);
        ok = ok && __atomic_load_n(&read->entered, __ATOMIC_ACQUIRE) &&
            fvm_movieclip_advance(context, movies.root, 1) == FVM_OK &&
            fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_MOVE, 1, 1) == FVM_OK &&
            styxclientalive(session) && (!multiplexed ||
                styxrpc_vfs_stat(session, "replacement.swf", &file) == STYXRPC_IO_OK) &&
            !__atomic_load_n(&read->finished, __ATOMIC_ACQUIRE) && !published &&
            fvm_load_memory(context, replacement->bytes, replacement->size) == FVM_OK &&
            fvm_swf_root(context, &movies.root) == FVM_OK &&
            fvm_movieclip_advance(context, movies.root, 1) == FVM_OK;
        if (!multiplexed)
        {
            ok = ok && !__atomic_load_n(&read->closed, __ATOMIC_ACQUIRE);
            __atomic_store_n(&read->leave, 1, __ATOMIC_RELEASE);
        }
        for (unsigned int attempt = 0; ok && attempt < LOADER_DELAY_POLLS &&
            !__atomic_load_n(&read->closed, __ATOMIC_ACQUIRE); ++attempt)
        {
            test_avm2_loader_pause();
        }
        ok = ok && __atomic_load_n(&read->cancelled, __ATOMIC_ACQUIRE) == multiplexed &&
            __atomic_load_n(&read->closed, __ATOMIC_ACQUIRE) && !published;
        fvm_context_destroy(context);
    }
    __atomic_store_n(&read->leave, 1, __ATOMIC_RELEASE);
    if (!ok)
    {
        fprintf(stderr, "Held Styx Loader reply in mode %d (mux=%d): entered=%d cancelled=%d closed=%d published=%u\n",
            mode, styxclientcancellable(session),
            __atomic_load_n(&read->entered, __ATOMIC_ACQUIRE), __atomic_load_n(&read->cancelled, __ATOMIC_ACQUIRE),
            __atomic_load_n(&read->closed, __ATOMIC_ACQUIRE), published);
    }
    return ok;
}
