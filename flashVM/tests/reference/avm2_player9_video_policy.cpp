/* Copyright (c) 2026 bhgv
 * EN: Run the native data queue and render copied FLV pixels under Player 9 security policy.
 * RU: Проверить нативную очередь данных и копирование пикселей FLV с политикой Player 9.
 */
#include "player9_movie.hpp"
#include "flashvm/avm1_data.h"
#include "flashvm/jit.h"
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;
#include "player9_video.inc"


/* EN: Track a contract-checked pending GET captured by the native owner.
 * RU: Хранить проверенный ожидающий GET, полученный у нативного владельца. */
struct Request
{
    FVM_Object *target;    /* Borrowed during this test until terminal delivery. */
    unsigned long ticket;  /* Exact nonzero ticket drawn from the data queue. */
    bool check_policy;     /* Expected flag from the first setter value. */
};


/* EN: Verify the exact stream policy request and retain its target and ticket for delivery.
 * RU: Сверить запрос политики и запомнить получателя и билет до доставки. */
FVM_Result acquire(FVM_Context *, FVM_Object *target, const FVM_AVM1DataRequestInfo *info,
                   unsigned long ticket, void *userdata)
{
    Request &request = *static_cast<Request *>(userdata);
    const unsigned int flags = FVM_AVM1_DATA_STREAM_BODY |
        (request.check_policy ? FVM_AVM1_DATA_MEDIA_POLICY : 0U);
    const char name[] = "fixture.flv";
    if (request.ticket || !ticket || info->method != FVM_AVM1_DATA_GET || info->flags != flags ||
        info->url_size != sizeof(name) - 1 || std::memcmp(info->url, name, sizeof(name) - 1))
    {
        return FVM_INVALID_ARGUMENT;
    }
    request.target = target;
    request.ticket = ticket;
    return FVM_OK;
}


/* EN: Complete one stream with known provenance or an explicitly granted remote location.
 * RU: Завершить один поток с известным источником или явно разрешённым удалённым адресом. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image,
            bool request_policy, bool grant, bool same_domain, bool change_caller)
{
    Movie movie;
    Request request = {0, 0, request_policy};
    FVM_Result result = movie.load(runtime, mode, image, request_policy ?
        "https://caller.test/fixture.swf?policy=yes" : "https://caller.test/fixture.swf?policy=no");
    if (result == FVM_OK)
    {
        result = fvm_avm1_set_data_request_ex(movie.context, acquire, &request);
    }
    if (result == FVM_OK)
    {
        result = movie.advance();
    }
    const char *url = same_domain ? "https://caller.test/fixture.flv" : "https://media.test/fixture.flv";
    if (result == FVM_OK && request.ticket && !request_policy &&
        fvm_avm1_data_update(movie.context, request.target, request.ticket, FVM_AVM1_DATA_MEDIA_POLICY_URL,
            url, std::strlen(url)) != FVM_INVALID_ARGUMENT)
    {
        result = FVM_ERROR;
    }
    if (result == FVM_OK && request.ticket)
    {
        const unsigned int phase = grant ? FVM_AVM1_DATA_MEDIA_POLICY_URL : FVM_AVM1_DATA_FINAL_URL;
        result = fvm_avm1_data_update(movie.context, request.target, request.ticket, phase, url, std::strlen(url));
        if (result == FVM_OK)
        {
            const char changed[] = "https://another.test/fixture.flv";
            const FVM_Result duplicate = fvm_avm1_data_update(movie.context, request.target, request.ticket,
                FVM_AVM1_DATA_FINAL_URL, changed, sizeof(changed) - 1);
            result = duplicate == FVM_INVALID_ARGUMENT ? fvm_avm1_data_update(movie.context, request.target,
                request.ticket, FVM_AVM1_DATA_COMPLETE, VideoFile, sizeof(VideoFile)) : FVM_ERROR;
        }
    }
    if (result == FVM_OK && change_caller)
    {
        const char changed[] = "https://another.test/fixture.swf";
        result = fvm_movieclip_set_source(movie.context, movie.output.root, changed, sizeof(changed) - 1);
    }
    if (result == FVM_OK)
    {
        result = movie.poll();
    }
    if (result == FVM_OK)
    {
        result = movie.advance();
    }
    const bool access = (grant || same_domain) && !change_caller;
    const char *const expected[] = {"default false", request_policy ? "queued true" : "queued false",
        request_policy ? "current false" : "current true", access ? "picture ec0000" : "picture denied 2123 112233",
        "stale denied 2123 112233"};
    return movie.match(mode, expected, sizeof(expected) / sizeof(*expected), result);
}
}


/* EN: Run each policy state in both execution engines using the supplied Flex export.
 * RU: Проверить состояния допуска в обоих движках на указанном экспорте Flex. */
int main(int argc, char **argv)
{
    if (argc != 2)
    {
        return EXIT_FAILURE;
    }
    std::ifstream input(argv[1], std::ios::binary);
    const std::istreambuf_iterator<char> start(input);
    const Bytes image(start, (std::istreambuf_iterator<char>()));
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (!input || image.empty() || fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const FVM_ExecutionMode modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_JIT};
    bool passed = true;
    for (size_t i = 0; i < (fvm_jit_available() ? 2U : 1U); ++i)
    {
        const bool disabled = verify(runtime, modes[i], image, false, false, false, false);
        const bool rejected = verify(runtime, modes[i], image, true, false, false, false);
        const bool granted = verify(runtime, modes[i], image, true, true, false, false);
        const bool local = verify(runtime, modes[i], image, false, false, true, false);
        const bool foreign_caller = verify(runtime, modes[i], image, true, true, false, true);
        passed = passed && disabled && rejected && granted && local && foreign_caller;
    }
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}
