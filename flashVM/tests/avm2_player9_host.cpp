/* Copyright (c) 2026 bhgv
 * EN: Drive positive Player 9 host service calls from a source-built SWF.
 * RU: Проверить успешные вызовы служб хоста Player 9 из SWF, собранного из исходника.
 */
#include "avm2_fixture.hpp"
#include "flashvm/avm1_file_reference.h"
#include "flashvm/keyboard.h"
#include "flashvm/execution_mode.h"
#include "flashvm/jit.h"
#include "flashvm/gc.h"
#include "flashvm/player9.h"
#include "flashvm/stage.h"
#include "../src/avm2/loader_state.hpp"
#include "../src/standard/base_state.hpp"
#include "../src/standard/array_generic.hpp"
#include "../src/standard/movieclip_storage.hpp"
#include "../src/swf/script_sound.h"
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;
using namespace fvm_movieclip_storage;


/* EN: Count callbacks and retain an independent host-side dialog/registry snapshot.
 * RU: Считать вызовы и хранить отдельное состояние диалога и реестра хоста. */
struct Host
{
    unsigned long operations; /* Bit mask of verified requests received. */
    unsigned int spooled;     /* Number of captured pages in this session. */
    bool action;              /* The fixture action is installed until removal. */
    bool dialog;              /* The dialog property has been set by the guest. */

    /* EN: Make an empty host. / RU: Создать пустое состояние хоста. */
    Host() : operations(0), spooled(0), action(false), dialog(false) {}
};


/* EN: Compare an entire counted string with a literal.
 * RU: Сравнить всю строку заданной длины с литералом. */
bool string_is(const FVM_Value &value, const char *text)
{
    const size_t size = std::strlen(text);
    return value.type == FVM_VALUE_STRING && fvm_value_string_size(&value) == size &&
        !std::memcmp(value.string, text, size);
}


/* EN: Return a mock printer's selected settings as the native callback result.
 * RU: Вернуть выбранные настройки тестового принтера через нативный результат. */
FVM_Result printer(FVM_Context *context, FVM_Value *out)
{
    FVM_Object *settings = 0;
    FVM_Result result = fvm_array_create_like(context, 0, 5, &settings, true);
    if (result == FVM_OK)
    {
        const double sizes[] = {841, 595, 800, 560};
        for (size_t i = 0; i < 4 && result == FVM_OK; ++i)
        {
            result = fvm_array_legacy_store_element(context, settings, i, number(sizes[i]));
        }
        FVM_Value orientation;
        fvm_value_string(&orientation, "portrait");
        if (result == FVM_OK)
        {
            result = fvm_array_legacy_store_element(context, settings, 4, orientation);
        }
        *out = object(settings);
    }
    return result;
}


/* [GC:] EN: Verify exact service flow and return host-owned data through out.
 * RU: Сверить точную последовательность службы и вернуть данные хоста через out. */
