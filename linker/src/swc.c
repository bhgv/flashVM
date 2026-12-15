/* Copyright (c) 2026 bhgv
 * EN: Open only library.swf from an immutable SWC and retain lazy ABC blocks.
 * RU: Открыть library.swf из снимка SWC и сохранить ленивые блоки ABC.
 */
#include "swc_internal.h"
#include "swc_tags.h"
#include "unzip.h"
#include <stdlib.h>
#include <string.h>

typedef struct
{
    const unsigned char *data; /* Borrowed ZIP bytes. / Байты ZIP. */
    size_t size;              /* Counted input length. / Размер входа. */
    size_t position;          /* Callback cursor. / Позиция чтения. */
} Archive;

/* EN: Reuse the borrowed memory stream for a read-only ZIP open.
 * RU: Открыть заимствованный буфер ZIP для чтения. */
static voidpf ZCALLBACK open_archive(voidpf opaque, const void *name, int mode)
{
    (void)name;
    return mode == (ZLIB_FILEFUNC_MODE_READ | ZLIB_FILEFUNC_MODE_EXISTING) ? opaque : NULL;
}

/* EN: Copy at most size bytes into MiniZip's buffer and advance.
 * RU: Скопировать до size байтов в буфер MiniZip и передвинуть позицию. */
static uLong ZCALLBACK read_archive(voidpf opaque, voidpf stream, void *target, uLong size)
{
    (void)opaque;
    Archive *archive = stream;
    size_t count = archive->size - archive->position;
    if (size < count)
    {
        count = (size_t)size;
    }
    memcpy(target, archive->data + archive->position, count);
    archive->position += count;
    return (uLong)count;
}

/* EN: Return the current byte position in the borrowed archive.
 * RU: Вернуть текущую позицию в байтах архива. */
static ZPOS64_T ZCALLBACK tell_archive(voidpf opaque, voidpf stream)
{
    (void)opaque;
    const Archive *archive = stream;
    return (ZPOS64_T)archive->position;
}

/* EN: Move the archive cursor within its counted extent.
 * RU: Переместить позицию в пределах размера архива. */
static long ZCALLBACK seek_archive(voidpf opaque, voidpf stream, ZPOS64_T offset, int origin)
{
    (void)opaque;
    Archive *archive = stream;
    /* MiniZip uses END with zero and forward relative seeks for ZIP fields. */
    size_t base = 0;
    switch (origin)
    {
    case ZLIB_FILEFUNC_SEEK_END: base = archive->size; break;
    case ZLIB_FILEFUNC_SEEK_CUR: base = archive->position; break;
    case ZLIB_FILEFUNC_SEEK_SET: break;
    default: return -1;
    }
    if (offset > archive->size - base)
    {
        return -1;
    }
    archive->position = base + (size_t)offset;
    return 0;
}

/* EN: Memory stream close and I/O-error callbacks require no cleanup.
 * RU: Закрытие буфера и запрос ошибки ввода-вывода не требуют действий. */
static int ZCALLBACK no_archive_error(voidpf opaque, voidpf stream)
{
    (void)opaque;
    (void)stream;
    return 0;
}

/* EN: Extract the exact single root entry and verify its length and CRC.
 * RU: Извлечь единственную корневую запись и сверить её длину и CRC. */
static unsigned char *extract_movie(unzFile zip, size_t *size)
{
    static const char member[] = "library.swf";
    unz_global_info64 directory;
    if (unzGetGlobalInfo64(zip, &directory) != UNZ_OK || !directory.number_entry ||
        directory.number_entry > SWL_OBJECT_LIMIT)
    {
        return NULL;
    }
    unz64_file_pos position;
    size_t length = 0;
    int result = unzGoToFirstFile(zip);
    for (ZPOS64_T i = 0; i < directory.number_entry; ++i)
    {
        unz_file_info64 entry;
        char name[sizeof(member)];
        if (result != UNZ_OK ||
            unzGetCurrentFileInfo64(zip, &entry, name, sizeof(name), NULL, 0, NULL, 0) != UNZ_OK)
        {
            return NULL;
        }
        if (entry.size_filename == sizeof(member) - 1 && !memcmp(name, member, sizeof(member) - 1))
        {
            if (length || (entry.flag & 1U) || entry.uncompressed_size < 8 ||
                entry.uncompressed_size > SWL_LIMIT || unzGetFilePos64(zip, &position) != UNZ_OK)
            {
                return NULL;
            }
            length = (size_t)entry.uncompressed_size;
        }
        result = unzGoToNextFile(zip);
    }
    if (!length || result != UNZ_END_OF_LIST_OF_FILE || unzGoToFilePos64(zip, &position) != UNZ_OK ||
        unzOpenCurrentFile(zip) != UNZ_OK)
    {
        return NULL;
    }
    unsigned char *bytes = malloc(length);
    const int count = bytes ? unzReadCurrentFile(zip, bytes, (unsigned)length) : -1;
    const int closed = unzCloseCurrentFile(zip);
    if (count < 0 || (size_t)count != length || closed != UNZ_OK)
    {
        free(bytes);
        return NULL;
    }
    *size = length;
    return bytes;
}

