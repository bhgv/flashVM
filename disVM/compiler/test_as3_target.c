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


static int movie(const DvmCompileOutput *output, unsigned version, char encoding)
{
    return output->stage == DVM_COMPILE_OK && output->artifact &&
        output->artifact_size > 8 && output->artifact[0] == (unsigned char)encoding &&
        !memcmp(output->artifact + 1, "WS", 2) && output->artifact[3] == version &&
        output->debug && output->debug_size && !output->message[0];
}


/* EN: Save optional test artifacts into the caller's temporary output directory.
 * RU: Сохранить необязательные результаты теста во временный каталог хоста. */
static int save(const char *directory, const char *prefix, int optimize, char encoding,
    const DvmCompileOutput *output)
{
    if (!directory)
    {
        return 1;
    }
    char path[4096];
    const int written = snprintf(path, sizeof(path), "%s/%s-%d-%c.swf",
        directory, prefix, optimize, encoding);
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
    for (unsigned version = 9; ok && version <= 13; ++version)
    {
        for (int format = DVM_AS3_FWS; ok && format <= DVM_AS3_ZWS; ++format)
        {
            const DvmAs3Encoding encoding = (DvmAs3Encoding)format;
            const int available = dvm_as3_target_available(version, encoding);
            const char signature = "FCZ"[format];
            Resolver provider = {sources[1], 0};
            DvmCompileOutput result;
            dvm_compile_as3_project_sources_ex(missing, scene ? 2 : 1, optimize, 1,
                version, encoding, resolve, &provider, &result);
            if (format == DVM_AS3_ZWS && version != 13)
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
                if (ok && version == 13)
                {
                    ok = save(directory, scene ? "scene" : "single", optimize, signature, &result);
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
        {"flash.events.TouchEvent", 10, 1001},
        {"flash.media.StageVideo", 10, 1002},
        {"flash.media.MicrophoneEnhancedOptions", 11, 1003},
        {"flash.display.Stage3D", 12, 1100}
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
        !dvm_as3_native_profile_minimum(NULL);
}


/* EN: Compile native 3D geometry with the real C99 frontend, not ASC. The
 * supplied input borrows readable source bytes; outputs belong to the result
 * until disposed. A pre-FP10 qualified reference must fail before resolver.
 * RU: Скомпилировать 3D-геометрию своим C99 frontend, не ASC. input заимствует
 * исходник; результат владеет выходом до dispose. Полное имя до FP10 должно
 * отклоняться до вызова resolver. */
static int verify_geometry(const DvmAs3Input *input, const char *directory)
{
    const char *const qualified[] = {
        "var v:flash.geom.Vector3D = new flash.geom.Vector3D(2, 3, 4);\n",
        "var m:flash.geom.Matrix3D = new flash.geom.Matrix3D();\n"
    };
    int ok = 1;
    for (unsigned i = 0; i < sizeof(qualified) / sizeof(qualified[0]); ++i)
    {
        const DvmAs3Input direct = {"Qualified.as3", (const unsigned char *)qualified[i], strlen(qualified[i])};
        Resolver provider = {{0}, 0};
        DvmCompileOutput result;
        dvm_compile_as3_project_sources_ex(&direct, 1, 0, 0, 9, DVM_AS3_FWS,
            resolve, &provider, &result);
        ok = failure(&result, DVM_COMPILE_SOURCE) && result.line == 1 &&
            result.offset >= 0 && strstr(result.message, "AS3 native class requires profile") && !provider.requests;
        if (!ok)
        {
            fprintf(stderr, "qualified geometry gate: %s\n", result.message);
        }
        dvm_compile_dispose(&result);
        if (!ok)
        {
            return 0;
        }
    }
    for (int optimize = 0; optimize <= 1; ++optimize)
    {
        for (unsigned version = 9; version <= 13; ++version)
        {
            for (int format = DVM_AS3_FWS; format <= DVM_AS3_ZWS; ++format)
            {
                const DvmAs3Encoding encoding = (DvmAs3Encoding)format;
                if (!dvm_as3_target_available(version, encoding))
                {
                    continue;
                }
                Resolver provider = {{0}, 0};
                DvmCompileOutput result;
                dvm_compile_as3_project_sources_ex(input, 1, optimize, 1, version, encoding,
                    resolve, &provider, &result);
                ok = !provider.requests && (version == 9 ?
                    failure(&result, DVM_COMPILE_SOURCE) && strstr(result.message, "AS3 native class requires profile") :
                    movie(&result, version, "FCZ"[format]));
                if (ok && version == 13)
                {
                    ok = save(directory, "geometry", optimize, "FCZ"[format], &result);
                }
                if (!ok)
                {
                    fprintf(stderr, "geometry v%u format=%d opt=%d stage=%d line=%d resolver=%u: %s\n",
                        version, format, optimize, result.stage, result.line, provider.requests, result.message);
                }
                dvm_compile_dispose(&result);
                if (!ok)
                {
                    return 0;
                }
            }
        }
    }
    puts("PASS Coco/R native geometry, exact target and fully qualified references");
    return 1;
}


int main(int argc, char **argv)
{
    if (argc != 5 && argc != 6)
    {
        fputs("usage: disvm_as3_target DOCUMENT LIBRARY PLAN GEOMETRY [OUTPUT_DIR]\n", stderr);
        return 2;
    }
    unsigned char storage[4][8192];
    DvmAs3Input sources[] = {
        {"TargetDocument.as3", NULL, 0},
        {"demo/answer.as3", NULL, 0},
        {"TargetDocument.swlp", NULL, 0},
        {"GeometryDocument.as3", NULL, 0}
    };
    for (unsigned i = 0; i < 4; ++i)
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
        !dvm_as3_target_available(14, DVM_AS3_FWS) &&
        !dvm_as3_target_available(13, (DvmAs3Encoding)3);
    dvm_compile_dispose(&result);
    for (int optimize = 0; ok && optimize <= 1; ++optimize)
    {
        ok = verify(sources, 0, optimize, argc == 6 ? argv[5] : NULL) &&
            verify(sources, 1, optimize, argc == 6 ? argv[5] : NULL);
    }
    if (!ok || !verify_profile() || !verify_geometry(&sources[3], argc == 6 ? argv[5] : NULL))
    {
        return 1;
    }
    puts("PASS native Coco/R AS3 exact targets, resolver, debug snapshots and clean rejection");
    return 0;
}