FVM_Result service(FVM_Context *context, FVM_Player9Operation operation, size_t count,
                   const FVM_Value *args, FVM_Value *out, void *userdata)
{
    Host &host = *static_cast<Host *>(userdata);
    host.operations |= 1UL << operation;
    switch (operation)
    {
    case FVM_PLAYER9_PRINT_START:
        return !count && fvm_player9_set_callback(context, 0, 0) == FVM_ERROR ?
            printer(context, out) : FVM_INVALID_ARGUMENT;
    case FVM_PLAYER9_PRINT_PAGE:
        if (count != 5 || args[0].type != FVM_VALUE_OBJECT || args[1].type != FVM_VALUE_OBJECT ||
            (host.spooled ? args[2].type != FVM_VALUE_NULL || args[3].type != FVM_VALUE_NULL || args[4].number != 0 :
                args[2].type != FVM_VALUE_OBJECT || args[3].type != FVM_VALUE_OBJECT || args[4].number != 1))
        {
            return FVM_INVALID_ARGUMENT;
        }
        ++host.spooled;
        fvm_value_number(out, host.spooled);
        return FVM_OK;
    case FVM_PLAYER9_PRINT_SEND:
        return count == 2 && args[1].type == FVM_VALUE_OBJECT && host.spooled == 2 &&
            fvm_avm2::load_slot(args[1].object, 0).number == 1 && fvm_avm2::load_slot(args[1].object, 1).number == 2 ? FVM_OK : FVM_ERROR;
    case FVM_PLAYER9_TEXT_TABLE:
        return count == 4 && string_is(args[0], "Test") && string_is(args[1], "regular") &&
            string_is(args[2], "dark") && args[3].type == FVM_VALUE_OBJECT ? FVM_OK : FVM_INVALID_ARGUMENT;
    case FVM_PLAYER9_HEAP_DUMP:
        return count == 2 && string_is(args[0], "checkpoint") && args[1].type == FVM_VALUE_STRING &&
            fvm_value_string_size(args + 1) > 24 && !std::memcmp(args[1].string, "FlashVM heap metadata v1", 24) ?
            FVM_OK : FVM_INVALID_ARGUMENT;
    case FVM_PLAYER9_MM_EXECUTE:
        return count == 1 && string_is(args[0], "fixture") ? fvm_value_string(out, "host") : FVM_INVALID_ARGUMENT;
    case FVM_PLAYER9_MM_END:
        return count == 2 && args[0].type == FVM_VALUE_BOOLEAN && args[0].boolean && string_is(args[1], "done") ?
            FVM_OK : FVM_INVALID_ARGUMENT;
    case FVM_PLAYER9_ACTIONS_LIST:
    {
        FVM_Object *list = 0;
        const FVM_Result result = count ? FVM_INVALID_ARGUMENT : fvm_array_create_like(context, 0, 0, &list, true);
        if (result == FVM_OK)
        {
            *out = object(list);
        }
        return result;
    }
    case FVM_PLAYER9_ACTIONS_GET:
        return count == 1 && string_is(args[0], "demo") && host.action ?
            fvm_value_string(out, "<action/>") : FVM_INVALID_ARGUMENT;
    case FVM_PLAYER9_ACTIONS_ADD:
        host.action = count == 2 && string_is(args[0], "demo") && string_is(args[1], "<action/>");
        return host.action ? FVM_OK : FVM_INVALID_ARGUMENT;
    case FVM_PLAYER9_ACTIONS_REMOVE:
        if (count == 1 && string_is(args[0], "demo") && host.action)
        {
            host.action = false;
            return FVM_OK;
        }
        return FVM_INVALID_ARGUMENT;
    case FVM_PLAYER9_XMLUI_GET:
        return count == 1 && string_is(args[0], "key") && host.dialog ?
            fvm_value_string(out, "value") : FVM_INVALID_ARGUMENT;
    case FVM_PLAYER9_XMLUI_SET:
        host.dialog = count == 2 && string_is(args[0], "key") && string_is(args[1], "value");
        return host.dialog ? FVM_OK : FVM_INVALID_ARGUMENT;
    case FVM_PLAYER9_XMLUI_ACCEPT:
    case FVM_PLAYER9_XMLUI_CANCEL:
        return count ? FVM_INVALID_ARGUMENT : FVM_OK;
    }
    return FVM_UNSUPPORTED;
}


