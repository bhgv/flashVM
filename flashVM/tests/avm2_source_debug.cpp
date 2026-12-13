/* Copyright (c) 2026 bhgv
 * EN: Step through authored ABC and inspect registers and exception frames in both engines.
 * RU: Выполнить шаги по исходнику ABC и проверить регистры и кадры исключения в обоих режимах.
 */
#include "avm2_fixture.hpp"
#include "../../common/debug/abc_source.h"
#include "../ports/thread_port.h"
#include "../src/core/movie_debug/player_preview_debug_state.hpp"
#include "../src/core/object_root_scope.hpp"
#include "flashvm/crash.h"
#include "flashvm/debug.h"
#include "flashvm/execution_mode.h"
#include "flashvm/jit.h"
#include "flashvm/source_debug.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;

struct Probe
{
    unsigned stops;          /* Number of acknowledged debugger callbacks. */
    FVM_CrashEngine engine;  /* Exact engine expected while stopped. */
    bool scalar;             /* FIR output uses its own source path and lines. */
    std::string source;      /* Counted Flex debugfile path copied on the first mapped stop. */
};


/* EN: Inspect a register value without running script or getters.
 * RU: Прочитать значение регистра без выполнения скрипта или геттеров. */
bool number(FVM_Context *context, unsigned int slot, double expected)
{
    FVM_Value value;
    return fvm_crash_register(context, 0, slot, &value) == FVM_OK &&
        value.type == FVM_VALUE_NUMBER && value.number == expected;
}


/* EN: Read an ABC slot name and its actual value from a stopped frame.
 * RU: Прочитать имя слота ABC и его текущее значение из остановленного кадра. */
bool named_number(FVM_Context *context, size_t frame, size_t index, const char *label, double number)
{
    const char *name = 0;
    size_t size = 0;
    FVM_Value value;
    return fvm_crash_local(context, frame, index, &name, &size, &value) == FVM_OK &&
        std::string(name, size) == label && value.type == FVM_VALUE_NUMBER && value.number == number;
}


/* EN: Inspect the constructor's named register at the saved caller PC.
 * RU: Прочитать именованный регистр конструктора по сохранённому адресу вызывающего кадра. */
bool named_caller(FVM_Context *context)
{
    FVM_DebugFrame caller;
    FVM_Value value;
    const char *name = 0;
    size_t size = 0;
    return fvm_debug_frame_at(context, 1, &caller) == FVM_OK &&
        fvm_crash_local(context, 1, 0, &name, &size, &value) == FVM_OK && std::string(name, size) == "value" &&
        fvm_debug_register_name(context, caller.bytecode, caller.bytecode_size, caller.offset, 1, &name, &size) == FVM_OK &&
        std::string(name, size) == "value";
}


/* EN: Check line and action reentry, then let the guest raise its final exception.
 * RU: Проверить переходы по строкам и инструкциям и дать гостю выбросить итоговое исключение. */
