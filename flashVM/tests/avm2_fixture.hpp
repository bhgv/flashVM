/* Copyright (c) 2026 bhgv
 * EN: Assemble in-memory SWF 9 playback fixtures and capture trace output.
 * RU: Собирать тестовые SWF 9 в памяти и записывать вывод trace.
 */
#ifndef FVM_TEST_AVM2_FIXTURE_HPP
#define FVM_TEST_AVM2_FIXTURE_HPP
#include "flashvm/air.h"
#include "flashvm/avm1.h"
#include "flashvm/movieclip.h"
#include "flashvm/standard.h"
#include "flashvm/swf.h"
#include <cstring>
#include <string>
#include <vector>

namespace avm2_test
{


typedef std::vector<unsigned char> Bytes;


/* EN: Add a counted SWF tag smaller than 63 bytes or use the long tag header.
 * RU: Добавить тег SWF с кратким либо полным заголовком длины. */
inline void tag(Bytes &movie, unsigned int id, const unsigned char *data = 0, size_t size = 0)
{
    const unsigned int header = (id << 6) | (size < 63 ? (unsigned int)size : 63U);
    movie.push_back(static_cast<unsigned char>(header));
    movie.push_back(static_cast<unsigned char>(header >> 8));
    if (size >= 63)
    {
        for (unsigned int i = 0; i < 32; i += 8)
        {
            movie.push_back(static_cast<unsigned char>(size >> i));
        }
    }
    if (size)
    {
        movie.insert(movie.end(), data, data + size);
    }
}


/* EN: Wrap eager ABC blocks in distinct frames for real playback and reload.
 * RU: Разместить блоки ABC на отдельных кадрах для проверки запуска и перезагрузки. */
inline Bytes movie(const Bytes &first, const Bytes *second, bool mixed = false, unsigned char version = 9)
{
    const unsigned char header[] = {'F', 'W', 'S', version, 0, 0, 0, 0, 8, 0, 0, 12, 1, 0};
    Bytes swf(header, header + sizeof(header));
    swf[12] = second ? 2 : 1;
    const unsigned char attrs[] = {8, 0, 0, 0};
    tag(swf, 69, attrs, sizeof(attrs));
    const unsigned char background[] = {17, 34, 51};
    tag(swf, 9, background, sizeof(background));
    Bytes payload(5, 0);
    payload.insert(payload.end(), first.begin(), first.end());
    tag(swf, 82, &payload[0], payload.size());
    if (mixed)
    {
        const unsigned char avm1[] = {0};
        tag(swf, 12, avm1, sizeof(avm1));
    }
    tag(swf, 1);
    if (second)
    {
        tag(swf, 72, &(*second)[0], second->size());
        tag(swf, 1);
    }
    tag(swf, 0);
    swf[4] = static_cast<unsigned char>(swf.size());
    swf[5] = static_cast<unsigned char>(swf.size() >> 8);
    return swf;
}


/* EN: Capture counted trace operands and try callback reentry on the active root.
 * RU: Записать аргументы trace и проверить повторный вход во время активного запуска. */
struct Trace
{
    std::vector<std::string> lines; /* Owned copies, including embedded NUL. */
    const Bytes *image;            /* Borrowed valid image during the test. */
    FVM_Object *root;              /* Root owned by the active context. */
};


/* EN: Receive one string, verify nested playback and reload are blocked.
 * RU: Получить строку и проверить запрет повторного проигрывания и замены фильма. */
inline FVM_Result trace(FVM_Context *context, FVM_Object *, unsigned int argc, const FVM_Value *argv, FVM_Value *, void *data)
{
    Trace &output = *static_cast<Trace *>(data);
    if (argc != 1 || argv[0].type != FVM_VALUE_STRING ||
        fvm_load_memory(context, &(*output.image)[0], output.image->size()) != FVM_INVALID_ARGUMENT ||
        fvm_advance(context, 100) != FVM_INVALID_ARGUMENT ||
        fvm_movieclip_advance(context, output.root, 1) != FVM_INVALID_ARGUMENT)
    {
        return FVM_ERROR;
    }
    output.lines.push_back(std::string(argv[0].string, fvm_value_string_size(argv)));
    return FVM_OK;
}


/* EN: Append a variable-width ABC integer as bytes.
 * RU: Добавить байты целого числа ABC переменной длины. */
inline void u30(Bytes &abc, unsigned long value)
{
    while (value >= 128)
    {
        abc.push_back(static_cast<unsigned char>((value & 127) | 128));
        value >>= 7;
    }
    abc.push_back(static_cast<unsigned char>(value));
}


/* EN: Append one length-prefixed UTF-8 pool string.
 * RU: Добавить одну строку UTF-8 с длиной в пул. */
inline void string(Bytes &abc, const char *text)
{
    const size_t size = std::strlen(text);
    u30(abc, static_cast<unsigned long>(size));
    abc.insert(abc.end(), text, text + size);
}


/* EN: Append a checked method body and its empty exception and activation lists.
 * RU: Добавить тело метода и пустые списки исключений и членов активации. */
inline void body(Bytes &abc, unsigned long method, unsigned char max_stack, unsigned char locals,
                 unsigned char outer, unsigned char scopes, const unsigned char *code, size_t size)
{
    u30(abc, method);
    const unsigned char header[] = {max_stack, locals, outer, scopes};
    abc.insert(abc.end(), header, header + sizeof(header));
    u30(abc, static_cast<unsigned long>(size));
    abc.insert(abc.end(), code, code + size);
    abc.push_back(0);
    abc.push_back(0);
}


/* EN: Load the movie, initialize standard services, and capture first-frame trace.
 * RU: Загрузить фильм, установить стандартные службы и записать trace первого кадра. */
inline FVM_Result first_frame(const Bytes &image, Trace &output, FVM_Context *context,
    const FVM_AIRProfile *air = 0)
{
    output.image = &image;
    output.root = 0;
    if (image.empty())
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Result result = air ? fvm_air_load_memory(context, *air, &image[0], image.size()) :
        fvm_load_memory(context, &image[0], image.size());
    if (result == FVM_OK)
    {
        result = fvm_standard_install(context);
    }
    if (result == FVM_OK)
    {
        result = fvm_swf_root(context, &output.root);
    }
    if (result == FVM_OK)
    {
        result = fvm_avm1_set_trace_rooted(context, trace, &output, 0);
    }
    if (result == FVM_OK)
    {
        result = fvm_movieclip_advance(context, output.root, 1);
    }
    return result;
}
}
#endif
