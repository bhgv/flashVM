/* Copyright (c) 2026 bhgv
 * EN: Keep exact canonical images for imports with debugger metadata.
 * RU: Удерживать канонические образы импортов с отладочными метаданными.
 */
#include "source_origin.hpp"
#include "runtime.hpp"
#include "../../ports/channel_sync.h"
#include <climits>
#include <cstring>


/* EN: Own the decoded SWF while an import or a retained action needs it.
 * RU: Владеть декодированным SWF, пока он нужен импорту или действию. */
struct FVM_DebugImportedImage
{
    fvm_detail::vector<unsigned char> bytes; /* Canonical bytes, moved from the decoder. */
    size_t owners;                          /* Import leases and retained action strings, on one VM thread. */
};

typedef fvm_detail::map<unsigned long, FVM_DebugImportedImage *> Images; /* Image IDs owned by one context. */


/* EN/RU: See source_origin.hpp. / См. source_origin.hpp. */
unsigned long fvm_debug_next_image()
{
    static unsigned long last = 0; /* Written only under the port registry lock. */
    fvm_port_registry_lock();
    const unsigned long image = last == ULONG_MAX ? 0 : ++last;
    fvm_port_registry_unlock();
    return image;
}


/* EN/RU: See source_origin.hpp. / См. source_origin.hpp. */
bool fvm_debug_same_movie(const fvm_detail::vector<unsigned char> &a, const fvm_detail::vector<unsigned char> &b)
{
    return !a.empty() && a.size() == b.size() && !std::memcmp(a.begin(), b.begin(), a.size());
}


/* EN/RU: See source_origin.hpp. / См. source_origin.hpp. */
unsigned long fvm_debug_find_import(const FVM_Context *context, const fvm_detail::vector<unsigned char> &bytes)
{
    const Images &images = context->crash.imports;
    for (Images::const_iterator i = images.begin(); i != images.end(); ++i)
    {
        if (fvm_debug_same_movie(i->second->bytes, bytes))
        {
            return i->first;
        }
    }
    return 0;
}


/* EN: Drop an image owner. Ignore IDs for the main movie and source bundle.
 * RU: Освободить удержание образа. Пропустить ID главного SWF и карты исходников. */
static void release_import(FVM_Context *context, unsigned long image)
{
    Images &images = context->crash.imports;
    const Images::iterator found = images.find(image);
    if (found != images.end() && --found->second->owners == 0)
    {
        delete found->second;
        images.erase(image);
    }
}


/* EN/RU: See source_origin.hpp. / См. source_origin.hpp. */
FVM_DebugMovie::FVM_DebugMovie(FVM_Context *context, fvm_detail::vector<unsigned char> *decoded, bool has_debug_id)
    : context_(context), bytes_(decoded ? decoded : &context->swf_bytes), image_(0), imported_(false)
{
    if (!has_debug_id)
    {
        return;
    }
    if (!decoded)
    {
        image_ = fvm_debug_loaded_image(context);
        return;
    }
    Images &images = context->crash.imports;
    image_ = fvm_debug_find_import(context, *decoded);
    if (image_)
    {
        ++images.find(image_)->second->owners;
    }
    else
    {
        image_ = fvm_debug_next_image();
        if (!image_)
        {
            return;
        }
        FVM_DebugImportedImage *record = new FVM_DebugImportedImage;
        record->owners = 1;
        try
        {
            images[image_] = record;
        }
        catch (...)
        {
            delete record;
            throw;
        }
        record->bytes.swap(*decoded);
        bytes_ = &record->bytes;
    }
    imported_ = true;
    fvm_debug_match_import(context, image_, *bytes_);
}


/* EN/RU: See source_origin.hpp. / См. source_origin.hpp. */
FVM_DebugMovie::~FVM_DebugMovie()
{
    if (imported_)
    {
        release_import(context_, image_);
    }
}


/* [GC:] EN/RU: See source_origin.hpp. / См. source_origin.hpp. */
void fvm_debug_remember_block(FVM_Context *context, const char *code, const FVM_DebugOrigin &origin)
{
    const size_t address = reinterpret_cast<size_t>(code);
    fvm_detail::map<size_t, FVM_DebugOrigin> &blocks = context->crash.blocks;
    if (blocks.find(address) != blocks.end())
    {
        return;
    }
    blocks[address] = origin;
    Images &images = context->crash.imports;
    const Images::iterator found = images.find(origin.image);
    if (found != images.end())
    {
        ++found->second->owners;
    }
}


/* [GC:] EN/RU: See source_origin.hpp. / См. source_origin.hpp. */
void fvm_debug_forget_block(FVM_Context *context, size_t address)
{
    fvm_detail::map<size_t, FVM_DebugOrigin> &blocks = context->crash.blocks;
    const fvm_detail::map<size_t, FVM_DebugOrigin>::iterator found = blocks.find(address);
    if (found != blocks.end())
    {
        release_import(context, found->second.image);
        blocks.erase(address);
    }
}


/* EN/RU: See source_origin.hpp. / См. source_origin.hpp. */
void fvm_debug_destroy_imports(FVM_CrashState &state)
{
    for (Images::iterator i = state.imports.begin(); i != state.imports.end(); ++i)
    {
        delete i->second;
    }
}
