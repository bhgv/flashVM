/* Copyright (c) 2026 bhgv
 * EN: Decode the SWF 5 and 8 import tags and register the reader for the owning context.
 * RU: Разбор тегов импорта SWF 5 и 8 и регистрация источника у контекста.
 */
#include "import_assets.hpp"
#include "format_constants.h"
#include "reader.hpp"
#include "../core/runtime.hpp"
#include <cstring>
#include <new>

namespace fvm_swf
{


/* EN/RU: See import_assets.hpp. / См. import_assets.hpp. */
bool read_import_header(FVM_SWFReader &reader, bool extended, const char *&reference,
                        size_t &length, unsigned int &count)
{
    if (!reader.string_range(reference, length) || !length || length > FVM_SWF_IMPORT_LOCATION_MAX ||
        (extended && (reader.integer(1) != FVM_SWF_IMPORT_RESERVED_FIRST ||
                      reader.integer(1) != FVM_SWF_IMPORT_RESERVED_SECOND)))
    {
        return false;
    }
    count = (unsigned int)reader.integer(2);
    return reader.good();
}


/* EN/RU: See import_assets.hpp. / См. import_assets.hpp. */
bool read_import_name(FVM_SWFReader &reader, unsigned int &id, const char *&name, size_t &length)
{
    id = (unsigned int)reader.integer(2);
    return id && reader.string_range(name, length) && length;
}


/* EN/RU: See import_assets.hpp. / См. import_assets.hpp. */
FVM_Result read_imports(const unsigned char *bytes, size_t size, unsigned tag, unsigned version,
    fvm_detail::map<unsigned long, bool> &known, fvm_detail::vector<ImportBatch> &imports)
{
    const bool extended = tag == FVM_SWF_TAG_IMPORT_ASSETS2;
    FVM_SWFReader reader(bytes, size);
    const char *reference = 0;
    size_t length = 0;
    unsigned int count = 0;
    if (version < (extended ? FVM_SWF_VERSION_8 : FVM_SWF_VERSION_5) ||
        !read_import_header(reader, extended, reference, length, count))
    {
        return FVM_INVALID_ARGUMENT;
    }
    ImportBatch batch;
    batch.reference = fvm_detail::string(reference, length);
    for (unsigned int i = 0; i < count; ++i)
    {
        ImportName entry;
        const char *name = 0;
        if (!read_import_name(reader, entry.id, name, length) || known.find(entry.id) != known.end())
        {
            return FVM_INVALID_ARGUMENT;
        }
        entry.name = fvm_detail::string(name, length);
        known[entry.id] = true;
        batch.names.push_back(entry);
    }
    if (!reader.finished())
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!batch.names.empty())
    {
        imports.push_back(batch);
    }
    return FVM_OK;
}
}


/* EN/RU: See flashvm/swf.h. / См. flashvm/swf.h. */
extern "C" FVM_Result fvm_swf_set_library_reader(FVM_Context *context, const char *base, FVM_SWFLibraryReader reader,
    void *userdata)
{
    if (!context || context->destroying || context->gc_collecting || context->gc_releasing || context->swf_importing ||
        context->avm2_loading ||
        (reader && (!base || std::strlen(base) > FVM_SWF_IMPORT_LOCATION_MAX)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        fvm_detail::string location(reader ? base : "");
        context->swf_library_base.swap(location);
        context->swf_library_reader = reader;
        context->swf_library_userdata = reader ? userdata : 0;
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* EN/RU: See flashvm/swf.h. / См. flashvm/swf.h. */
extern "C" FVM_Result fvm_swf_set_library_stream_reader(FVM_Context *context, FVM_SWFLibraryOpenStream reader,
    void *userdata)
{
    if (!context || context->destroying || context->gc_collecting || context->gc_releasing ||
        context->swf_importing || context->avm2_loading || context->gc_native_depth)
    {
        return FVM_INVALID_ARGUMENT;
    }
    context->swf_stream_reader = reader;
    context->swf_stream_userdata = reader ? userdata : 0;
    return FVM_OK;
}
