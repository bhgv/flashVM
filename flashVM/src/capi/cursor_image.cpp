/* Copyright (c) 2026 bhgv
 * EN: Copy and version custom cursor frames on the existing VM owner thread.
 * RU: Копирование и версионирование кадров курсора в потоке владельца VM.
 */
#include "../core/mouse_state.hpp"
#include "../core/cursor_image.hpp"
#include "flashvm/cursor_image.h"
#include <new>
#include <cstring>
#include <climits>
#include <cfloat>

namespace
{
struct CursorName
{
    char bytes[FVM_CURSOR_IMAGE_NAME_BYTES + 1U];
    size_t length;
    unsigned short units[FVM_CURSOR_IMAGE_NAME_BYTES];
    size_t unit_count;
};

struct CursorEntry
{
    CursorName name;
    FVM_CursorImageInfo info;
    unsigned char *pixels; /* Owned packed frames / Собственные плотные кадры. */

    CursorEntry() : pixels(0) {}
    ~CursorEntry() { delete[] pixels; }
};

const char *const StandardNames[] = {"auto", "arrow", "button", "hand", "ibeam"};


/* EN: Validate counted names and compare by UTF-16, not the encoding of surrogate pairs.
 * RU: Проверить счётное имя и сравнивать UTF-16, а не кодировку суррогатных пар. */
bool read_name(const char *text, size_t length, CursorName &out)
{
    if (!text || !length || length > FVM_CURSOR_IMAGE_NAME_BYTES)
    {
        return false;
    }
    std::memset(&out, 0, sizeof(out));
    FVM_Value value;
    if (fvm_value_string_bytes(&value, text, length) != FVM_OK ||
        fvm_value_get_utf16(&value, out.units, FVM_CURSOR_IMAGE_NAME_BYTES, &out.unit_count) != FVM_OK)
    {
        return false;
    }
    for (size_t i = 0; i < sizeof(StandardNames) / sizeof(*StandardNames); ++i)
    {
        const size_t size = std::strlen(StandardNames[i]);
        if (length == size && !std::memcmp(text, StandardNames[i], size))
        {
            return false;
        }
    }
    std::memcpy(out.bytes, text, length);
    out.bytes[length] = 0;
    out.length = length;
    return true;
}


/* EN: Bounds precede multiplication and every allocation.
 * RU: Проверить пределы до умножения и любых выделений. */
bool valid_image(const FVM_CursorImage &image, size_t &frame)
{
    if (image.struct_size != sizeof(image) || !image.rgba ||
        !image.width || image.width > FVM_CURSOR_IMAGE_MAX_EXTENT ||
        !image.height || image.height > FVM_CURSOR_IMAGE_MAX_EXTENT ||
        !image.frame_count || image.frame_count > FVM_CURSOR_IMAGE_MAX_FRAMES ||
        image.hotspot_x >= image.width || image.hotspot_y >= image.height ||
        !(image.frame_rate >= 0.0 && image.frame_rate <= DBL_MAX))
    {
        return false;
    }
    frame = static_cast<size_t>(image.width) * image.height * 4U;
    return image.rgba_size == frame * image.frame_count;
}
}


/* EN: Only this context owns these names, snapshots and selected entry.
 * RU: Только этот контекст владеет именами, снимками и выбранной записью. */
struct FVM_CursorRegistry
{
    CursorEntry entries[FVM_CURSOR_IMAGE_MAX_NAMES];
    CursorEntry *selected;
    size_t bytes;
    unsigned long revision;

    FVM_CursorRegistry() : selected(0), bytes(0), revision(0) {}
};

