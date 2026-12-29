/* Copyright (c) 2026 bhgv
 * EN: Run source-compiled AVM2 movies with independent native-name profiles.
 * RU: Запускать AVM2-ролики из исходников с независимыми профилями имён.
 */
#include "avm2_fixture.hpp"
#include "../src/avm2/builtin_version.hpp"
#include "flashvm/avm2_api_profile.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/touch.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;


/* EN: Independent historical gate retained as an equivalence oracle for the
 * complete native enum, including every vector specialization and option ID.
 * RU: Независимый прежний допуск как oracle эквивалентности полного enum,
 * включая все специализации Vector и идентификаторы параметров. */
using namespace fvm_avm2;
static FVM_AVM2ApiProfile legacy_api_level(unsigned int version, FVM_AVM2ApiProfile profile)
{
    if (version < FVM_SWF_VERSION_10)
    {
        return FVM_AVM2_API_FP9;
    }
    const FVM_AVM2ApiProfile ceiling = version >= FVM_SWF_VERSION_13 ?
        FVM_AVM2_API_FP11_0 : version >= FVM_SWF_VERSION_12 ?
        FVM_AVM2_API_FP10_3 : version == FVM_SWF_VERSION_11 ?
        FVM_AVM2_API_FP10_2 : FVM_AVM2_API_FP10_1;
    if (profile == FVM_AVM2_API_AUTO)
    {
        return version == FVM_SWF_VERSION_10 ? FVM_AVM2_API_FP10_0 : ceiling;
    }
    return profile < ceiling ? profile : ceiling;
}


/* EN: One shared gate for static and dynamic native-name resolution.
 * RU: Единый допуск статического и динамического разрешения нативных имён. */
static bool legacy_version_allowed(GlobalNative id, unsigned int version, FVM_AVM2ApiProfile profile)
{
    const FVM_AVM2ApiProfile level = legacy_api_level(version, profile);
    if (id == NativeOutputProgressEvent || id == NativeStage3D || id == NativeContext3D ||
        id == NativeVectorStage3D || id == NativeContext3DRenderMode ||
        id == NativeVertexBuffer3D || id == NativeIndexBuffer3D || id == NativeProgram3D ||
        id == NativeContext3DProgramType || id == NativeContext3DVertexBufferFormat || id == NativeContext3DTriangleFace || id == NativeContext3DCompareMode || id == NativeContext3DClearMask || id == NativeContext3DBlendFactor || id == NativeContext3DStencilAction ||
        (id >= NativeTextureBase && id <= NativeContext3DTextureFormat))
    {
        return level >= FVM_AVM2_API_FP11_0;
    }
    if (id == NativeMicrophoneEnhancedOptions || id == NativeMicrophoneEnhancedMode)
    {
        return level >= FVM_AVM2_API_FP10_3;
    }
    if (id == NativeMouseCursorData || id == NativeStageVideoAvailabilityEvent ||
        id == NativeStageVideoEvent || id == NativeStageVideoAvailability ||
        id == NativeStageVideo || id == NativeVectorStageVideo)
    {
        return level >= FVM_AVM2_API_FP10_2;
    }
    if (id == NativeTouchEvent || id == NativeMultitouch || id == NativeMultitouchInputMode ||
        id == NativeGestureEvent || id == NativeGesturePhase ||
        id == NativeTransformGestureEvent || id == NativePressAndTapGestureEvent)
    {
        return level >= FVM_AVM2_API_FP10_1;
    }
    return level >= FVM_AVM2_API_FP10_0 || !swf10_native(id);
}