FVM_Result stop(FVM_Context *context, const FVM_DebugBreakpoint *point, void *data)
{
    Probe &probe = *static_cast<Probe *>(data);
    FVM_DebugFrame frame;
    if (fvm_debug_frame_at(context, 0, &frame) != FVM_OK || frame.engine != probe.engine ||
        frame.offset != point->offset || frame.offset >= frame.bytecode_size ||
        (probe.engine == FVM_CRASH_ENGINE_JIT && !frame.machine_code_size))
    {
        return FVM_ERROR;
    }
    if (!point->line && !probe.stops)
    {
        return fvm_debug_step_source(context, 0);
    }
    FVM_DebugSourcePosition source;
    if (fvm_debug_current_source(context, &source) != FVM_OK || source.line != point->line ||
        source.line_text || std::string(source.source, source.source_size) != point->source)
    {
        return FVM_ERROR;
    }
    ++probe.stops;
    const unsigned long line = point->line;
    const unsigned char opcode = static_cast<const unsigned char *>(frame.bytecode)[frame.offset];
    if (probe.scalar)
    {
        if (probe.stops == 1 && line == 3 && !std::strcmp(point->source, FVM_ABC_IDE_SOURCE))
        {
            return fvm_debug_set_abc_source_breakpoint(context, point->source, 5, 1);
        }
        if (probe.stops <= 7 && line == 5 && opcode == 0xf0)
        {
            return probe.stops == 7 ? fvm_debug_set_abc_source_breakpoint(context, point->source, 102, 1) : FVM_OK;
        }
        return probe.stops <= 10 && line == 102 && opcode == 0xf0 ? FVM_OK : FVM_ERROR;
    }
    if (probe.stops == 1 && std::strstr(point->source, "DebugMovie.as"))
    {
        probe.source = point->source;
        return fvm_debug_set_abc_source_breakpoint(context, probe.source.c_str(), 13, 1);
    }
    if (probe.source != point->source)
    {
        return FVM_ERROR;
    }
    if (probe.stops == 2 && line == 13 && opcode == 0xf0)
    {
        return fvm_debug_step_source(context, 0);
    }
    if (probe.stops == 3 && line == 18 && number(context, 1, 6))
    {
        FVM_DebugFrame caller;
        if (fvm_debug_frame_at(context, 1, &caller) == FVM_OK &&
            std::strstr(caller.function, "DebugMovie") && std::strstr(point->function, "inspect"))
        {
            return fvm_debug_set_abc_source_breakpoint(context, probe.source.c_str(), 21, 1);
        }
    }
    if (probe.stops == 4 && line == 21 && opcode == 0xf0 && number(context, 2, 12))
    {
        const char *label = 0;
        size_t size = 0;
        if (named_number(context, 0, 0, "input", 6) && named_number(context, 0, 1, "doubled", 12) &&
            named_caller(context) &&
            fvm_debug_register_name(context, frame.bytecode, frame.bytecode_size, frame.offset, 2, &label, &size) == FVM_OK &&
            std::string(label, size) == "doubled")
        {
            return fvm_debug_step_source(context, 1);
        }
        std::fprintf(stderr, "Named ABC registers unavailable at %lu\n", line);
        return FVM_ERROR;
    }
    if (probe.stops == 5 && line == 13 && opcode != 0xf0)
    {
        return fvm_debug_step_source(context, 1);
    }
    if (probe.stops == 6 && line == 14 && named_number(context, 0, 0, "value", 12))
    {
        return fvm_debug_next_action(context);
    }
    if (probe.stops == 7 && line == 14 && opcode != 0xf0)
    {
        return FVM_OK;
    }
    std::fprintf(stderr, "Unexpected stop %u on %s:%lu at %lu (%s)\n",
        probe.stops, point->source, line, point->offset, point->function);
    return FVM_ERROR;
}


/* EN: Verify that the postmortem retains the exception and the suspended caller.
 * RU: Проверить, что отчёт содержит исключение и приостановленный вызывающий кадр. */
bool failure(FVM_Context *context, const Probe &probe)
{
    FVM_CrashFrame top, caller;
    FVM_CrashEngine engine;
    return fvm_crash_frame(context, 0, &top) == FVM_OK && fvm_crash_frame(context, 1, &caller) == FVM_OK &&
        fvm_crash_frame_engine(context, 0, &engine) == FVM_OK && engine == probe.engine &&
        top.line == 26 && caller.line == 15 && std::string(top.source, top.source_size) == probe.source &&
        std::string(caller.source, caller.source_size) == probe.source &&
        top.offset < top.bytecode_size && static_cast<const unsigned char *>(top.bytecode)[top.offset] == 3;
}


/* EN: Run one independently built film in the selected execution mode.
 * RU: Запустить один независимо собранный фильм в выбранном режиме исполнения. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image, bool scalar)
{
    FVM_Context *context = 0;
    if (image.empty() || fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    Probe probe = {0, mode == FVM_EXECUTION_JIT && fvm_jit_available() ?
        FVM_CRASH_ENGINE_JIT : FVM_CRASH_ENGINE_INTERPRETER, scalar, std::string()};
    Trace output;
    const bool ready = fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_crash_configure(context, FVM_CRASH_BACKTRACE, 0, 0, 0) == FVM_OK &&
        fvm_debug_set_breakpoint_handler(context, stop, &probe) == FVM_OK &&
        fvm_debug_step_action(context) == FVM_OK;
    const FVM_Result result = ready ? first_frame(image, output, context) : FVM_ERROR;
    const char *const scalar_trace[] = {
        "49", "6", "42", "57", "2", "57", "6", "62", "11",
        "24", "4", "false", "true", "false", "false", "8", "8", "7", "7", "6", "5", "4", "3",
        "12", "13", "9", "1", "0", "3", "-Infinity", "false", "true",
        "4", "3", "4", "14", "24", "3", "2"
    };
    const bool passed = scalar ? result == FVM_OK && probe.stops == 10 &&
        output.lines == std::vector<std::string>(scalar_trace, scalar_trace + sizeof(scalar_trace) / sizeof(*scalar_trace)) :
        result == FVM_EXCEPTION && probe.stops == 7 && output.lines.size() == 1 &&
        output.lines[0] == "debug 12" && failure(context, probe);
    std::printf("ABC source %s mode %d on %s, %u stops, result %d, %s\n",
        scalar ? "Coco/R" : "Flex", mode, fvm_jit_backend_name(), probe.stops, result, passed ? "PASS" : "FAIL");
    fvm_context_destroy(context);
    return passed;
}


/* EN: Break on the first E4X predicate and step at source level in the linked movie.
 * RU: Остановиться на первом предикате E4X и сделать шаг по строкам связанного фильма. */