namespace
{
CursorEntry *find(FVM_CursorRegistry *registry, const CursorName &name)
{
    if (registry)
    {
        for (size_t i = 0; i < FVM_CURSOR_IMAGE_MAX_NAMES; ++i)
        {
            CursorEntry &entry = registry->entries[i];
            if (entry.pixels && entry.name.unit_count == name.unit_count &&
                !std::memcmp(entry.name.units, name.units, name.unit_count * sizeof(unsigned short)))
            {
                return &entry;
            }
        }
    }
    return 0;
}


CursorEntry *empty(FVM_CursorRegistry &registry)
{
    for (size_t i = 0; i < FVM_CURSOR_IMAGE_MAX_NAMES; ++i)
    {
        if (!registry.entries[i].pixels)
        {
            return &registry.entries[i];
        }
    }
    return 0;
}


size_t limit(const FVM_Context *context)
{
    const unsigned long configured = context->runtime->config.memory_limit_bytes;
    return configured && configured < FVM_CURSOR_IMAGE_BUDGET ?
        static_cast<size_t>(configured) : static_cast<size_t>(FVM_CURSOR_IMAGE_BUDGET);
}


CursorEntry *active(FVM_Context *context)
{
    return context->cursor_kind == FVM_CURSOR_CUSTOM && context->cursor_registry ?
        context->cursor_registry->selected : 0;
}
}


/* EN/RU: See core/cursor_image.hpp. / См. core/cursor_image.hpp. */
void fvm_cursor_image_clear_selection(FVM_Context *context)
{
    if (context->cursor_registry)
    {
        context->cursor_registry->selected = 0;
    }
}


void fvm_cursor_image_cleanup(FVM_Context *context)
{
    delete context->cursor_registry;
    context->cursor_registry = 0;
}


/* EN/RU: See flashvm/cursor_image.h. / См. flashvm/cursor_image.h. */
extern "C" FVM_Result fvm_input_register_cursor(FVM_Context *context, const char *name, size_t length,
                                                const FVM_CursorImage *image)
{
    CursorName key;
    size_t frame;
    if (!fvm_mouse_context_usable(context) || !image ||
        !read_name(name, length, key) || !valid_image(*image, frame))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_CursorRegistry *registry = context->cursor_registry;
    CursorEntry *entry = find(registry, key);
    size_t retained = registry ? registry->bytes : 0;
    if (entry)
    {
        retained -= entry->info.frame_bytes * entry->info.frame_count;
    }
    else if (registry)
    {
        entry = empty(*registry);
        if (!entry)
        {
            return FVM_OUT_OF_MEMORY;
        }
    }
    const size_t budget = limit(context);
    if (image->rgba_size > budget || retained > budget - image->rgba_size)
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (registry && registry->revision == ULONG_MAX)
    {
        return FVM_ERROR;
    }
    unsigned char *pixels = new (std::nothrow) unsigned char[image->rgba_size];
    if (!pixels)
    {
        return FVM_OUT_OF_MEMORY;
    }
    std::memcpy(pixels, image->rgba, image->rgba_size);
    if (!registry)
    {
        registry = new (std::nothrow) FVM_CursorRegistry;
        if (!registry)
        {
            delete[] pixels;
            return FVM_OUT_OF_MEMORY;
        }
        entry = &registry->entries[0];
        context->cursor_registry = registry;
    }

    /* EN: Publish only after all fallible operations succeeded.
     * RU: Опубликовать только после успеха всех операций с возможной ошибкой. */
    delete[] entry->pixels;
    entry->pixels = pixels;
    entry->name = key;
    entry->info.struct_size = sizeof(entry->info);
    entry->info.width = image->width;
    entry->info.height = image->height;
    entry->info.frame_count = image->frame_count;
    entry->info.hotspot_x = image->hotspot_x;
    entry->info.hotspot_y = image->hotspot_y;
    entry->info.frame_rate = image->frame_rate;
    entry->info.frame_bytes = frame;
    entry->info.revision = ++registry->revision;
    registry->bytes = retained + image->rgba_size;
    return FVM_OK;
}


