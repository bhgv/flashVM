/* Copyright (c) 2026 bhgv
 * EN: Map compiled source marks to the uncompressed SWF offsets used by FlashVM's SWD reader.
 * RU: Привязывать метки компилятора к смещениям распакованного SWF для штатного чтения SWD.
 */
#include "player_movie_symbols.hpp"
#include "player_preview.h"
#include "../avm1/action_codes.h"
#include "../avm1/function_record.hpp"
#include "../core/source_debug_constants.h"
#include "../swf/record_constants.h"
#include "../../../common/debug/avm1_source.h"
#include <cstdio>
#include <cstring>
#include <zlib.h>

#define MOVIE_TAG_CODE_SHIFT 6U   /* Shift past SWF's six packed length bits. */
#define MOVIE_SPRITE_HEADER 4U    /* UI16 character ID and UI16 frame count. */
#define MOVIE_DEBUG_NESTING 8U    /* Bound action/tag nesting in the private scene. */
#define MOVIE_ACTION_LONG 0x80U   /* Long AVM1 records carry a UI16 payload length. */
#define MOVIE_UNIT_STRIDE 128U       /* Frame slots reserved per authored MovieClip. */

namespace
{

typedef fvm_detail::vector<unsigned char> Bytes;
static const char line_prefix[] = FVM_AVM1_SOURCE_MARK; /* Counted prefix from the assembler. */


/* EN: Track source presence and the first exact bytecode copy for each unit.
 * RU: Хранить наличие исходника и первую точную копию байткода каждой единицы. */
struct Unit
{
    size_t body; /* First mapped block offset, zero before binding. */
    size_t size; /* Counted complete action block at body. */
    bool named;  /* The manifest supplied this source. */

    Unit() : body(0), size(0), named(false) {}
};


/* EN: Borrow the final movie while accumulating checked SWD records.
 * RU: Заимствовать готовый ролик при накоплении проверенных записей SWD. */
struct Map
{
    const Bytes &movie;        /* Immutable canonical FWS, including DebugID. */
    Bytes &symbols;            /* Private staging for the SWD bundle. */
    fvm_detail::vector<Unit> units; /* One slot per possible numeric source ID. */
    size_t records;            /* Total SWD records already written. */
    size_t marks;              /* Number of usable action offsets. */