/* EN: Decode the SWF 9 body while preserving exact record boundaries.
 * RU: Распаковать тело SWF 9 с точными границами записей. */
static int decode_movie(SwlSwc *library, const unsigned char *bytes, size_t size, size_t *length)
{
    const size_t declared = swl_u32(bytes + 4);
    if (bytes[3] != 9 || memcmp(bytes + 1, "WS", 2) ||
        (bytes[0] != 'F' && bytes[0] != 'C') || declared < 15 || declared > SWL_LIMIT)
    {
        return 0;
    }
    *length = declared - 8;
    library->storage = malloc(*length);
    if (!library->storage)
    {
        return 0;
    }
    if (bytes[0] == 'F')
    {
        if (declared != size)
        {
            return 0;
        }
        memcpy(library->storage, bytes + 8, *length);
        return 1;
    }
    z_stream stream = {0};
    stream.next_in = (Bytef *)(bytes + 8);
    stream.avail_in = (uInt)(size - 8);
    stream.next_out = library->storage;
    stream.avail_out = (uInt)*length;
    if (inflateInit(&stream) != Z_OK)
    {
        return 0;
    }
    const int result = inflate(&stream, Z_FINISH);
    const int complete = result == Z_STREAM_END && !stream.avail_in && stream.total_out == *length;
    inflateEnd(&stream);
    return complete;
}

/* EN: Drop an isolated compiler-generated root class marked ExcludeClass.
 * RU: Удалить отдельный корневой класс упаковки с меткой ExcludeClass. */
static int index_blocks(SwlSwc *library, const char *root, char *error, size_t capacity)
{
    library->retained = calloc(library->block_count, 1);
    if (!library->retained)
    {
        return swl_fail(error, capacity, "cannot allocate SWC block information");
    }
    size_t kept = 0, definitions = 0;
    for (size_t i = 0; i < library->block_count; ++i)
    {
        const SwlAbcBlock block = library->blocks[i];
        const size_t first = library->definition_count;
        int wrapper = 0;
        if (!swl_swc_index(library, &definitions, &block, kept, root, &wrapper))
        {
            return swl_fail(error, capacity, "invalid or unsupported SWC ABC metadata");
        }
        if (wrapper)
        {
            library->definition_count = first;
        }
        else
        {
            if (library->definition_count == first)
            {
                library->retained[kept] = 1;
            }
            library->blocks[kept++] = block;
        }
    }
    library->block_count = kept;
    return kept ? 1 : swl_fail(error, capacity, "SWC contains only a packaging class");
}

/* EN: Preserve class bindings while recognizing the SWC wrapper's root name.
 * RU: Сохранить привязки классов и распознать корневое имя упаковки SWC. */
static int symbols(SwlSwc *library, const SwlWireTag *tag, const char **root)
{
    if (tag->size < 2)
    {
        return 0;
    }
    const unsigned count = swl_wire_word(tag->data);
    size_t cursor = 2;
    for (unsigned i = 0; i < count; ++i)
    {
        unsigned id;
        const char *name;
        if (!swl_wire_symbol(tag, &cursor, &id, &name))
        {
            return 0;
        }
        if (tag->code == WireExports)
        {
            if (!id)
            {
                return 0;
            }
            continue;
        }
        if (id)
        {
            library->has_resources = 1;
        }
        else
        {
            if (*root)
            {
                return 0;
            }
            *root = name;
        }
    }
    return cursor == tag->size;
}


/* EN: Index lazy ABC and record the presence of relocatable dictionary tags.
 * RU: Индексировать ленивый ABC и отметить перенумеровываемые теги словаря. */
