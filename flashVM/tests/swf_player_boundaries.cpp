/* Copyright (c) 2026 bhgv
 * [GC:] EN: Deterministic Player boundary corpus with a live root and retained metadata.
 * RU: Детерминированные граничные примеры Player с живым корнем и метаданными.
 */
#include "avm2_fixture.hpp"
#include "flashvm/gc.h"
#include "zlib.h"
#include <cstdio>

namespace
{
using namespace avm2_test;


/* EN: One original empty initializer for every accepted SWF version.
 * RU: Собственный пустой инициализатор для каждой допустимой версии SWF. */
Bytes sample(unsigned char version)
{
    const unsigned char code[] = {16,0,46,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,1,0,0,
        1,0,1,1,0,1,1,0x47,0,0};
    return movie(Bytes(code, code + sizeof(code)), 0, false, version);
}


/* EN: Compress only the payload, keeping the declared inflated length.
 * RU: Сжать тело, сохраняя объявленную длину распакованного файла. */
Bytes compress_movie(const Bytes &plain)
{
    uLongf length = compressBound(plain.size() - 8);
    Bytes output(plain.begin(), plain.begin() + 8);
    output[0] = 'C';
    output.resize(8 + length);
    if (compress2(&output[8], &length, &plain[8], plain.size() - 8, Z_BEST_SPEED) != Z_OK)
    {
        return Bytes();
    }
    output.resize(8 + length);
    return output;
}


/* [GC:] EN: Inspection must not publish metadata on failure. Loading the same
 * input must preserve the already running movie, including after collection.
 * RU: При отказе проверка не меняет метаданные. Загрузка того же ввода
 * сохраняет работающий фильм, в том числе после сборки мусора. */
bool rejected(FVM_Context *context, FVM_Object *root, const Bytes &film, size_t count, unsigned int &checks)
{
    FVM_SWFInfo sentinel;
    std::memset(&sentinel, 0x55, sizeof(sentinel));
    sentinel.struct_size = sizeof(sentinel);
    FVM_SWFInfo info;
    std::memcpy(&info, &sentinel, sizeof(info));
    const FVM_Result status = fvm_swf_inspect(&film[0], count, &info);
    FVM_Object *actual = 0;
    ++checks;
    if (status == FVM_OK || std::memcmp(&info, &sentinel, sizeof(info)) ||
        fvm_load_memory(context, &film[0], count) != status ||
        (checks % 47 == 0 && fvm_gc_collect(context, 0) != FVM_OK) ||
        fvm_swf_root(context, &actual) != FVM_OK || actual != root ||
        fvm_swf_info(context, &info) != FVM_OK || info.version != 43 || info.frame_count != 1)
    {
        std::fprintf(stderr, "case=%u version=%u format=%c count=%lu status=%d\n",
            checks, unsigned(film[3]), film[0], static_cast<unsigned long>(count), status);
        return false;
    }
    return true;
}


/* [GC:] EN: Test every prefix, trailing data, inflated length and ABC revision.
 * RU: Проверить все префиксы, лишний хвост, длину после распаковки и версию ABC. */
bool corpus(FVM_Context *context, FVM_Object *root, unsigned int &checks)
{
    for (unsigned int version = 9; version <= 43; ++version)
    {
        const Bytes raw = sample(static_cast<unsigned char>(version));
        for (unsigned int compressed = 0; compressed < 2; ++compressed)
        {
            Bytes image = compressed ? compress_movie(raw) : raw;
            FVM_SWFInfo info;
            info.struct_size = sizeof(info);
            if (image.empty() || fvm_swf_inspect(&image[0], image.size(), &info) != FVM_OK ||
                info.version != version || info.declared_length != raw.size())
            {
                return false;
            }
            for (size_t size = 0; size < image.size(); ++size)
            {
                if (!rejected(context, root, image, size, checks))
                {
                    return false;
                }
            }
            image.push_back(0);
            if (!rejected(context, root, image, image.size(), checks))
            {
                return false;
            }
            image.pop_back();
            image[7] = 0x7f;
            if (!rejected(context, root, image, image.size(), checks))
            {
                return false;
            }
        }
        Bytes unsupported = raw;
        for (size_t pos = 14; pos + 3 < unsupported.size(); ++pos)
        {
            if (unsupported[pos] == 16 && !unsupported[pos + 1] &&
                unsupported[pos + 2] == 46 && !unsupported[pos + 3])
            {
                unsupported[pos + 2] = 47;
                break;
            }
        }
        if (!rejected(context, root, unsupported, unsupported.size(), checks))
        {
            return false;
        }
    }
    for (unsigned int version = 44; version <= 255; ++version)
    {
        Bytes future = sample(static_cast<unsigned char>(version));
        const char formats[] = {'F', 'C', 'Z'};
        for (size_t i = 0; i < sizeof(formats); ++i)
        {
            future[0] = formats[i];
            if (!rejected(context, root, future, future.size(), checks))
            {
                return false;
            }
        }
    }
    return true;
}
}


/* [GC:] EN: Keep a SWF43 root alive for the entire corpus.
 * RU: Удерживать корень SWF43 до конца проверки. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    Trace output;
    unsigned int checks = 0;
    const bool ok = fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &context) == FVM_OK && first_frame(sample(43), output, context) == FVM_OK &&
        corpus(context, output.root, checks);
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    std::printf("Player rejection and root rollback %u cases %s\n", checks, ok ? "PASS" : "FAIL");
    return ok ? 0 : 1;
}
