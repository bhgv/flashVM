/* Copyright (c) 2026 bhgv
 * EN: Compile native AS3 targets from readable source snapshots.
 * RU: Собирать нативные AS3-контейнеры из читаемых снимков исходников.
 */
#include "compiler_engine.h"
#include <stdio.h>
#include <string.h>


typedef struct
{
    DvmAs3Input dependency; /* Borrowed package source / Снимок пакета. */
    unsigned requests;      /* Actual resolver calls / Вызовы поиска. */
} Resolver;


/* EN: Resolve only the borrowed test dependency; count each requested name.
 * RU: Найти только заимствованную зависимость теста; сосчитать запросы. */
static int resolve(void *user, const char *entry, const char *name, DvmAs3Input *source)
{
    Resolver *resolver = user;
    (void)entry;
    ++resolver->requests;
    if (strcmp(name, "demo.answer"))
    {
        return 0;
    }
    *source = resolver->dependency;
    return 1;
}


/* EN: Read only the test's input files, not from compiler service code.
 * RU: Читать файлы только в тесте, не в сервисе компиляции. */
static int load(const char *file, unsigned char *storage, size_t capacity, DvmAs3Input *input)
{
    FILE *stream = fopen(file, "rb");
    if (!stream)
    {
        return 0;
    }
    const size_t size = fread(storage, 1, capacity, stream);
    int ok = size > 0 && size < capacity && !ferror(stream);
    if (fclose(stream))
    {
        ok = 0;
    }
    input->data = storage;
    input->size = size;
    return ok;
}


/* EN: Distinguish invalid requests from an unavailable optional encoder.
 * RU: Отличать неверный запрос от отсутствующего кодировщика. */
static int failure(const DvmCompileOutput *output, DvmCompileStage stage)
{
    return output->stage == stage && output->message[0] &&
        !output->artifact && !output->artifact_size && !output->debug && !output->debug_size;
}


/* EN: Validate owned result framing and the copied nonempty debug index.
 * RU: Проверить заголовок собственного результата и скопированный индекс. */
static int movie(const DvmCompileOutput *output, unsigned version, char encoding)
{
    return output->stage == DVM_COMPILE_OK && output->artifact &&
        output->artifact_size > 8 && output->artifact[0] == (unsigned char)encoding &&
        !memcmp(output->artifact + 1, "WS", 2) && output->artifact[3] == version &&
        output->debug && output->debug_size && !output->message[0];
}


/* EN: Save optional test artifacts into the caller's temporary output directory.
 * RU: Сохранить необязательные результаты теста во временный каталог хоста. */
static int save(const char *directory, unsigned version, int scene, int optimize, char encoding,
    const DvmCompileOutput *output)
{
    if (!directory)
    {
        return 1;
    }
    char path[4096];
    const int written = snprintf(path, sizeof(path), "%s/%u-%s-%d-%c.swf",
        directory, version, scene ? "scene" : "single", optimize, encoding);
    if (written < 0 || (size_t)written >= sizeof(path))
    {
        return 0;
    }
    FILE *stream = fopen(path, "wb");
    if (!stream)
    {
        return 0;
    }
    int ok = fwrite(output->artifact, 1, output->artifact_size, stream) == output->artifact_size;
    if (fclose(stream))
    {
        ok = 0;
    }
    return ok;
}


/* EN: Compare original and explicit source indices and exercise each container.
 * RU: Сверить прежний/явный индекс исходников и проверить все контейнеры. */