FVM_Result filter_stop(FVM_Context *context, const FVM_DebugBreakpoint *point, void *data)
{
    Probe &probe = *static_cast<Probe *>(data);
    FVM_DebugFrame frame;
    if (fvm_debug_frame_at(context, 0, &frame) != FVM_OK || frame.engine != probe.engine ||
        (probe.engine == FVM_CRASH_ENGINE_JIT && !frame.machine_code_size))
    {
        return FVM_ERROR;
    }
    if (!probe.stops && (!point->line || !std::strstr(point->source, "FilterProject.as")))
    {
        return fvm_debug_step_source(context, 0);
    }
    if (!probe.stops)
    {
        probe.source = point->source;
        ++probe.stops;
        return fvm_debug_set_abc_source_breakpoint(context, probe.source.c_str(), 15, 1);
    }
    if (probe.stops == 1 && point->line == 15 && probe.source == point->source)
    {
        ++probe.stops;
        const FVM_Result removed = fvm_debug_set_abc_source_breakpoint(context, probe.source.c_str(), 15, 0);
        return removed == FVM_OK ? fvm_debug_step_source(context, 1) : removed;
    }
    if (probe.stops == 2 && point->line == 16 && probe.source == point->source)
    {
        ++probe.stops;
        return FVM_OK;
    }
    std::fprintf(stderr, "Unexpected E4X source stop %u on %s:%lu\n", probe.stops, point->source, point->line);
    return FVM_ERROR;
}


/* EN: Run the linked movie to completion with source breakpoints active.
 * RU: Выполнить связанный фильм до конца с точками останова по исходнику. */
