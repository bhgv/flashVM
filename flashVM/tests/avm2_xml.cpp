/* Copyright (c) 2026 bhgv
 * EN: Verify source-compiled E4X trace and native entries in SWF 9 playback.
 * RU: Проверить трассу E4X из исходника и машинные входы при SWF 9.
 */
#include "avm2_fixture.hpp"
#include "flashvm/execution_mode.h"
#include "flashvm/exception.h"
#include "../src/avm2/abc_ids.h"
#include "flashvm/jit.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;

const char *const Expected[] = {
    "children|2|2|true", "desc|2|A<&|B", "attr|\"&<|2|2", "methods|2|2|2|1",
    "serialized|true|true", "list|2|two|true|xml|XMLList", "cast|true|true|true|",
    "write|new\"<&|42|keep|true", "delete|true|true|0|0|2",
    "tree|true|true|1|-1|element", "deep|true|true|B|true|keep|local",
    "content|true|true|true|true|true|true|true|true", "text|3|one|two|three<|true|0",
    "childIndex|2|one|three<|skip|0|root",
    "xmlKey|number|0", "xmlKey|number|1", "xmlItem|one", "xmlItem|three<",
    "equals|true|false|true|true|true", "listEquals|true|false|true|true",
    "contains|true|true|false|false|true", "xml branch", "parse-error|1090"
}; /* Each row comes from the source-compiled XML movie. / Строки фильма с XML из исходника. */


/* EN: Build a SWF 9 script around one explicit checkfilter operand.
 * RU: Собрать скрипт SWF 9 с явным операндом checkfilter. */
Bytes checked_filter(bool xml)
{
    const unsigned char header[] = {16, 0, 46, 0, 1, 1, 1, 4};
    Bytes abc(header, header + sizeof(header));
    string(abc, "trace");
    string(abc, "XML");
    string(abc, "<item>text</item>");
    const unsigned char tables[] = {
        2, 0x16, 0, 1, 3, 0x07, 1, 1, 0x07, 1, 2, /* Public trace and XML QNames. */
        1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1          /* One script and body with no traits. */
    };
    abc.insert(abc.end(), tables, tables + sizeof(tables));
    const unsigned char accepted[] = {0x5d, 1, 0x5d, 2, 0x2c, 3, 0x4a, 2, 1, 0x78, 0x4f, 1, 1, 0x47};
    const unsigned char rejected[] = {0x24, 2, 0x78, 0x29, 0x47};
    body(abc, 0, 3, 1, 0, 1, xml ? accepted : rejected, xml ? sizeof(accepted) : sizeof(rejected));
    return movie(abc, 0);
}


/* EN: Check stack preservation for XML and the specific TypeError for a number in mode.
 * RU: Проверить неизменность стека для XML и точный TypeError для числа в режиме mode. */
bool filter_opcode(FVM_Runtime *runtime, FVM_ExecutionMode mode, bool xml)
{
    const Bytes image = checked_filter(xml);
    FVM_Context *context = 0;
    if (fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    Trace output;
    const FVM_Result ready = fvm_execution_set_mode(context, mode, 0);
    const FVM_Result result = ready == FVM_OK ? first_frame(image, output, context) : ready;
    FVM_Value exception, error_id;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    const bool passed = (xml ? result == FVM_OK && output.lines.size() == 1 && output.lines[0] == "text" :
        result == FVM_EXCEPTION && fvm_exception_get(context, &exception) == FVM_OK &&
        exception.type == FVM_VALUE_OBJECT &&
        fvm_object_get(context, exception.object, "errorID", &error_id) == FVM_OK &&
        error_id.type == FVM_VALUE_NUMBER && error_id.number == FVM_AVM2_XML_FILTER_TYPE_ERROR) &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (native ? stats.native_entries && !stats.interpreter_entries && !stats.fallbacks :
                  !stats.native_entries && stats.interpreter_entries);
    if (!passed)
    {
        std::fprintf(stderr, "checkfilter %s in mode %d returned %d\n", xml ? "XML" : "Number", mode, result);
    }
    fvm_context_destroy(context);
    return passed;
}


/* EN: Run image in an isolated context and require the selected execution engine.
 * RU: Запустить image в отдельном контексте с проверкой выбранного режима. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image)
{
    FVM_Context *context = 0;
    if (image.empty() || fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    Trace output;
    FVM_Result result = fvm_execution_set_mode(context, mode, 0);
    if (result == FVM_OK)
    {
        result = first_frame(image, output, context);
    }
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    const bool passed = result == FVM_OK &&
        output.lines == std::vector<std::string>(Expected, Expected + sizeof(Expected) / sizeof(*Expected)) &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (native ? stats.native_entries && !stats.interpreter_entries && !stats.fallbacks :
                  !stats.native_entries && stats.interpreter_entries);
    if (passed)
    {
        std::printf("AVM2 XML mode %d on %s, %lu native entries\n", mode, fvm_jit_backend_name(), stats.native_entries);
    }
    else
    {
        std::fprintf(stderr, "AVM2 XML mode %d returned %d\n", mode, result);
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return passed;
}
}


/* EN: Read both Flex optimization variants supplied by the fixture build.
 * RU: Прочитать варианты оптимизации Flex, подготовленные сборкой теста. */
int main(int argc, char **argv)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    bool passed = filter_opcode(runtime, FVM_EXECUTION_INTERPRETER, true) &&
        filter_opcode(runtime, FVM_EXECUTION_INTERPRETER, false) &&
        filter_opcode(runtime, FVM_EXECUTION_JIT, true) && filter_opcode(runtime, FVM_EXECUTION_JIT, false);
    for (int i = 1; i < argc && passed; ++i)
    {
        std::ifstream input(argv[i], std::ios::binary);
        const Bytes image((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
        passed = verify(runtime, FVM_EXECUTION_INTERPRETER, image) && verify(runtime, FVM_EXECUTION_JIT, image);
    }
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}