    Map(const Bytes &swf, Bytes &swd)
        : movie(swf), symbols(swd), units(FVM_AVM1_SOURCE_UNIT_MAX + 1U), records(0), marks(0) {}
};


/* EN: Copy counted bytes into the staging vector without retaining the source.
 * RU: Скопировать байты с длиной в буфер, не удерживая источник. */
void append(Bytes &bytes, const void *input, size_t count)
{
    const size_t start = bytes.size();
    bytes.resize(start + count);
    if (count)
    {
        std::memcpy(bytes.begin() + start, input, count);
    }
}


/* EN: Read or write little-endian fields whose extents were already checked.
 * RU: Прочитать или записать little-endian поле после проверки его границ. */
unsigned long read_le(const unsigned char *bytes, unsigned count)
{
    unsigned long value = 0;
    for (unsigned i = 0; i < count; ++i)
    {
        value |= static_cast<unsigned long>(bytes[i]) << (8U * i);
    }
    return value;
}


/* EN: Write the exact little-endian width into already reserved storage.
 * RU: Записать поле little-endian указанной ширины в подготовленную память. */
void write_le(unsigned char *bytes, unsigned count, unsigned long value)
{
    for (unsigned i = 0; i < count; ++i)
    {
        bytes[i] = static_cast<unsigned char>(value >> (8U * i));
    }
}


/* EN: Append one SWD UI32 field. / RU: Добавить одно поле SWD UI32. */
void number(Bytes &bytes, unsigned long value)
{
    unsigned char encoded[FVM_SWD_U32_BYTES];
    write_le(encoded, sizeof(encoded), value);
    append(bytes, encoded, sizeof(encoded));
}


/* EN: Read one bounded, unsigned, nonempty decimal field.
 * RU: Прочитать непустое десятичное поле без знака с проверкой предела. */
unsigned decimal(const char *&at, const char *end, unsigned limit)
{
    unsigned value = 0;
    for (; at < end && *at >= '0' && *at <= '9'; ++at)
    {
        const unsigned digit = static_cast<unsigned>(*at - '0');
        if (value > (limit - digit) / 10U)
        {
            return 0;
        }
        value = value * 10U + digit;
    }
    return value;
}


/* EN: Decode a hex digit from a private source manifest. / RU: Декодировать цифру hex из списка исходников. */
int nibble(char value)
{
    if (value >= '0' && value <= '9')
    {
        return value - '0';
    }
    return value >= 'a' && value <= 'f' ? value - 'a' + 10 : -1;
}


/* EN: Add one module and its exact original source bytes to the SWD.
 * RU: Добавить модуль и точные байты его исходника в SWD. */
bool script(Map &map, unsigned unit, const char *text, const char *end)
{
    Unit &source = map.units[unit];
    if (source.named || text == end || (end - text) % 2 || ++map.records >= FVM_SWD_MAX_RECORDS)
    {
        return false;
    }
    char name[64];
    const unsigned frame = unit % MOVIE_UNIT_STRIDE;
    const unsigned clip = unit / MOVIE_UNIT_STRIDE;
    const int size = clip ? std::snprintf(name, sizeof(name), "MovieClip-%u/frame-%u.as", clip, frame) :
                           std::snprintf(name, sizeof(name), "Stage/frame-%u.as", frame);
    if (size <= 0 || static_cast<size_t>(size) >= sizeof(name) || !frame)
    {
        return false;
    }
    number(map.symbols, FVM_SWD_SCRIPT);
    number(map.symbols, unit);
    number(map.symbols, 0);
    append(map.symbols, name, static_cast<size_t>(size) + 1);
    while (text < end)
    {
        const int hi = nibble(*text++);
        const int lo = nibble(*text++);
        if (hi < 0 || lo < 0 || (!hi && !lo))
        {
            return false;
        }
        map.symbols.push_back(static_cast<unsigned char>(hi * 16 + lo));
    }
    map.symbols.push_back(0);
    source.named = true;
    return true;
}


/* EN: Parse counted "ID SPACE hex LF" records, accepting a final row without LF.
 * RU: Прочитать записи «номер пробел hex LF», допуская последний ряд без LF. */
bool scripts(Map &map, const char *text, size_t size)
{
    const char *end = text + size;
    while (text < end)
    {
        const unsigned unit = decimal(text, end, FVM_AVM1_SOURCE_UNIT_MAX);
        if (!unit || text == end || *text++ != ' ')
        {
            return false;
        }
        const char *next = static_cast<const char *>(std::memchr(text, '\n', end - text));
        if (!script(map, unit, text, next ? next : end))
        {
            return false;
        }
        text = next ? next + 1 : end;
    }
    return true;
}


/* EN: Extract one complete marker at a valid action start. Require the exact unit,
 * positive line and ordinal, terminating NUL, and the companion Pop.
 * RU: Извлечь полную метку в начале действия. Проверить номер исходника,
 * положительные строку и порядковый номер, завершающий NUL и следующий Pop. */
bool mark(Map &map, size_t action, size_t start, size_t end, unsigned &unit)
{
    const unsigned char *raw = map.movie.begin();
    if (end - start < sizeof(line_prefix) + 1 || raw[start] != 0 ||
        std::memcmp(raw + start + 1, line_prefix, sizeof(line_prefix) - 1) != 0)
    {
        return true;
    }
    const char *at = reinterpret_cast<const char *>(raw + start + sizeof(line_prefix));
    const char *limit = reinterpret_cast<const char *>(raw + end - 1);
    const unsigned id = decimal(at, limit, FVM_AVM1_SOURCE_UNIT_MAX);
    if (!id || (unit && unit != id) || !map.units[id].named || at == limit || *at++ != ':')
    {
        return false;
    }
    const unsigned line = decimal(at, limit, FVM_AVM1_SOURCE_LINE_MAX);
    if (!line || at == limit || *at++ != ':' || !decimal(at, limit, FVM_SWD_MAX_RECORDS) ||
        at != limit || *limit || raw[end] != FVM_AVM1_SOURCE_POP || ++map.records >= FVM_SWD_MAX_RECORDS)
    {
        return false;
    }
    unit = id;
    number(map.symbols, FVM_SWD_OFFSET);
    number(map.symbols, id);
    number(map.symbols, line);
    number(map.symbols, action);
    ++map.marks;
    return true;
}


/* EN: Traverse exact AVM1 records, including framed function bodies produced
 * by View. Unknown long records are skipped by length, never searched as text.
 * RU: Обойти точные записи AVM1, включая тела функций View. Неизвестные длинные
 * записи пропускаются по длине без поиска текста внутри. */
bool actions(Map &map, size_t at, size_t end, unsigned depth, unsigned &unit)
{
    if (depth >= MOVIE_DEBUG_NESTING)
    {
        return false;
    }
    const unsigned char *raw = map.movie.begin();
    while (at < end)
    {
        const size_t action = at;
        const unsigned code = raw[at++];
        if (code < MOVIE_ACTION_LONG)
        {
            continue;
        }
        if (end - at < FVM_SWF_TAG_HEADER_BYTES)
        {
            return false;
        }
        const size_t size = read_le(raw + at, FVM_SWF_TAG_HEADER_BYTES);
        at += FVM_SWF_TAG_HEADER_BYTES;
        if (size > end - at)
        {
            return false;
        }
        size_t next = at + size;
        if (code == FVM_AVM1_SOURCE_PUSH && next < end && !mark(map, action, at, next, unit))
        {
            return false;
        }
        if (code == FVM_AVM1_ACTION_DEFINE_FUNCTION || code == FVM_AVM1_ACTION_DEFINE_FUNCTION2)
        {
            FVM_FunctionRecord function;
            if (!fvm_function_record(raw, end, at, size, function, code == FVM_AVM1_ACTION_DEFINE_FUNCTION2, true) ||
                !actions(map, function.body, function.next, depth + 1, unit))
            {
                return false;
            }
            next = function.next;
        }
        at = next;
    }
    return true;
}


/* EN: Keep the first map for an exactly copied MovieClip definition.
 * FlashVM resolves the other placements by body bytes against that map.
 * RU: Оставить первую карту точной копии MovieClip. FlashVM свяжет остальные
 * размещения по байтам тела с той же картой. */
bool action_block(Map &map, size_t at, size_t end)
{
    const size_t first = map.symbols.size();
    const size_t records = map.records;
    const size_t marks = map.marks;
    unsigned unit = 0;
    if (!actions(map, at, end, 0, unit))
    {
        return false;
    }
    if (unit)
    {
        Unit &source = map.units[unit];
        if (source.body)
        {
            const unsigned char *raw = map.movie.begin();
            if (source.size != end - at || std::memcmp(raw + source.body, raw + at, source.size))
            {
                return false;
            }
            map.symbols.resize(first);
            map.records = records;
            map.marks = marks;
        }
        else
        {
            source.body = at;
            source.size = end - at;
        }
    }
    return true;
}


/* EN: Inspect only timeline actions and nested sprite scopes in the compiled movie.
 * RU: Проверить только действия таймлайна и области спрайтов собранного ролика. */
bool timeline(Map &map, size_t at, size_t end, unsigned depth)
{
    const unsigned char *raw = map.movie.begin();
    if (depth >= MOVIE_DEBUG_NESTING)
    {
        return false;
    }
    while (end - at >= FVM_SWF_TAG_HEADER_BYTES)
    {
        const unsigned long tag = read_le(raw + at, FVM_SWF_TAG_HEADER_BYTES);
        at += FVM_SWF_TAG_HEADER_BYTES;
        const unsigned code = static_cast<unsigned>(tag >> MOVIE_TAG_CODE_SHIFT);
        size_t size = tag & FVM_SWF_LONG_LENGTH_SENTINEL;
        if (size == FVM_SWF_LONG_LENGTH_SENTINEL)
        {
            if (end - at < FVM_SWF_LONG_LENGTH_BYTES)
            {
                return false;
            }
            size = read_le(raw + at, FVM_SWF_LONG_LENGTH_BYTES);
            at += FVM_SWF_LONG_LENGTH_BYTES;
        }
        if (size > end - at)
        {
            return false;
        }
        if (code == FVM_SWF_TAG_DO_ACTION && !action_block(map, at, at + size))
        {
            return false;
        }
        if (code == FVM_SWF_TAG_DEFINE_SPRITE &&
            (size < MOVIE_SPRITE_HEADER || !timeline(map, at + MOVIE_SPRITE_HEADER, at + size, depth + 1)))
        {
            return false;
        }
        if (code == FVM_SWF_TAG_END)
        {
            return size == 0 && at == end;
        }
        at += size;
    }
    return false;
}
}