bool verify_filter(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image)
{
    FVM_Context *context = 0;
    if (image.empty() || fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    Probe probe = {0, mode == FVM_EXECUTION_JIT && fvm_jit_available() ?
        FVM_CRASH_ENGINE_JIT : FVM_CRASH_ENGINE_INTERPRETER, false, std::string()};
    Trace output;
    const bool ready = fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_debug_set_breakpoint_handler(context, filter_stop, &probe) == FVM_OK &&
        fvm_debug_step_action(context) == FVM_OK;
    const FVM_Result result = ready ? first_frame(image, output, context) : FVM_ERROR;
    const bool passed = result == FVM_OK && probe.stops == 3 && output.lines.size() == 6 &&
        output.lines[0] == "filter|2|b|d|true|true";
    std::printf("ABC E4X source mode %d on %s, %u stops, result %d, %s\n",
        mode, fvm_jit_backend_name(), probe.stops, result, passed ? "PASS" : "FAIL");
    fvm_context_destroy(context);
    return passed;
}


/* EN: Await one copied preview mailbox field without touching the guest heap.
 * RU: Дождаться одного скопированного поля предпросмотра, не обращаясь к куче гостя. */
bool await(FVM_Context *context, FVM_Object *guest, const char *name, double expected)
{
    for (unsigned int attempt = 0; attempt < 3000; ++attempt)
    {
        FVM_Value result, value;
        if (fvm_object_call(context, guest, "tick", 0, 0, &result) != FVM_OK || !result.boolean)
        {
            return false;
        }
        if (fvm_object_get(context, guest, name, &value) == FVM_OK &&
            value.type == FVM_VALUE_NUMBER && value.number == expected)
        {
            return true;
        }
        fvm_port_thread_sleep_us(1000);
    }
    return false;
}


/* EN: Encode one borrowed movie or source index for the preview entry.
 * RU: Закодировать ролик или индекс исходников для входа в просмотр. */
std::string hex_bytes(const Bytes &bytes)
{
    static const char digits[] = "0123456789abcdef"; /* Hex digits. */
    std::string hex;
    hex.reserve(bytes.size() * 2);
    for (size_t i = 0; i < bytes.size(); ++i)
    {
        hex += digits[bytes[i] >> 4];
        hex += digits[bytes[i] & 15];
    }
    return hex;
}


/* EN: Control the current stop, accepting only the matching snapshot token.
 * RU: Управлять остановкой с подтверждением токена текущего снимка. */
bool resume(FVM_Context *context, FVM_Object *guest, MovieCommand command)
{
    FVM_Value args[2], result;
    fvm_value_number(&args[0], command);
    return fvm_object_get(context, guest, "debugStop", &args[1]) == FVM_OK &&
        fvm_object_call(context, guest, "control", 2, args, &result) == FVM_OK && result.boolean;
}


/* EN: Select the source path exercised by a native project preview.
 * RU: Выбрать путь по исходникам проекта в окне предпросмотра. */
enum ProjectKind
{
    SourceProject,    /* Native project with authored sources. */
    SwcProject,       /* Native entry and Flex package function. */
    InheritedProject  /* Authored virtual method from another source. */
};

/* EN: Step from the constructor into the optional instance method and through
 * the two library source units. Borrow the IDE guest handle throughout.
 * RU: Войти из конструктора в метод, если он задан, затем в два исходника
 * библиотек. Указатель гостя IDE заимствуется. */
bool project_points(FVM_Context *context, FVM_Object *guest, unsigned entry_line,
    unsigned member_line, ProjectKind kind)
{
    FVM_Value args[3], result, status, snapshot;
    const unsigned start_unit = kind == InheritedProject ? 3 : 1;
    if (!await(context, guest, "debugUnit", start_unit) || !await(context, guest, "debugLine", entry_line))
    {
        return false;
    }
    if (member_line && (!resume(context, guest, MovieSourceStep) ||
        !await(context, guest, "debugUnit", 1) || !await(context, guest, "debugLine", member_line) ||
        fvm_object_get(context, guest, "debugText", &snapshot) != FVM_OK ||
        snapshot.type != FVM_VALUE_STRING || !std::strstr(snapshot.string, "offset")))
    {
        return false;
    }
    const unsigned call_line = kind == SwcProject ? 11 : kind == InheritedProject ? 14 : 10;
    fvm_value_number(&args[0], 2);
    fvm_value_number(&args[1], call_line);
    fvm_value_number(&args[2], 1);
    if (!(fvm_object_call(context, guest, "point", 3, args, &result) == FVM_OK && result.boolean &&
        await(context, guest, "debugPointAck", 1) &&
        fvm_object_get(context, guest, "debugPointStatus", &status) == FVM_OK && status.number == FVM_OK &&
        resume(context, guest, MovieContinue) && await(context, guest, "debugUnit", 2) &&
        await(context, guest, "debugLine", call_line) && resume(context, guest, MovieSourceStep)))
    {
        return false;
    }
    if (kind == SwcProject)
    {
        /* Flex marks the initializer, returns to the call site and enters unitPrice. */
        return await(context, guest, "debugLine", 4) && resume(context, guest, MovieSourceStep) &&
            await(context, guest, "debugLine", call_line) && resume(context, guest, MovieSourceStep) &&
            await(context, guest, "debugLine", 6) &&
            fvm_object_get(context, guest, "debugText", &snapshot) == FVM_OK &&
            snapshot.type == FVM_VALUE_STRING && std::strstr(snapshot.string, "unitPrice.as");
    }
    const unsigned target = kind == InheritedProject ? 4 : 3;
    return await(context, guest, "debugUnit", target) &&
        await(context, guest, "debugLine", kind == InheritedProject ? 11 : 8) &&
        fvm_object_get(context, guest, "debugText", &snapshot) == FVM_OK &&
        snapshot.type == FVM_VALUE_STRING &&
        std::strstr(snapshot.string, kind == InheritedProject ? "shop.quote" : "measures.unitPrice");
}


/* EN: Use the IDE's native guest entry with embedded source and a queued line point.
 * RU: Запустить штатного гостя IDE со встроенным исходником и точкой на строке. */
bool preview(FVM_Context *context, const Bytes &image, const Bytes *project = 0,
    unsigned entry_line = 0, unsigned member_line = 0, ProjectKind kind = SourceProject)
{
    FVM_Object *input = 0;
    if (fvm_object_create(context, &input) != FVM_OK)
    {
        return false;
    }
    FVM_ObjectRootScope input_root(context, input);
    if (fvm_paired_debug_movie_install(context, input) != FVM_OK)
    {
        return false;
    }
    const std::string hex = hex_bytes(image);
    const std::string symbols = project ? hex_bytes(*project) : std::string();
    FVM_Value args[4], handle, result, status;
    fvm_value_string(&args[0], hex.c_str());
    fvm_value_number(&args[1], 24);
    fvm_value_string(&args[2], symbols.c_str());
    fvm_value_boolean(&args[3], 1);
    if (fvm_object_call(context, input, "openMovieDebug", 4, args, &handle) != FVM_OK ||
        handle.type != FVM_VALUE_OBJECT)
    {
        return false;
    }
    FVM_Object *guest = handle.object;
    FVM_ObjectRootScope guest_root(context, guest);
    if (project)
    {
        const bool passed = project_points(context, guest, entry_line, member_line, kind);
        return fvm_object_call(context, guest, "close", 0, 0, &result) == FVM_OK && passed;
    }
    fvm_value_number(&args[0], 1);
    fvm_value_number(&args[1], 5);
    fvm_value_number(&args[2], 1);
    bool passed = await(context, guest, "debugLine", 3) && await(context, guest, "debugUnit", 1) &&
        fvm_object_call(context, guest, "point", 3, args, &result) == FVM_OK && result.boolean &&
        await(context, guest, "debugPointAck", 1) &&
        fvm_object_get(context, guest, "debugPointStatus", &status) == FVM_OK && status.number == FVM_OK &&
        resume(context, guest, MovieContinue) && await(context, guest, "debugLine", 5) &&
        await(context, guest, "debugUnit", 1);
    return fvm_object_call(context, guest, "close", 0, 0, &result) == FVM_OK && passed;
}
/* EN: Load the two borrowed paths for the compiled native project acceptance.
 * RU: Загрузить ролик и карту, собранные нативным проектом для проверки. */
bool project_preview(FVM_Runtime *runtime, const char *swf, const char *index,
    unsigned entry_line, unsigned member_line, ProjectKind kind)
{
    std::ifstream movie(swf, std::ios::binary), sources(index, std::ios::binary);
    const Bytes image((std::istreambuf_iterator<char>(movie)), std::istreambuf_iterator<char>());
    const Bytes symbols((std::istreambuf_iterator<char>(sources)), std::istreambuf_iterator<char>());
    const FVM_ExecutionMode modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_JIT};
    bool passed = !image.empty() && !symbols.empty();
    for (size_t i = 0; passed && i < sizeof(modes) / sizeof(*modes); ++i)
    {
        FVM_Context *context = 0;
        passed = fvm_context_create(runtime, &context) == FVM_OK &&
            fvm_execution_set_mode(context, modes[i], 0) == FVM_OK &&
            preview(context, image, &symbols, entry_line, member_line, kind);
        std::printf("Dis IDE linked ABC preview mode %d on %s, %s\n", modes[i], fvm_jit_backend_name(),
            passed ? "PASS" : "FAIL");
        fvm_context_destroy(context);
    }
    return passed;
}
}