/* EN: Run one engine, checking the SWF trace and all fifteen host operations.
 * RU: Запустить один движок, сверить трассу SWF и все пятнадцать операций хоста. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image)
{
    FVM_Context *context = 0;
    if (image.empty() || fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    Host host;
    Trace output;
    FVM_Result result = fvm_player9_set_callback(context, service, &host);
    if (result == FVM_OK)
    {
        result = fvm_execution_set_mode(context, mode, 0);
    }
    if (result == FVM_OK)
    {
        result = first_frame(image, output, context);
    }
    const char *const expected[] = {"text-default|default|4", "text-invalid|2008", "text-state|lcd|7|advanced",
        "product|true|false|false||false|false", "paper-before|true|0|null", "print|true",
        "paper|841|595|800|560|portrait", "no-active-print|2057", "authoring|host|0",
        "registered|<action/>", "dialog|value"};
    const unsigned long all = (1UL << (FVM_PLAYER9_XMLUI_CANCEL + 1)) - 1;
    const bool passed = result == FVM_OK && host.operations == all && !host.action && host.dialog &&
        output.lines == std::vector<std::string>(expected, expected + sizeof(expected) / sizeof(*expected));
    if (!passed)
    {
        std::fprintf(stderr, "Player 9 host mode %d status %d operations %lx\n", mode, result, host.operations);
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return passed;
}


/* EN: Provide an installed audio host. The capability query sends no audio commands.
 * RU: Подключить звуковой хост. Чтение возможностей не отправляет звуковых команд. */
FVM_Result audio(FVM_Context *, FVM_Object *, FVM_ScriptSoundRequest *, void *)
{
    return FVM_UNSUPPORTED;
}


/* EN: Verify resolved server fields at two owner viewports with and without an audio callback.
 * RU: Сверить поля запроса при двух размерах области владельца со звуковым обработчиком и без него. */