/* EN/RU: See player_movie_symbols.hpp. / См. player_movie_symbols.hpp. */
bool fvm_paired_movie_symbols(Bytes &movie, const char *manifest, size_t size, Bytes &symbols)
{
    if (!size)
    {
        return true;
    }
    if (!manifest || size > FVM_PAIRED_SOURCE_MANIFEST_MAX || movie.size() <= FVM_SWF_PREFIX_BYTES ||
        movie.size() > FVM_PAIRED_MOVIE_BYTES || std::memcmp(movie.begin(), "FWS", 3))
    {
        return false;
    }
    const unsigned width = movie[FVM_SWF_PREFIX_BYTES] >> FVM_SWF_RECT_WIDTH_SHIFT;
    const size_t tags = FVM_SWF_PREFIX_BYTES + FVM_SWF_FRAME_FIELDS_BYTES +
        (FVM_SWF_RECT_WIDTH_BITS + FVM_SWF_RECT_COORDINATES * width + FVM_SWF_BYTE_BITS - 1) / FVM_SWF_BYTE_BITS;
    if (tags >= movie.size())
    {
        return false;
    }
    unsigned char id[FVM_SWF_DEBUG_ID_BYTES];
    const size_t quarter = movie.size() / 4;
    unsigned long hash = crc32(0, reinterpret_cast<const unsigned char *>(manifest), static_cast<unsigned>(size));
    for (unsigned part = 0; part < sizeof(id) / FVM_SWD_U32_BYTES; ++part)
    {
        hash = crc32(hash, movie.begin() + part * quarter, static_cast<unsigned>(quarter));
        write_le(id + part * FVM_SWD_U32_BYTES, FVM_SWD_U32_BYTES, hash);
    }
    unsigned char tag[FVM_SWF_TAG_HEADER_BYTES];
    write_le(tag, sizeof(tag), (FVM_SWF_TAG_DEBUG_ID << MOVIE_TAG_CODE_SHIFT) | sizeof(id));
    const size_t terminal = movie.size() - FVM_SWF_TAG_HEADER_BYTES;
    if (terminal < tags || read_le(movie.begin() + terminal, FVM_SWF_TAG_HEADER_BYTES) != FVM_SWF_TAG_END)
    {
        return false;
    }
    Bytes swf, swd;
    append(swf, movie.begin(), terminal);
    append(swf, tag, sizeof(tag));
    append(swf, id, sizeof(id));
    append(swf, movie.begin() + terminal, FVM_SWF_TAG_HEADER_BYTES);
    write_le(swf.begin() + FVM_SWF_PREFIX_BYTES - FVM_SWD_U32_BYTES, FVM_SWD_U32_BYTES, swf.size());
    const unsigned char prefix[] = {'F', 'W', 'D', FVM_SWD_MAX_VERSION};
    append(swd, prefix, sizeof(prefix));
    number(swd, FVM_SWD_ID);
    append(swd, id, sizeof(id));
    Map map(swf, swd);
    map.records = 1;
    if (!scripts(map, manifest, size) ||
        !timeline(map, tags, swf.size(), 0) || swd.size() > FVM_SWD_MAX_BYTES)
    {
        return false;
    }
    if (map.marks)
    {
        number(swd, FVM_SWD_END);
        symbols.swap(swd);
        movie.swap(swf);
    }
    return true;
}