/* EN: Read a Flex debug SWF and a marked SWF produced by DisVM.
 * RU: Прочитать отладочный SWF Flex и размеченный SWF из DisVM. */
int main(int argc, char **argv)
{
    if (argc < 3 || argc > 5)
    {
        return argc == 1 ? 77 : EXIT_FAILURE;
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const bool document = !std::strcmp(argv[1], "--document");
    const bool swc = !std::strcmp(argv[1], "--swc");
    const bool inherited = !std::strcmp(argv[1], "--inheritance");
    const bool members = swc || !std::strcmp(argv[1], "--members");
    if (argc == 4 && (inherited || members || document || !std::strcmp(argv[1], "--project")))
    {
        const unsigned entry_line = inherited ? 18 : members ? 16 : document ? 15 : 6;
        const ProjectKind kind = inherited ? InheritedProject : swc ? SwcProject : SourceProject;
        const unsigned member_line = swc ? 42 : members ? 50 : 0;
        const bool passed = project_preview(runtime, argv[2], argv[3], entry_line, member_line, kind);
        fvm_runtime_destroy(runtime);
        return passed ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    bool passed = true;
    for (int i = 1; i < argc; ++i)
    {
        std::ifstream input(argv[i], std::ios::binary);
        const Bytes image((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
        if (i > 2)
        {
            const bool interpreted = verify_filter(runtime, FVM_EXECUTION_INTERPRETER, image);
            passed = verify_filter(runtime, FVM_EXECUTION_JIT, image) && interpreted && passed;
            continue;
        }
        const bool interpreted = verify(runtime, FVM_EXECUTION_INTERPRETER, image, i == 2);
        passed = verify(runtime, FVM_EXECUTION_JIT, image, i == 2) && interpreted && passed;
        if (i == 2)
        {
            FVM_Context *context = 0;
            const bool attached = fvm_context_create(runtime, &context) == FVM_OK && preview(context, image);
            std::printf("Dis IDE native ABC preview on %s, %s\n", fvm_jit_backend_name(), attached ? "PASS" : "FAIL");
            fvm_context_destroy(context);
            passed = attached && passed;
        }
    }
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}