static bool catalog_equivalent()
{
    const FVM_AVM2ApiProfile profiles[] = {FVM_AVM2_API_AUTO, FVM_AVM2_API_FP9,
        FVM_AVM2_API_FP10_0, FVM_AVM2_API_FP10_1, FVM_AVM2_API_FP10_2,
        FVM_AVM2_API_FP10_3, FVM_AVM2_API_FP11_0};
    unsigned int cases = 0;
    for (unsigned int version = 1; version <= 13; ++version)
    {
        for (size_t i = 0; i < sizeof(profiles) / sizeof(profiles[0]); ++i)
        {
            if (legacy_api_level(version, profiles[i]) != native_api_level(version, profiles[i]))
            {
                return false;
            }
            for (int id = NoNative; id <= NativeContext3DStencilAction; ++id)
            {
                const GlobalNative token = static_cast<GlobalNative>(id);
                if (legacy_version_allowed(token, version, profiles[i]) !=
                    native_version_allowed(token, version, profiles[i]))
                {
                    std::fprintf(stderr, "catalog mismatch id=%d version=%u profile=%d\n",
                        id, version, profiles[i]);
                    return false;
                }
                ++cases;
            }
        }
    }
    if (native_version_allowed(NativeCompressionAlgorithm, 9, FVM_AVM2_API_AUTO) ||
        native_version_allowed(NativeCompressionAlgorithm, 17, FVM_AVM2_API_FP9) ||
        !native_version_allowed(NativeCompressionAlgorithm, 10, FVM_AVM2_API_AUTO))
    {
        std::fprintf(stderr, "CompressionAlgorithm name gate failed\n");
        return false;
    }
    unsigned int synchronization_cases = 0;
    const FVM_AVM2ApiProfile sync_profiles[] = {FVM_AVM2_API_AUTO, FVM_AVM2_API_FP9,
        FVM_AVM2_API_FP11_4, FVM_AVM2_API_FP11_5, FVM_AVM2_API_FP11_6, FVM_AVM2_API_FP11_7,
        FVM_AVM2_API_FP11_8, FVM_AVM2_API_FP11_9, FVM_AVM2_API_FP12, FVM_AVM2_API_FP13, FVM_AVM2_API_FP14, FVM_AVM2_API_FP15, FVM_AVM2_API_FP16, FVM_AVM2_API_FP17, FVM_AVM2_API_FP18, FVM_AVM2_API_FP19, FVM_AVM2_API_FP20, FVM_AVM2_API_FP21, FVM_AVM2_API_FP22, FVM_AVM2_API_FP23, FVM_AVM2_API_FP24, FVM_AVM2_API_FP25, FVM_AVM2_API_FP26, FVM_AVM2_API_FP27, FVM_AVM2_API_FP28, FVM_AVM2_API_FP29, FVM_AVM2_API_FP30, FVM_AVM2_API_FP31, FVM_AVM2_API_FP32};
    for (unsigned int version=16;version<=43;++version)
    {
        for (size_t i=0;i<sizeof(sync_profiles)/sizeof(sync_profiles[0]);++i)
        {
            const bool expected=version>=18 && (sync_profiles[i]==FVM_AVM2_API_AUTO ||
                sync_profiles[i]>=FVM_AVM2_API_FP11_5);
            if (native_version_allowed(NativeStandardMutex,version,sync_profiles[i])!=expected ||
                native_version_allowed(NativeStandardCondition,version,sync_profiles[i])!=expected)
            {
                std::fprintf(stderr,"Synchronization name gate failed\n");
                return false;
            }
            synchronization_cases+=2;
        }
    }
    unsigned int stage3d_cases=0;
    unsigned int game_cases=0;
    for (unsigned int version=16;version<=43;++version)
    {
        for (size_t i=0;i<sizeof(sync_profiles)/sizeof(sync_profiles[0]);++i)
        {
            const FVM_AVM2ApiProfile cap=sync_profiles[i];
            const bool profile=version>=17 && (cap==FVM_AVM2_API_AUTO || cap>=FVM_AVM2_API_FP11_4);
            const bool rectangle=version>=21 && (cap==FVM_AVM2_API_AUTO || cap>=FVM_AVM2_API_FP11_8);
            const bool usage=version>=23 && (cap==FVM_AVM2_API_AUTO || cap>=FVM_AVM2_API_FP12);
            const bool sampler=version>=19 && (cap==FVM_AVM2_API_AUTO || cap>=FVM_AVM2_API_FP11_6);
            if (native_version_allowed(NativeContext3DWrapMode,version,cap)!=sampler ||
                native_version_allowed(NativeContext3DTextureFilter,version,cap)!=sampler ||
                native_version_allowed(NativeContext3DMipFilter,version,cap)!=sampler ||
                native_version_allowed(NativeContext3DProfile,version,cap)!=profile ||
                native_version_allowed(NativeRectangleTexture,version,cap)!=rectangle ||
                native_version_allowed(NativeContext3DBufferUsage,version,cap)!=usage)
            {
                std::fprintf(stderr,"Stage3D appended class gate failed\n");
                return false;
            }
            stage3d_cases+=6;
            const bool output=version>=38 && (cap==FVM_AVM2_API_AUTO || cap>=FVM_AVM2_API_FP27);
            if (native_version_allowed(NativeAudioDeviceManager,version,cap)!=output ||
                native_version_allowed(NativeAudioOutputChangeReason,version,cap)!=output ||
                native_version_allowed(NativeAudioOutputChangeEvent,version,cap)!=output)
            {
                std::fprintf(stderr,"FP27 audio output gate failed\n");
                return false;
            }
            if (native_version_allowed(NativeGameInput,version,cap)!=rectangle ||
                native_version_allowed(NativeGameInputDevice,version,cap)!=rectangle ||
                native_version_allowed(NativeGameInputControl,version,cap)!=rectangle ||
                native_version_allowed(NativeGameInputEvent,version,cap)!=rectangle)
            {
                std::fprintf(stderr,"GameInput appended class gate failed\n");
                return false;
            }
            game_cases+=4;
        }
    }
    std::printf("PASS shared native class catalogue %u exact historical gates, %u synchronization, %u Stage3D and %u GameInput gates\n",
        cases,synchronization_cases,stage3d_cases,game_cases);
    return true;
}