bool verify_capabilities(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image, bool configured)
{
    FVM_Context *context = 0;
    if (image.empty() || fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    FVM_Result result = fvm_execution_set_mode(context, mode, 0);
    if (result == FVM_OK && configured)
    {
        result = fvm_script_sound_set_streaming_callback(context, audio, 0);
    }
    if (result == FVM_OK)
    {
        result = fvm_stage_set_viewport(context, configured ? 640 : 800, configured ? 360 : 600);
    }
    if (result == FVM_OK)
    {
        FVM_KeyboardState state = {};
        state.struct_size = sizeof(state);
        state.caps_lock = configured;
        state.num_lock = !configured;
        result = fvm_input_set_keyboard(context, &state);
    }
    Trace output;
    if (result == FVM_OK)
    {
        result = first_frame(image, output, context);
    }
    const char *const expected[] = {
        configured ? "viewport 640 360 640x360 96 1 color" : "viewport 800 600 800x600 96 1 color",
        configured ? "host true true true true true false" : "host false false true true true false",
        "availability false false false false false false false false false false false",
        "identity true true true true true true true", "settings true true true true",
        configured ? "keyboard true false true" : "keyboard false true true"
    };
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    const bool passed = result == FVM_OK &&
        output.lines == std::vector<std::string>(expected, expected + sizeof(expected) / sizeof(*expected)) &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (native ? stats.native_entries && !stats.interpreter_entries && !stats.fallbacks :
                  stats.interpreter_entries && !stats.native_entries);
    if (!passed)
    {
        std::fprintf(stderr, "Player 9 capabilities mode %d status %d, audio %d\n", mode, result, configured);
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return passed;
}


/* [GC:] EN: Keep the three borrowed choosers and their serials while the rooted movie runs.
 * RU: Держать три заимствованных объекта выбора и номера запросов при выполнении фильма. */
struct FileRequests
{
    FVM_Object *object[5];    /* Borrowed receivers retained by the fixture. */
    unsigned long serial[5]; /* Host request IDs assigned by the VM. */
    size_t count;            /* Number of accepted opens in sequence. */
    bool cancelled;          /* Third request was cancelled with its original serial. */


    /* EN: Start a fresh selection session. RU: Начать новый сеанс выбора. */
    FileRequests() : count(0), cancelled(false) {}
};


/* [GC:] EN: Accept only the expected chooser requests and record cancellation by identity.
 * RU: Принять ожидаемые запросы выбора и проверить идентичность отменённого запроса. */
FVM_Result file_request(FVM_Context *, FVM_Object *receiver, const FVM_AVM1FileRequest *request, void *userdata)
{
    FileRequests &host = *static_cast<FileRequests *>(userdata);
    if (request->operation == FVM_AVM1_FILE_CANCEL)
    {
        host.cancelled = host.count == 3 && receiver == host.object[2] && request->serial == host.serial[2];
        return host.cancelled ? FVM_OK : FVM_INVALID_ARGUMENT;
    }
    const unsigned int operations[] = {FVM_AVM1_FILE_BROWSE, FVM_AVM1_FILE_BROWSE_LIST, FVM_AVM1_FILE_BROWSE,
        FVM_AVM1_FILE_UPLOAD, FVM_AVM1_FILE_DOWNLOAD};
    if (host.count >= sizeof(operations) / sizeof(*operations) || request->operation != operations[host.count] ||
        !request->serial)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if ((host.count == 3 && (receiver != host.object[0] || request->selection != 71 ||
            std::strcmp(request->name, "artwork") || std::strcmp(request->url, "https://media.example/upload"))) ||
        (host.count == 4 && (receiver == host.object[0] || request->selection ||
            std::strcmp(request->name, "asset.png") || std::strcmp(request->url, "https://media.example/download"))))
    {
        return FVM_INVALID_ARGUMENT;
    }
    host.object[host.count] = receiver;
    host.serial[host.count] = request->serial;
    ++host.count;
    return FVM_OK;
}


/* [GC:] EN: Complete the two requests outside the callback and reject a late cancelled result.
 * RU: Завершить два запроса вне callback и отклонить запоздалый результат отменённого. */
FVM_Result select_files(FVM_Context *context, const FileRequests &host)
{
    const unsigned int dates = FVM_AVM1_FILE_HAS_CREATION_DATE | FVM_AVM1_FILE_HAS_MODIFICATION_DATE;
    const FVM_AVM1FileSelection entries[] = {
        {71, "icon.png", ".png", "TEST", 173, dates, 86400000, 172800000},
        {72, "frame.jpg", ".jpg", 0, 257, 0, 0, 0}
    };
    if (host.count != 3 || !host.cancelled ||
        fvm_avm1_file_select(context, host.object[2], host.serial[2], entries) != FVM_NOT_FOUND)
    {
        return FVM_ERROR;
    }
    const FVM_Result result = fvm_avm1_file_select(context, host.object[0], host.serial[0], entries);
    return result == FVM_OK ? fvm_avm1_file_list_select(context, host.object[1], host.serial[1], entries, 2) : result;
}


/* [GC:] EN: Run the chooser fixture with a deterministic owner, then compare the SWF's metadata trace.
 * RU: Запустить проверку выбора с заданным обработчиком и сверить метаданные из SWF. */
bool verify_files(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image)
{
    FVM_Context *context = 0;
    if (image.empty() || fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    FileRequests host;
    FVM_Result result = fvm_execution_set_mode(context, mode, 0);
    if (result == FVM_OK)
    {
        result = fvm_avm1_set_file_host(context, file_request, &host);
    }
    Trace output;
    if (result == FVM_OK)
    {
        result = first_frame(image, output, context);
    }
    if (result == FVM_OK)
    {
        result = select_files(context, host);
    }
    if (result == FVM_OK)
    {
        result = fvm_movieclip_advance(context, output.root, 1);
    }
    if (result == FVM_OK && host.count != 5)
    {
        result = FVM_ERROR;
    }
    const FVM_AVM1FileUpdate updates[] = {
        {FVM_AVM1_FILE_OPENED, 0, 0, 0, 0, 0, 0},
        {FVM_AVM1_FILE_PROGRESS, 0, 0, 0, 50, 173, 0},
        {FVM_AVM1_FILE_COMPLETED, 0, 0, 0, 173, 173, 0},
        {FVM_AVM1_FILE_SELECTED, 73, "asset.png", ".png", 0, 0, 0},
        {FVM_AVM1_FILE_COMPLETED, 0, 0, 0, 41, 41, 0}
    };
    for (size_t i = 0; result == FVM_OK && i < sizeof(updates) / sizeof(*updates); ++i)
    {
        const size_t j = i < 3 ? 3 : 4;
        result = fvm_avm1_file_update(context, host.object[j], host.serial[j], &updates[i]);
    }
    const char *const expected[] = {"browse true true true",
        "metadata icon.png .png 173 TEST 86400000 172800000", "list 2 true icon.png 173 frame.jpg 257",
        "upload requires selection true", "open upload", "progress true 50 173", "complete upload icon.png 173",
        "select download", "complete download asset.png 41"};
    const bool passed = result == FVM_OK &&
        output.lines == std::vector<std::string>(expected, expected + sizeof(expected) / sizeof(*expected));
    if (!passed)
    {
        std::fprintf(stderr, "Player 9 file chooser mode %d status %d requests %lu cancelled %d\n",
            mode, result, static_cast<unsigned long>(host.count), host.cancelled);
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return passed;
}


#include "avm2_file_load.inc"
}


/* EN: Read the source-built SWF path from argv and run it in both engines.
 * RU: Прочитать путь к SWF из argv и проверить оба движка. */
int main(int argc, char **argv)
{
    if (argc == 1)
    {
        return 77;
    }
    const bool capabilities = argc == 3 && std::strcmp(argv[1], "--capabilities") == 0;
    const bool files = argc == 3 && std::strcmp(argv[1], "--files") == 0;
    const bool local_load = argc == 5 && std::strcmp(argv[1], "--reference") == 0 && std::strcmp(argv[4], "1") == 0;
    if (argc != 2 && !capabilities && !files && !local_load)
    {
        std::fprintf(stderr, "Usage: flashvm_tests_avm2_player9_host [--capabilities|--files] MOVIE.swf or --reference MOVIE.swf TRACE 1\n");
        return EXIT_FAILURE;
    }
    std::ifstream file(argv[local_load ? 2 : argc - 1], std::ios::binary);
    const std::istreambuf_iterator<char> start(file);
    const Bytes movie(start, (std::istreambuf_iterator<char>()));
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (!file || fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    std::vector<std::string> expected;
    if (local_load)
    {
        std::ifstream trace_file(argv[3]);
        std::string line;
        while (std::getline(trace_file, line))
        {
            expected.push_back(line);
        }
        if (expected.empty())
        {
            fvm_runtime_destroy(runtime);
            return EXIT_FAILURE;
        }
    }
    const bool interpreted = local_load ?
        verify_file_load(runtime, FVM_EXECUTION_INTERPRETER, movie, expected, true) &&
        verify_file_load(runtime, FVM_EXECUTION_INTERPRETER, movie, expected, false) : capabilities ?
        verify_capabilities(runtime, FVM_EXECUTION_INTERPRETER, movie, false) &&
        verify_capabilities(runtime, FVM_EXECUTION_INTERPRETER, movie, true) :
        files ? verify_files(runtime, FVM_EXECUTION_INTERPRETER, movie) :
        verify(runtime, FVM_EXECUTION_INTERPRETER, movie);
    const bool compiled = local_load ?
        verify_file_load(runtime, FVM_EXECUTION_JIT, movie, expected, true) &&
        verify_file_load(runtime, FVM_EXECUTION_JIT, movie, expected, false) : capabilities ?
        verify_capabilities(runtime, FVM_EXECUTION_JIT, movie, false) &&
        verify_capabilities(runtime, FVM_EXECUTION_JIT, movie, true) :
        files ? verify_files(runtime, FVM_EXECUTION_JIT, movie) : verify(runtime, FVM_EXECUTION_JIT, movie);
    fvm_runtime_destroy(runtime);
    if (interpreted && compiled)
    {
        std::puts("Player 9 host services passed in both engines");
    }
    return interpreted && compiled ? EXIT_SUCCESS : EXIT_FAILURE;
}