extern "C" FVM_Result fvm_input_unregister_cursor(FVM_Context *context, const char *name, size_t length)
{
    CursorName key;
    if (!fvm_mouse_context_usable(context) || !read_name(name, length, key))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_CursorRegistry *registry = context->cursor_registry;
    CursorEntry *entry = find(registry, key);
    if (!entry)
    {
        return FVM_NOT_FOUND;
    }
    if (registry->selected == entry)
    {
        registry->selected = 0;
        context->cursor_kind = FVM_CURSOR_AUTO;
    }
    registry->bytes -= entry->info.frame_bytes * entry->info.frame_count;
    delete[] entry->pixels;
    entry->pixels = 0;
    return FVM_OK;
}


extern "C" FVM_Result fvm_input_select_cursor(FVM_Context *context, const char *name, size_t length)
{
    CursorName key;
    if (!fvm_mouse_context_usable(context) || !read_name(name, length, key))
    {
        return FVM_INVALID_ARGUMENT;
    }
    CursorEntry *entry = find(context->cursor_registry, key);
    if (!entry)
    {
        return FVM_NOT_FOUND;
    }
    context->cursor_registry->selected = entry;
    context->cursor_kind = FVM_CURSOR_CUSTOM;
    return FVM_OK;
}


extern "C" FVM_Result fvm_input_get_cursor_name(FVM_Context *context, char *out, size_t capacity, size_t *count)
{
    if (!fvm_mouse_context_usable(context) || !count || (!out && capacity))
    {
        return FVM_INVALID_ARGUMENT;
    }
    CursorEntry *entry = active(context);
    const char *text;
    size_t length;
    if (entry)
    {
        text = entry->name.bytes;
        length = entry->name.length;
    }
    else
    {
        const FVM_CursorKind kind = context->cursor_kind;
        if (kind < FVM_CURSOR_AUTO || kind > FVM_CURSOR_IBEAM)
        {
            return FVM_ERROR;
        }
        text = StandardNames[kind];
        length = std::strlen(text);
    }
    if (out)
    {
        if (capacity <= length)
        {
            return FVM_INVALID_ARGUMENT;
        }
        std::memcpy(out, text, length + 1U);
    }
    *count = length;
    return FVM_OK;
}


extern "C" FVM_Result fvm_input_get_cursor_image(FVM_Context *context, FVM_CursorImageInfo *info)
{
    if (!fvm_mouse_context_usable(context) || !info || info->struct_size != sizeof(*info))
    {
        return FVM_INVALID_ARGUMENT;
    }
    CursorEntry *entry = active(context);
    if (!entry)
    {
        return FVM_NOT_FOUND;
    }
    *info = entry->info;
    return FVM_OK;
}


extern "C" FVM_Result fvm_input_copy_cursor_frame(FVM_Context *context, unsigned long revision,
                                                  unsigned int frame, unsigned char *out, size_t capacity)
{
    if (!fvm_mouse_context_usable(context) || !out || !revision)
    {
        return FVM_INVALID_ARGUMENT;
    }
    CursorEntry *entry = active(context);
    if (!entry || entry->info.revision != revision)
    {
        return FVM_NOT_FOUND;
    }
    if (frame >= entry->info.frame_count || capacity < entry->info.frame_bytes)
    {
        return FVM_INVALID_ARGUMENT;
    }
    std::memcpy(out, entry->pixels + entry->info.frame_bytes * frame, entry->info.frame_bytes);
    return FVM_OK;
}


extern "C" FVM_Result fvm_input_set_cursor_native(FVM_Context *context, int supported)
{
    if (!fvm_mouse_context_usable(context) || (supported != 0 && supported != 1))
    {
        return FVM_INVALID_ARGUMENT;
    }
    context->cursor_native = supported != 0;
    return FVM_OK;
}


extern "C" FVM_Result fvm_input_get_cursor_native(FVM_Context *context, int *supported)
{
    if (!fvm_mouse_context_usable(context) || !supported)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *supported = context->cursor_native ? 1 : 0;
    return FVM_OK;
}