/* EN: Static name refusal occurs before execution; string-only lookup runs.
 * RU: Статическое имя отклоняется до исполнения; поиск по строке исполняется. */
bool run(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &film,
         FVM_AVM2ApiProfile profile, bool static_name, const std::vector<std::string> &trace)
{
    FVM_Context *context = 0;
    FVM_AVM2ApiProfile selected = FVM_AVM2_API_AUTO;
    const bool visible = film[3] >= 10 && profile != FVM_AVM2_API_FP9;
    const bool ready = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_context_get_avm2_api_profile(context, &selected) == FVM_OK &&
        selected == FVM_AVM2_API_AUTO &&
        fvm_context_set_avm2_api_profile(context, profile) == FVM_OK &&
        fvm_context_set_avm2_api_profile(context, static_cast<FVM_AVM2ApiProfile>(1)) == FVM_INVALID_ARGUMENT &&
        fvm_context_get_avm2_api_profile(context, &selected) == FVM_OK && selected == profile &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK;
    Trace output;
    const FVM_Result result = ready ? first_frame(film, output, context) : FVM_ERROR;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    bool ok = ready && fvm_execution_get_stats(context, &stats) == FVM_OK;
    if (static_name && !visible)
    {
        ok = ok && result == FVM_UNSUPPORTED && output.lines.empty() &&
            !stats.native_entries && !stats.interpreter_entries &&
            fvm_context_get_avm2_api_profile(context, &selected) == FVM_OK && selected == profile &&
            fvm_context_set_avm2_api_profile(context, FVM_AVM2_API_FP10_1) == FVM_OK;
    }
    else
    {
        std::vector<std::string> expected = trace;
        if (!static_name && !visible)
        {
            expected.clear();
            expected.push_back("sample false");
            expected.push_back("vector3d false");
            expected.push_back("lookup false");
            expected.push_back("old true");
            expected.push_back("touch false");
            expected.push_back("multitouch false false");
            expected.push_back("gestures false false false false");
        }
        const bool touch_visible = film[3] >= 10 &&
            (profile >= FVM_AVM2_API_FP10_1 || (film[3] >= 11 && profile == FVM_AVM2_API_AUTO));
        if (!static_name && touch_visible)
        {
            expected[expected.size() - 3] = "touch true";
            expected[expected.size() - 2] = "multitouch true true";
            expected.back() = "gestures true true true true";
        }
        ok = ok && result == FVM_OK && output.lines == expected &&
            fvm_context_set_avm2_api_profile(context, FVM_AVM2_API_AUTO) == FVM_INVALID_ARGUMENT &&
            fvm_context_get_avm2_api_profile(context, &selected) == FVM_OK && selected == profile &&
            fvm_gc_collect(context, 0) == FVM_OK;
        if (ok && !static_name)
        {
            FVM_TouchSample sample = {sizeof(FVM_TouchSample), 1, 1, 0, 0, 1, 1, 1};
            const size_t count = output.lines.size();
            ok = fvm_input_dispatch_touch(context, FVM_TOUCH_EVENT_BEGIN, &sample) ==
                (touch_visible ? FVM_OK : FVM_UNSUPPORTED) && output.lines.size() == count;
        }
        // EN: Invalid replacement must retain the loaded root and its catalogue.
        // RU: Ошибочная замена не должна менять корень и его каталог.
        if (ok)
        {
            Bytes future = film;
            future[3] = 44;
            FVM_Object *current = 0;
            ok = fvm_load_memory(context, &future[0], future.size()) == FVM_UNSUPPORTED &&
                fvm_swf_root(context, &current) == FVM_OK && current == output.root;
            if (ok && film[0] == 'C')
            {
                Bytes truncated = film;
                truncated.pop_back();
                ok = fvm_load_memory(context, &truncated[0], truncated.size()) == FVM_INVALID_ARGUMENT &&
                    fvm_swf_root(context, &current) == FVM_OK && current == output.root;
            }
        }
        ok = ok && (mode == FVM_EXECUTION_JIT && fvm_jit_available() ?
            stats.native_entries && !stats.fallbacks : stats.interpreter_entries && !stats.native_entries);
    }
    std::printf("%cWS %u profile %d mode %d static=%d: %s (%d; native=%lu)\n",
        film[0], static_cast<unsigned int>(film[3]), profile, mode, static_name,
        ok ? "PASS" : "FAIL", result, static_cast<unsigned long>(ok ? stats.native_entries : 0));
    if (!ok)
    {
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return ok;
}
}


