/* Copyright (c) 2026 bhgv
 * EN: Verify typed remote synchronization with independent RTMP message bodies.
 * RU: Проверить типизированную синхронизацию по независимым сообщениям RTMP.
 */
#include "player9_movie.hpp"
#include "flashvm/avm1_data.h"
#include "flashvm/avm1_rtmp.h"
#include "flashvm/jit.h"
#include <cstdlib>
#include <fstream>
#include <iterator>


namespace
{
using namespace avm2_test;

const char Endpoint[] = "rtmp://127.0.0.1:19350/live";
const char Name[] = "\0\x07" "fixture";
const char Persistent[] = "\0\0\0\x02\0\0\0\0";
const char Initial[] = "\x0b\0\0\0\0" "\x08\0\0\0\0"
    "\x04\0\0\0\x11" "\0\x06" "remote" "\0\x40\x1c\0\0\0\0\0\0";
const char Invalid[] = "\x0b\0\0\0\0"
    "\x04\0\0\0\x08" "\0\x05" "decoy" "\x05" "\x04\0\0\0\x01";
const char Acknowledge[] = "\x05\0\0\0\x07" "\0\x05" "local";
const char Finish[] = "\x06\0\0\0\x10" "\x02\0\x06" "finish" "\x11\x06\x09" "done";
const char Use[] = "\x01\0\0\0\0";
const char Change[] = "\x03\0\0\0\x10" "\0\x05" "local" "\0\x40\x22\0\0\0\0\0\0";
const char Ready[] = "\x06\0\0\0\x0d" "\x02\0\x05" "ready" "\x11\x06\x05" "ok";
const char Timed[] = "\x03\0\0\0\x0a" "\0\x05" "timed" "\x11\x04\x04";
const char Release[] = "\x02\0\0\0\0";
const char After[] = "\x02\0\x0b" "afterShared" "\0\0\0\0\0\0\0\0\0\x05"
    "\0\x40\x22\0\0\0\0\0\0";


/* EN: Build a persistent object header with a one-byte fixture revision.
 * RU: Собрать заголовок постоянного объекта с однобайтовой тестовой версией. */
template <size_t N>
std::string packet(unsigned char version, const char (&event)[N])
{
    std::string result(Name, sizeof(Name) - 1);
    result.append(3, '\0');
    result.push_back(static_cast<char>(version));
    result.append(Persistent, sizeof(Persistent) - 1);
    result.append(event, N - 1);
    return result;
}


struct Transport
{
    unsigned long session;          /* Application ticket assigned by the VM. */
    std::vector<std::string> writes; /* Commands accepted by the host. */
    std::string call;               /* Final command after leaving the subscription. */
};


/* EN: Capture the sole application's outgoing commands for byte comparison.
 * RU: Собрать исходящие команды единственного приложения для сверки байтов. */
FVM_Result transport(const FVM_AVM1RTMPRequest *request, void *userdata)
{
    Transport &host = *static_cast<Transport *>(userdata);
    if (request->operation == FVM_AVM1_RTMP_CONNECT && !host.session && request->session && !request->play &&
        std::string(request->name, request->size) == Endpoint)
    {
        host.session = request->session;
        return FVM_OK;
    }
    if (!host.session || request->session != host.session || request->play)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (request->operation == FVM_AVM1_RTMP_SEND_SHARED)
    {
        host.writes.push_back(std::string(request->name, request->size));
        return FVM_OK;
    }
    if (request->operation == FVM_AVM1_RTMP_CALL && host.call.empty())
    {
        host.call.assign(request->name, request->size);
        return FVM_OK;
    }
    return request->operation == FVM_AVM1_RTMP_CLOSE ? FVM_OK : FVM_INVALID_ARGUMENT;
}


/* EN: Deliver exactly one connection-scoped owner message.
 * RU: Доставить владельцу ровно одно сообщение приложения. */
FVM_Result recv(Movie &movie, const Transport &host, const std::string &bytes, bool flex = false)
{
    return fvm_avm1_rtmp_update(movie.context, host.session, 0, flex ? FVM_AVM1_RTMP_SHARED_FLEX : FVM_AVM1_RTMP_SHARED,
        bytes.data(), bytes.size());
}


/* EN: Verify staging, an automatic change, a client callback and explicit release.
 * RU: Проверить транзакцию, автоотправку, вызов клиента и завершение подписки. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image)
{
    Transport host = {};
    Movie movie;
    FVM_Result status = movie.load(runtime, mode, image, "remote-shared.swf");
    if (status == FVM_OK)
    {
        status = fvm_avm1_set_rtmp_transport(movie.context, transport, &host);
    }
    if (status == FVM_OK)
    {
        status = fvm_avm1_enable_local_rtmp(movie.context, movie.output.root);
    }
    if (status == FVM_OK)
    {
        status = movie.advance();
    }
    if (status == FVM_OK)
    {
        status = fvm_avm1_rtmp_update(movie.context, host.session, 0, FVM_AVM1_RTMP_OPENED, 0, 0);
    }
    if (status == FVM_OK && recv(movie, host, packet(1, Invalid)) != FVM_NOT_FOUND)
    {
        status = FVM_ERROR;
    }
    if (status == FVM_OK)
    {
        status = recv(movie, host, packet(1, Initial));
    }
    if (status == FVM_OK)
    {
        status = recv(movie, host, packet(2, Acknowledge));
    }
    if (status == FVM_OK)
    {
        status = movie.poll();
    }
    const std::string callback = '\0' + packet(3, Finish);
    if (status == FVM_OK)
    {
        status = recv(movie, host, callback, true);
    }
    const char *const traces[] = {"empty true", "initial 7 flushed", "accepted 9", "finished 9 true"};
    const std::string writes[] = {packet(0, Use), packet(1, Change), packet(1, Ready), packet(2, Timed), packet(3, Release)};
    const bool matched = movie.match(mode, traces, sizeof(traces) / sizeof(*traces), status);
    if (host.writes != std::vector<std::string>(writes, writes + sizeof(writes) / sizeof(*writes)) ||
        host.call != std::string(After, sizeof(After) - 1))
    {
        std::fprintf(stderr, "Unexpected SharedObject writes: %lu; final call bytes: %lu\n",
            static_cast<unsigned long>(host.writes.size()), static_cast<unsigned long>(host.call.size()));
        return false;
    }
    return matched && recv(movie, host, callback, true) == FVM_NOT_FOUND;
}
}


/* EN: Exercise both available execution modes with this Flex build.
 * RU: Проверить эту сборку Flex во всех доступных режимах исполнения. */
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
    const bool interpreted = verify(runtime, FVM_EXECUTION_INTERPRETER, image);
    const bool compiled = !fvm_jit_available() || verify(runtime, FVM_EXECUTION_JIT, image);
    fvm_runtime_destroy(runtime);
    return interpreted && compiled ? EXIT_SUCCESS : EXIT_FAILURE;
}