static int read_tags(SwlSwc *library, size_t size, char *error, size_t capacity)
{
    const unsigned char *bytes = library->storage;
    size_t offset;
    if (!swl_wire_start(bytes, size, &offset))
    {
        return swl_fail(error, capacity, "invalid SWC library header");
    }
    int as3 = 0, ended = 0;
    size_t block_capacity = 0;
    const char *root = NULL;
    SwlWireTag record;
    while (!ended && swl_wire_tag(bytes, size, &offset, &record))
    {
        const unsigned char *data = record.data;
        const size_t length = record.size;
        switch (record.code)
        {
        case WireEnd:
            if (length || offset != size)
            {
                return swl_fail(error, capacity, "invalid SWC library End tag");
            }
            ended = 1;
            break;
        case WireFrame: case 9: case 41: case 58: case 63: case 64: case 65: case 77:
            break; /* Frame marker, background, or movie metadata. */
        case WireAttributes:
            as3 = length == 4 && (swl_u32(data) & SWL_SWF_AS3);
            break;
        case WireExports: case WireSymbolClass:
            if (!symbols(library, &record, &root))
            {
                return swl_fail(error, capacity, "invalid SWC SymbolClass records");
            }
            break;
        case WireAbc:
        {
            const unsigned char *name = data + (length >= 5 ? 4 : 0);
            const unsigned char *end = length >= 5 ? memchr(name, 0, length - 4) : NULL;
            if (!end || swl_u32(data) != 1 || library->block_count == SWL_OBJECT_LIMIT)
            {
                return swl_fail(error, capacity, "SWC requires lazy DoABC blocks");
            }
            if (library->block_count == block_capacity)
            {
                block_capacity = block_capacity ? block_capacity * 2 : SWL_INITIAL_OBJECT_CAPACITY;
                SwlAbcBlock *blocks = realloc(library->blocks, block_capacity * sizeof(*blocks));
                if (!blocks)
                {
                    return swl_fail(error, capacity, "cannot allocate SWC blocks");
                }
                library->blocks = blocks;
            }
            const SwlAbcBlock block = {end + 1, (size_t)(data + length - (end + 1)),
                (const char *)name, 1};
            library->blocks[library->block_count++] = block;
            break;
        }
        default:
            if (!swl_wire_resource(record.code) || length < 2)
            {
                return swl_fail(error, capacity, "unsupported SWC resource or root timeline tag");
            }
            library->has_resources = 1;
            break;
        }
    }
    if (!ended || offset != size || !as3 || !library->block_count)
    {
        return swl_fail(error, capacity, "incomplete SWC library movie");
    }
    return index_blocks(library, root, error, capacity);
}

/* EN/RU: See swl_swc.h. / См. swl_swc.h. */
int swl_read_swc(const unsigned char *data, size_t size, SwlSwc *output, char *error, size_t capacity)
{
    if (!output)
    {
        return swl_fail(error, capacity, "missing SWC output");
    }
    memset(output, 0, sizeof(*output));
    if (!data || size < 4 || size > SWL_LIMIT || memcmp(data, "PK\003\004", 4))
    {
        return swl_fail(error, capacity, "invalid SWC ZIP");
    }
    Archive archive = {data, size, 0};
    zlib_filefunc64_def callbacks = {open_archive, read_archive, NULL, tell_archive, seek_archive,
        no_archive_error, no_archive_error, &archive};
    unzFile zip = unzOpen2_64(NULL, &callbacks);
    if (!zip)
    {
        return swl_fail(error, capacity, "invalid SWC directory");
    }
    size_t movie_size = 0;
    unsigned char *bytes = extract_movie(zip, &movie_size);
    unzClose(zip);
    if (!bytes)
    {
        return swl_fail(error, capacity, "SWC requires one readable library.swf");
    }
    size_t body_size = 0;
    const int decoded = decode_movie(output, bytes, movie_size, &body_size);
    free(bytes);
    const int ok = decoded ? read_tags(output, body_size, error, capacity) :
        swl_fail(error, capacity, "SWC library.swf must be FWS or CWS version 9");
    if (!ok)
    {
        swl_dispose_swc(output);
    }
    else
    {
        output->storage_size = body_size;
    }
    return ok;
}

/* EN/RU: See swl_swc.h. / См. swl_swc.h. */
void swl_dispose_swc(SwlSwc *library)
{
    free(library->retained);
    free(library->definitions);
    free(library->blocks);
    free(library->storage);
    memset(library, 0, sizeof(*library));
}