static int verify(const DvmAs3Input *sources, int scene, int optimize, const char *directory)
{
    const size_t count = scene ? 3 : 2;
    DvmCompileOutput original;
    dvm_compile_as3_project(sources, count, optimize, 1, &original);
    if (!movie(&original, scene ? 10 : 9, 'C'))
    {
        fprintf(stderr, "legacy target: %s\n", original.message);
        dvm_compile_dispose(&original);
        return 0;
    }
    const DvmAs3Input missing[] = {sources[0], sources[2]};
    int ok = 1;
    for (unsigned version = 9; ok && version <= 52; ++version)
    {
        const int air = version > 43;
        const int last = air ? DVM_AS3_AIR_CWS : DVM_AS3_ZWS;
        for (int format = air ? DVM_AS3_AIR_FWS : DVM_AS3_FWS; ok && format <= last; ++format)
        {
            const DvmAs3Encoding encoding = (DvmAs3Encoding)format;
            const int available = dvm_as3_target_available(version, encoding);
            const char signature = air ? "FC"[format-DVM_AS3_AIR_FWS] : "FCZ"[format];
            Resolver provider = {sources[1], 0};
            DvmCompileOutput result;
            dvm_compile_as3_project_sources_ex(missing, scene ? 2 : 1, optimize, 1,
                version, encoding, resolve, &provider, &result);
            if ((air && version != 44 && version != 50 && version != 51) ||
                (format == DVM_AS3_ZWS && version < 13))
            {
                ok = !available && !provider.requests && failure(&result, DVM_COMPILE_INVALID);
            }
            else if (!available)
            {
                ok = format == DVM_AS3_ZWS && !provider.requests && failure(&result, DVM_COMPILE_BACKEND);
            }
            else if (scene && version == 9)
            {
                ok = provider.requests && failure(&result, DVM_COMPILE_SOURCE) &&
                    !strcmp(result.file, sources[2].path) && result.line == 1;
            }
            else
            {
                ok = provider.requests && movie(&result, version, signature) &&
                    result.debug_size == original.debug_size &&
                    !memcmp(result.debug, original.debug, original.debug_size);
                if (ok && !air && version >= 13)
                {
                    ok = save(directory, version, scene, optimize, signature, &result);
                }
                /* EN: Exercise the explicit snapshot-only API on the same input.
                 * RU: Проверить явный API без resolver на тех же входах. */
                DvmCompileOutput direct;
                dvm_compile_as3_project_ex(sources, count, optimize, 1, version, encoding, &direct);
                ok = ok && movie(&direct, version, signature) &&
                    direct.debug_size == result.debug_size &&
                    !memcmp(direct.debug, result.debug, result.debug_size) &&
                    direct.artifact_size == result.artifact_size &&
                    !memcmp(direct.artifact, result.artifact, result.artifact_size);
                dvm_compile_dispose(&direct);
            }
            if (!ok)
            {
                fprintf(stderr, "AS3 target %u/%d scene=%d opt=%d requests=%u stage=%d: %s\n",
                    version, format, scene, optimize, provider.requests, result.stage, result.message);
            }
            dvm_compile_dispose(&result);
        }
    }
    dvm_compile_dispose(&original);
    return ok;
}


/* EN: Reject a known unavailable class at its parsed import, before resolver.
 * RU: Отклонить известный недоступный класс в позиции импорта до resolver. */