/* EN: Every generated image is checked in seven profiles and two real engines.
 * RU: Каждый собранный образ проверяется в семи профилях и двух движках. */
int main(int argc, char **argv)
{
    if (argc == 2 && !std::strcmp(argv[1], "--catalog"))
    {
        return catalog_equivalent() ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (argc != 4 || (std::strcmp(argv[1], "--static") && std::strcmp(argv[1], "--reflect")))
    {
        return argc == 1 ? 77 : EXIT_FAILURE;
    }
    std::ifstream input(argv[2], std::ios::binary);
    const std::istreambuf_iterator<char> start(input);
    const Bytes film(start, std::istreambuf_iterator<char>());
    std::ifstream expected(argv[3]);
    std::vector<std::string> trace;
    std::string line;
    while (std::getline(expected, line))
    {
        trace.push_back(line);
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (film.size() < 8 || trace.empty() || (film[3] < 9 || film[3] > 13) ||
        fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const FVM_AVM2ApiProfile profiles[] = {FVM_AVM2_API_AUTO, FVM_AVM2_API_FP9,
        FVM_AVM2_API_FP10_0, FVM_AVM2_API_FP10_1, FVM_AVM2_API_FP10_2, FVM_AVM2_API_FP10_3, FVM_AVM2_API_FP11_0};
    const bool static_name = !std::strcmp(argv[1], "--static");
    bool ok = true;
    for (size_t i = 0; i < sizeof(profiles) / sizeof(profiles[0]); ++i)
    {
        ok = run(runtime, FVM_EXECUTION_INTERPRETER, film, profiles[i], static_name, trace) && ok;
        ok = run(runtime, FVM_EXECUTION_JIT, film, profiles[i], static_name, trace) && ok;
    }
    fvm_runtime_destroy(runtime);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
