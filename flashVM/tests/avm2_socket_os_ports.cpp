/* Copyright (c) 2026 bhgv
 * EN: Drive an authored Player 9 Socket over a loopback fixture in both execution modes.
 * RU: Проверить авторский Socket Player 9 на локальном соединении в обоих режимах.
 */
#include "avm2_fixture.hpp"
#include "flashvm/avm1_connections.h"
#include "flashvm/execution_mode.h"
#include "flashvm/jit.h"
#include "../src/render/movie_raster.h"
#include "thread_port.h"
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;

struct Policy
{
    unsigned int port; /* Port selected by the loopback test server. */
    unsigned int attempts; /* Number of authorization checks from the owner. */
    bool allow; /* Permit only the expected loopback endpoint. */
};


/* EN: Authorize only the designated listener, and count the query.
 * RU: Разрешить только выбранный локальный адрес и посчитать запрос. */
int permit(void *opaque, const char *, const char *host, unsigned int port)
{
    Policy &policy = *static_cast<Policy *>(opaque);
    ++policy.attempts;
    return policy.allow && port == policy.port && std::strcmp(host, "127.0.0.1") == 0;
}


/* EN: Drive one accepted or denied attempt on the owner thread.
 * RU: Обслужить одну разрешённую или запрещённую попытку в потоке-владельце. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image, unsigned int port, bool allow, bool xml)
{
    FVM_Context *context = 0;
    if (image.empty() || fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    Policy policy = {port, 0, allow};
    Trace trace_output;
    FVM_Result status = fvm_avm1_set_xml_socket_policy(context, permit, &policy);
    if (status == FVM_OK)
    {
        status = fvm_execution_set_mode(context, mode, 0);
    }
    if (status == FVM_OK)
    {
        status = first_frame(image, trace_output, context);
    }
    const char *const exchange[] = {
        "socket-connect|true|true|littleEndian|0", "socket-prefix|true|1|2030",
        "socket-numbers|false|-17|254|-301|22819|-123456|f0123456|-1.25|0.125",
        "socket-data|OK|1|65|Да|85|160|0|177", "socket-amf|79|9.5|0|0"
    }; /* Exact values from the host's independently encoded response. */
    std::vector<std::string> expected(1, "socket-idle|false|0|bigEndian|3|2002|2002|2002");
    if (allow)
    {
        expected.insert(expected.end(), exchange, exchange + sizeof(exchange) / sizeof(*exchange));
        expected.push_back("socket-local-close|false|0|2002|2002|2002");
        expected.insert(expected.end(), exchange, exchange + sizeof(exchange) / sizeof(*exchange));
        expected.push_back("socket-close|true|false");
    }
    else
    {
        expected.push_back("socket-denied|true|false");
    }
    if (xml)
    {
        const char *const frames[] = {"xml-idle false 2002", "xml-connect 1 true true",
            "xml-data first true true true", "xml-data second true true true", "xml-local-close false",
            "xml-connect 2 true true", "xml-data first true true true", "xml-data second true true true",
            "xml-closed true false"};
        expected.assign(frames, frames + (allow ? sizeof(frames) / sizeof(*frames) : 1));
        if (!allow)
        {
            expected.push_back("xml-denied true false");
        }
    }
    int pending = 1;
    for (size_t step = 0; status == FVM_OK && pending &&
         trace_output.lines.size() < expected.size() && step < 3000; ++step)
    {
        status = fvm_avm1_poll_connections(context, &pending);
        if (pending)
        {
            fvm_port_thread_sleep_us(1000);
        }
    }
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool passed = status == FVM_OK && trace_output.lines == expected && policy.attempts == (allow ? 2U : 1U) &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (mode == FVM_EXECUTION_JIT ? stats.native_entries && !stats.interpreter_entries && !stats.fallbacks :
                                    !stats.native_entries && stats.interpreter_entries);
    if (!passed)
    {
        std::fprintf(stderr, "Socket mode %d allow %d failed with %d\n", mode, allow, status);
        for (size_t i = 0; i < trace_output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", trace_output.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return passed;
}
/* EN: Confirm the same outline on immediate and recorded frame presentation.
 * RU: Сверить границу обновления в прямом выводе и в записи кадра. */
bool verify_outline(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image)
{
    FVM_Context *context = 0;
    if (image.empty() || fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    Trace trace_output;
    FVM_Result status = fvm_execution_set_mode(context, mode, 0);
    if (status == FVM_OK)
    {
        status = first_frame(image, trace_output, context);
    }
    unsigned char direct[16 * 16 * 4] = {0};
    unsigned char replayed[sizeof(direct)] = {0};
    FVM_RasterSurface target = {direct, 16, 16, 16 * 4};
    const FVM_Affine view = {1, 0, 0, 1, 0, 0};
    const FVM_RasterColor background = {0, 0, 0, 0};
    FVM_MovieRaster *capture = 0;
    if (status == FVM_OK)
    {
        status = fvm_movieclip_render_view(context, trace_output.root, &target, &view);
    }
    if (status == FVM_OK)
    {
        status = fvm_movie_raster_capture(context, trace_output.root, &view, 16, 16, background, &capture);
    }
    if (status == FVM_OK)
    {
        target.pixels = replayed;
        status = fvm_movie_raster_draw(capture, &target);
    }
    const unsigned char expected[] = {0x33, 0xaa, 0xcc, 0xff};
    const bool passed = status == FVM_OK && trace_output.lines.size() == 2 &&
        trace_output.lines[0] == "weak-method|retained|probe" && trace_output.lines[1] == "weak-removed|false" &&
        std::memcmp(direct + 8 * 4, expected, 4) == 0 &&
        std::memcmp(replayed + 8 * 4, expected, 4) == 0 &&
        direct[(8 * 16 + 8) * 4 + 3] == 0 && replayed[(8 * 16 + 8) * 4 + 3] == 0;
    if (!passed)
    {
        std::fprintf(stderr, "Outline mode %d status %d, pixel %02x%02x%02x%02x\n",
            mode, status, direct[32], direct[33], direct[34], direct[35]);
        for (size_t i = 0; i < trace_output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", trace_output.lines[i].c_str());
        }
    }
    if (capture)
    {
        fvm_movie_raster_destroy(capture);
    }
    fvm_context_destroy(context);
    return passed;
}
}


/* EN: Load the source-built SWF and exercise both host policy outcomes on the owner.
 * RU: Загрузить собранный SWF и проверить оба решения политики в потоке владельца. */
int main(int argc, char **argv)
{
    if (argc == 2 && !std::strcmp(argv[1], "--modes"))
    {
        std::printf("%d\n", fvm_jit_available() ? 2 : 1);
        return 0;
    }
    const bool xml = argc == 4 && std::strcmp(argv[3], "--xml") == 0;
    if (argc != 3 && !xml)
    {
        return 77;
    }
    const bool redraw = std::strcmp(argv[2], "redraw") == 0;
    const unsigned long port = redraw ? 0 : std::strtoul(argv[2], 0, 10);
    if (!redraw && (!port || port > 65535))
    {
        return 2;
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    std::ifstream file(argv[1], std::ios::binary);
    const std::istreambuf_iterator<char> start(file);
    const Bytes image(start, (std::istreambuf_iterator<char>()));
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return 1;
    }
    const FVM_ExecutionMode modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_JIT};
    bool passed = true;
    for (size_t i = 0; i < sizeof(modes) / sizeof(*modes) && (i == 0 || fvm_jit_available()); ++i)
    {
        const bool outcome = redraw ? verify_outline(runtime, modes[i], image) :
            verify(runtime, modes[i], image, port, false, xml) && verify(runtime, modes[i], image, port, true, xml);
        passed = outcome && passed;
    }
    fvm_runtime_destroy(runtime);
    if (passed)
    {
        std::printf("AVM2 %s passed on %s\n", redraw ? "weak callbacks and redraw" :
            xml ? "XMLSocket policy and text exchange" : "Socket policy and byte exchange",
            fvm_jit_backend_name());
    }
    return passed ? 0 : 1;
}