static int verify_profile(void)
{
    static const struct
    {
        const char *name;
        unsigned version;
        unsigned minimum;
    } cases[] = {
        {"flash.geom.Vector3D", 9, 1000},
        {"flash.utils.CompressionAlgorithm", 9, 1000},
        {"flash.events.TouchEvent", 10, 1001},
        {"flash.media.StageVideo", 10, 1002},
        {"flash.media.MicrophoneEnhancedOptions", 11, 1003},
        {"flash.display.Stage3D", 12, 1100},
        {"flash.system.Worker", 16, 1104},
        {"flash.system.WorkerDomain", 16, 1104},
        {"flash.system.WorkerState", 16, 1104},
        {"flash.system.MessageChannel", 16, 1104},
        {"flash.system.MessageChannelState", 16, 1104},
        {"flash.concurrent.Mutex", 17, 1105},
        {"flash.concurrent.Condition", 17, 1105},
        {"flash.display3D.Context3DBufferUsage", 22, 1200},
        {"flash.display3D.Context3DWrapMode", 18, 1106},
        {"flash.display3D.Context3DTextureFilter", 18, 1106},
        {"flash.display3D.Context3DMipFilter", 18, 1106},
        {"flash.display3D.textures.RectangleTexture", 20, 1108},
        {"flash.ui.GameInput", 20, 1108},
        {"flash.ui.GameInputDevice", 20, 1108},
        {"flash.ui.GameInputControl", 20, 1108},
        {"flash.events.GameInputEvent", 20, 1108},
        {"flash.media.AudioDeviceManager", 37, 2700},
        {"flash.media.AudioOutputChangeReason", 37, 2700},
        {"flash.events.AudioOutputChangeEvent", 37, 2700}
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
    {
        char text[512];
        const int length = snprintf(text, sizeof(text), "import %s;\ntrace(42);\n", cases[i].name);
        const DvmAs3Input source = {"Profile.as3", (const unsigned char *)text, (size_t)length};
        Resolver provider = {{0}, 0};
        DvmCompileOutput result;
        dvm_compile_as3_project_sources_ex(&source, 1, 0, 0, cases[i].version, DVM_AS3_CWS,
            resolve, &provider, &result);
        const int ok = dvm_as3_native_profile_minimum(cases[i].name) == cases[i].minimum &&
            failure(&result, DVM_COMPILE_SOURCE) && result.line == 1 && result.offset >= 0 &&
            strstr(result.message, "AS3 native class requires profile") &&
            strstr(result.message, cases[i].name) && !provider.requests;
        if (!ok)
        {
            fprintf(stderr, "profile gate %s: stage=%d line=%d resolver=%u %s\n",
                cases[i].name, result.stage, result.line, provider.requests, result.message);
        }
        dvm_compile_dispose(&result);
        if (!ok)
        {
            return 0;
        }
    }
    return dvm_as3_native_profile_minimum("demo.Stage3D") == 0 &&
        dvm_as3_native_profile_minimum("flash.display.MovieClip") == 0 &&
        dvm_as3_native_profile_minimum("__AS3__.vec.Vector.<flash.display.Stage3D>") == 1100 &&
        dvm_as3_native_profile_minimum("__AS3__.vec.Vector.<flash.system.Worker>") == 1104 &&
        !dvm_as3_native_profile_minimum(NULL);
}


/* EN: A malformed operand and an over-budget chain must leave no artifact.
 * RU: Синтаксическая ошибка и превышение бюджета цепочки не оставляют результата. */
static int reject_nullish(void)
{
    char chain[1024] = "trace(null";
    const char *invalid[] = {"trace(null ?? );", "trace(null?.);", "trace(null? .field);", chain};
    for (unsigned i = 0; i < 80; ++i)
    {
        strcat(chain, " ?? null");
    }
    strcat(chain, ");");
    for (size_t i = 0; i < sizeof(invalid) / sizeof(*invalid); ++i)
    {
        const DvmAs3Input input = {"Reject.as3", (const unsigned char *)invalid[i], strlen(invalid[i])};
        DvmCompileOutput output;
        dvm_compile_as3_project_ex(&input, 1, 0, 1, 43, DVM_AS3_FWS, &output);
        const int ok = failure(&output, DVM_COMPILE_SOURCE) && output.line == 1 &&
            (invalid[i] != chain || strstr(output.message, "block limit"));
        if (!ok)
        {
            fprintf(stderr, "nullish case %u: stage=%d line=%d %s\n",
                (unsigned)i, output.stage, output.line, output.message);
        }
        dvm_compile_dispose(&output);
        if (!ok)
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Read project input and test exact targets without retaining caller bytes.
 * RU: Прочитать вход проекта и проверить точные цели без удержания байтов. */
int main(int argc, char **argv)
{
    if (argc != 4 && argc != 5)
    {
        fputs("usage: disvm_as3_target DOCUMENT LIBRARY PLAN [OUTPUT_DIR]\n", stderr);
        return 2;
    }
    unsigned char storage[3][8192];
    DvmAs3Input sources[] = {
        {"TargetDocument.as3", NULL, 0},
        {"demo/answer.as3", NULL, 0},
        {"TargetDocument.swlp", NULL, 0}
    };
    for (unsigned i = 0; i < 3; ++i)
    {
        if (!load(argv[i + 1], storage[i], sizeof(storage[i]), &sources[i]))
        {
            return 2;
        }
    }
    /* EN: Invalid target must not enter the compiler or source provider.
     * RU: Неверная версия не должна запускать компилятор или поиск. */
    Resolver provider = {sources[1], 0};
    DvmCompileOutput result;
    dvm_compile_as3_project_sources_ex(sources, 1, 0, 0, 0, DVM_AS3_CWS, resolve, &provider, &result);
    int ok = failure(&result, DVM_COMPILE_INVALID) && !provider.requests &&
        !dvm_as3_target_available(0, DVM_AS3_CWS) &&
        !dvm_as3_target_available(44, DVM_AS3_FWS) &&
        !dvm_as3_target_available(51, DVM_AS3_CWS) &&
        !dvm_as3_target_available(43, DVM_AS3_AIR_CWS) &&
        !dvm_as3_target_available(9, DVM_AS3_AIR_FWS) &&
        !dvm_as3_target_available(13, (DvmAs3Encoding)3);
    dvm_compile_dispose(&result);
    dvm_compile_as3_project_sources_ex(sources, 1, 0, 0, 44, DVM_AS3_ZWS, resolve, &provider, &result);
    ok = ok && failure(&result, DVM_COMPILE_INVALID) && !provider.requests;
    dvm_compile_dispose(&result);
    for (int optimize = 0; ok && optimize <= 1; ++optimize)
    {
        ok = verify(sources, 0, optimize, argc == 5 ? argv[4] : NULL) &&
            verify(sources, 1, optimize, argc == 5 ? argv[4] : NULL);
    }
    if (!ok || !verify_profile() || !reject_nullish())
    {
        return 1;
    }
    puts("PASS native Coco/R AS3 exact targets, resolver, debug snapshots and clean rejection");
    return 0;
}
